/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "fileautomator.h"

#include <KConfigGroup>
#include <KFileMetaData/Extractor>
#include <KFileMetaData/ExtractorCollection>
#include <KFileMetaData/SimpleExtractionResult>
#include <KIO/CopyJob>
#include <KIO/MkpathJob>
#include <KLocalizedString>
#include <KSharedConfig>

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMimeData>
#include <QMimeDatabase>
#include <QPlainTextEdit>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QSplitter>
#include <QStandardPaths>
#include <QTableWidget>
#include <QToolButton>
#include <QVBoxLayout>

namespace
{
const char *const RuleTypeNames[] = {"simple", "replace", "regex", "mp3", "image", "video", "document"};

QString ruleTypeName(FileAutomator::RuleType type)
{
    return QString::fromLatin1(RuleTypeNames[int(type)]);
}

FileAutomator::RuleType ruleTypeFromName(const QString &name)
{
    for (int i = 0; i < int(std::size(RuleTypeNames)); ++i) {
        if (name == QLatin1String(RuleTypeNames[i])) {
            return FileAutomator::RuleType(i);
        }
    }
    return FileAutomator::RuleType::Simple;
}

QString applyCase(const QString &text, FileAutomator::LetterCase letterCase)
{
    switch (letterCase) {
    case FileAutomator::LetterCase::Upper:
        return text.toUpper();
    case FileAutomator::LetterCase::Lower:
        return text.toLower();
    case FileAutomator::LetterCase::Unchanged:
        break;
    }
    return text;
}

/** A pattern with "~" (the name so far), "*" (the original name), the date and time, and the tags filled in. */
QString expandPattern(const QString &pattern, const QString &current, const QString &original, const QDateTime &modified, const QHash<QString, QString> &tags)
{
    QString result;
    for (int i = 0; i < pattern.size(); ++i) {
        const QChar c = pattern.at(i);
        if (c == QLatin1Char('~')) {
            result += current;
        } else if (c == QLatin1Char('*')) {
            result += original;
        } else if (c == QLatin1Char('$') && i + 1 < pattern.size()) {
            // The longest tag that follows, then the one-letter date and time codes.
            QString tag;
            int length = 0;
            for (auto it = tags.cbegin(); it != tags.cend(); ++it) {
                if (it.key().size() > length && pattern.mid(i + 1, it.key().size()).compare(it.key(), Qt::CaseInsensitive) == 0) {
                    tag = it.value();
                    length = it.key().size();
                }
            }
            static const QStringList tagNames = {QStringLiteral("Track"),
                                                 QStringLiteral("Artist"),
                                                 QStringLiteral("Song"),
                                                 QStringLiteral("Title"),
                                                 QStringLiteral("Album"),
                                                 QStringLiteral("Year"),
                                                 QStringLiteral("Genre"),
                                                 QStringLiteral("Width"),
                                                 QStringLiteral("Height"),
                                                 QStringLiteral("Camera"),
                                                 QStringLiteral("Taken"),
                                                 QStringLiteral("Duration"),
                                                 QStringLiteral("Author"),
                                                 QStringLiteral("Pages")};
            if (length == 0) {
                // A tag name the file has no value for still counts, and gives nothing.
                for (const QString &name : tagNames) {
                    if (name.size() > length && pattern.mid(i + 1, name.size()).compare(name, Qt::CaseInsensitive) == 0) {
                        length = name.size();
                    }
                }
            }
            if (length > 0) {
                result += tag;
                i += length;
                continue;
            }
            const QChar code = pattern.at(i + 1);
            QString value;
            if (code == QLatin1Char('Y')) {
                value = modified.toString(QStringLiteral("yyyy"));
            } else if (code == QLatin1Char('y')) {
                value = modified.toString(QStringLiteral("yy"));
            } else if (code == QLatin1Char('M')) {
                value = modified.toString(QStringLiteral("MM"));
            } else if (code == QLatin1Char('D') || code == QLatin1Char('d')) {
                value = modified.toString(QStringLiteral("dd"));
            } else if (code == QLatin1Char('H') || code == QLatin1Char('h')) {
                value = modified.toString(QStringLiteral("HH"));
            } else if (code == QLatin1Char('m')) {
                value = modified.toString(QStringLiteral("mm"));
            } else if (code == QLatin1Char('S') || code == QLatin1Char('s')) {
                value = modified.toString(QStringLiteral("ss"));
            } else {
                result += c;
                continue;
            }
            result += value;
            ++i;
        } else {
            result += c;
        }
    }
    return result;
}

/** Every match of @p expression in @p text replaced; "$0" (the whole match) and "$1" to "$9" (its groups) in the
 * replacement are written as OneCommander writes them, and "\1" as Qt does. */
QString regexReplace(const QString &text, const QRegularExpression &expression, const QString &replacement)
{
    QString result;
    qsizetype last = 0;
    for (auto it = expression.globalMatch(text); it.hasNext();) {
        const QRegularExpressionMatch match = it.next();
        result += text.mid(last, match.capturedStart() - last);
        for (int i = 0; i < replacement.size(); ++i) {
            const QChar c = replacement.at(i);
            if ((c == QLatin1Char('$') || c == QLatin1Char('\\')) && i + 1 < replacement.size() && replacement.at(i + 1).isDigit()) {
                result += match.captured(replacement.at(i + 1).digitValue());
                ++i;
            } else {
                result += c;
            }
        }
        last = match.capturedEnd();
    }
    return result + text.mid(last);
}

QString presetsConfigKey()
{
    return QStringLiteral("AutomatorPresets");
}
}

QHash<QString, QString> FileAutomator::tagsOf(const QString &path)
{
    using KFileMetaData::Property::Property;
    QHash<QString, QString> tags;
    const QMimeType mime = QMimeDatabase().mimeTypeForFile(path);
    KFileMetaData::ExtractorCollection extractors;
    QMap<Property, QVariant> all;
    for (KFileMetaData::Extractor *extractor : extractors.fetchExtractors(mime.name())) {
        KFileMetaData::SimpleExtractionResult result(path, mime.name(), KFileMetaData::ExtractionResult::ExtractMetaData);
        extractor->extract(&result);
        const auto properties = result.properties();
        for (auto it = properties.cbegin(); it != properties.cend(); ++it) {
            all.insert(it.key(), it.value());
        }
    }
    const auto value = [&all](Property property) {
        return all.value(property).toString();
    };
    const QString track = value(KFileMetaData::Property::TrackNumber);
    if (!track.isEmpty()) {
        tags.insert(QStringLiteral("Track"), track);
    }
    const struct {
        const char *name;
        Property property;
    } simple[] = {{"Artist", KFileMetaData::Property::Artist},
                  {"Song", KFileMetaData::Property::Title},
                  {"Title", KFileMetaData::Property::Title},
                  {"Album", KFileMetaData::Property::Album},
                  {"Year", KFileMetaData::Property::ReleaseYear},
                  {"Genre", KFileMetaData::Property::Genre},
                  {"Width", KFileMetaData::Property::Width},
                  {"Height", KFileMetaData::Property::Height},
                  {"Author", KFileMetaData::Property::Author},
                  {"Pages", KFileMetaData::Property::PageCount}};
    for (const auto &entry : simple) {
        const QString text = value(entry.property);
        if (!text.isEmpty()) {
            tags.insert(QString::fromLatin1(entry.name), text);
        }
    }
    const QString camera = QStringList({value(KFileMetaData::Property::Manufacturer), value(KFileMetaData::Property::Model)}).join(QLatin1Char(' ')).trimmed();
    if (!camera.isEmpty()) {
        tags.insert(QStringLiteral("Camera"), camera);
    }
    const QDateTime taken = all.value(KFileMetaData::Property::ImageDateTime).toDateTime();
    if (taken.isValid()) {
        tags.insert(QStringLiteral("Taken"), taken.toString(QStringLiteral("yyyy-MM-dd HH.mm.ss")));
    }
    const double seconds = all.value(KFileMetaData::Property::Duration).toDouble();
    if (seconds > 0) {
        const int whole = qRound(seconds);
        tags.insert(QStringLiteral("Duration"), QStringLiteral("%1.%2").arg(whole / 60).arg(whole % 60, 2, 10, QLatin1Char('0')));
    }
    return tags;
}

QString
FileAutomator::newName(const QString &fileName, bool isFolder, const Job &job, int index, const QDateTime &modified, const QHash<QString, QString> &tags)
{
    const QFileInfo info(fileName);
    // A folder's whole name is its name; a file's extension is after the last dot.
    const bool hasExtension = !isFolder && !info.suffix().isEmpty() && !info.completeBaseName().isEmpty();
    const QString original = hasExtension ? info.completeBaseName() : fileName;
    QString extension = hasExtension ? info.suffix() : QString();

    QString current = original;
    for (const Rule &rule : job.rules) {
        if (!rule.enabled) {
            continue;
        }
        switch (rule.type) {
        case RuleType::Replace:
            if (!rule.pattern.isEmpty()) {
                current.replace(rule.pattern, rule.replacement, rule.caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive);
            }
            break;
        case RuleType::RegexReplace: {
            const QRegularExpression expression(rule.pattern,
                                                rule.caseSensitive ? QRegularExpression::NoPatternOption : QRegularExpression::CaseInsensitiveOption);
            if (!rule.pattern.isEmpty() && expression.isValid()) {
                current = regexReplace(current, expression, rule.replacement);
            }
            break;
        }
        default:
            current = expandPattern(rule.pattern, current, original, modified, tags);
            break;
        }
    }

    const Options &options = job.options;
    // OneCommander's "Convert # into sequential number starting at": a run of # is the number, as wide as the run.
    if (options.numbering) {
        static const QRegularExpression hashes(QStringLiteral("#+"));
        QString numbered;
        int last = 0;
        for (auto it = hashes.globalMatch(current); it.hasNext();) {
            const QRegularExpressionMatch match = it.next();
            numbered += current.mid(last, match.capturedStart() - last);
            numbered += QStringLiteral("%1").arg(options.numberStart + index, int(match.capturedLength()), 10, QLatin1Char('0'));
            last = match.capturedEnd();
        }
        current = numbered + current.mid(last);
    }
    // "Replace invalid characters with": the characters that are not allowed in names on Linux or Windows.
    if (options.replaceInvalid) {
        static const QRegularExpression invalid(QStringLiteral("[<>:\"/\\\\|?*\\x00-\\x1f]"));
        current.replace(invalid, options.invalidReplacement);
    } else {
        current.replace(QLatin1Char('/'), QLatin1Char('_'));
    }
    current = applyCase(current.trimmed(), options.nameCase);
    if (!options.forcedExtension.trimmed().isEmpty() && !isFolder) {
        extension = options.forcedExtension.trimmed();
        if (extension.startsWith(QLatin1Char('.'))) {
            extension.remove(0, 1);
        }
    }
    extension = applyCase(extension, options.extensionCase);
    if (current.isEmpty()) {
        current = original;
    }
    return extension.isEmpty() ? current : current + QLatin1Char('.') + extension;
}

QString FileAutomator::destinationFolder(const QString &sourceFolder, const QString &fileName, const Job &job, int index, const QDateTime &modified)
{
    Q_UNUSED(index)
    const QString rule = job.options.destination.trimmed();
    if (rule.isEmpty()) {
        return sourceFolder;
    }
    const QString base = QFileInfo(fileName).completeBaseName();
    const QString expanded = expandPattern(rule, base, base, modified, {});
    return QDir::cleanPath(QDir::isAbsolutePath(expanded) ? expanded : sourceFolder + QLatin1Char('/') + expanded);
}

QJsonObject FileAutomator::toJson(const Job &job)
{
    QJsonArray rules;
    for (const Rule &rule : job.rules) {
        rules.append(QJsonObject{{QStringLiteral("enabled"), rule.enabled},
                                 {QStringLiteral("type"), ruleTypeName(rule.type)},
                                 {QStringLiteral("pattern"), rule.pattern},
                                 {QStringLiteral("replacement"), rule.replacement},
                                 {QStringLiteral("caseSensitive"), rule.caseSensitive}});
    }
    const Options &o = job.options;
    return QJsonObject{{QStringLiteral("operation"), job.operation},
                       {QStringLiteral("description"), job.description},
                       {QStringLiteral("rules"), rules},
                       {QStringLiteral("destination"), o.destination},
                       {QStringLiteral("forcedExtension"), o.forcedExtension},
                       {QStringLiteral("numbering"), o.numbering},
                       {QStringLiteral("numberStart"), o.numberStart},
                       {QStringLiteral("replaceInvalid"), o.replaceInvalid},
                       {QStringLiteral("invalidReplacement"), o.invalidReplacement},
                       {QStringLiteral("nameCase"), int(o.nameCase)},
                       {QStringLiteral("extensionCase"), int(o.extensionCase)},
                       {QStringLiteral("showFolders"), o.showFolders}};
}

FileAutomator::Job FileAutomator::fromJson(const QJsonObject &object)
{
    Job job;
    job.operation = object.value(QStringLiteral("operation")).toString(QStringLiteral("rename"));
    job.description = object.value(QStringLiteral("description")).toString();
    for (const QJsonValue &value : object.value(QStringLiteral("rules")).toArray()) {
        const QJsonObject r = value.toObject();
        Rule rule;
        rule.enabled = r.value(QStringLiteral("enabled")).toBool(true);
        rule.type = ruleTypeFromName(r.value(QStringLiteral("type")).toString());
        rule.pattern = r.value(QStringLiteral("pattern")).toString();
        rule.replacement = r.value(QStringLiteral("replacement")).toString();
        rule.caseSensitive = r.value(QStringLiteral("caseSensitive")).toBool();
        job.rules << rule;
    }
    Options &o = job.options;
    o.destination = object.value(QStringLiteral("destination")).toString();
    o.forcedExtension = object.value(QStringLiteral("forcedExtension")).toString();
    o.numbering = object.value(QStringLiteral("numbering")).toBool(true);
    o.numberStart = object.value(QStringLiteral("numberStart")).toInt(1);
    o.replaceInvalid = object.value(QStringLiteral("replaceInvalid")).toBool(true);
    o.invalidReplacement = object.value(QStringLiteral("invalidReplacement")).toString(QStringLiteral("_"));
    o.nameCase = LetterCase(qBound(0, object.value(QStringLiteral("nameCase")).toInt(), 2));
    o.extensionCase = LetterCase(qBound(0, object.value(QStringLiteral("extensionCase")).toInt(), 2));
    o.showFolders = object.value(QStringLiteral("showFolders")).toBool();
    return job;
}

QList<FileAutomator::Preset> FileAutomator::presets()
{
    const auto rule = [](RuleType type, const QString &pattern, const QString &replacement = QString()) {
        Rule r;
        r.type = type;
        r.pattern = pattern;
        r.replacement = replacement;
        return r;
    };
    const auto preset =
        [](const QString &name, const QString &description, const QList<Rule> &rules, bool numbering, const QString &operation = QStringLiteral("rename")) {
            Preset p;
            p.name = name;
            p.job.operation = operation;
            p.job.description = description;
            p.job.rules = rules;
            p.job.options.numbering = numbering;
            return p;
        };
    QList<Preset> list = {
        preset(i18nc("@item automator preset", "Add date and time"),
               i18nc("@info", "Adds date and time to beginning of the original name. Uncheck time rule if you don't need it"),
               {rule(RuleType::Simple, QStringLiteral("$Y-$M-$D")),
                rule(RuleType::Simple, QStringLiteral("~ $H.$m")),
                rule(RuleType::Simple, QStringLiteral("~ *"))},
               false),
        preset(i18nc("@item automator preset", "Add text after name"),
               i18nc("@info", "Adds a text after the name. Change \"text\" in the rule."),
               {rule(RuleType::Simple, QStringLiteral("~ text"))},
               false),
        preset(i18nc("@item automator preset", "Convert to mp4"),
               i18nc("@info", "Converts videos to mp4 with ffmpeg."),
               {rule(RuleType::Simple, QStringLiteral("~"))},
               false,
               QStringLiteral("convert:mp4")),
        preset(i18nc("@item automator preset", "Extract audio track from a video"),
               i18nc("@info", "Saves the sound of a video as an m4a file next to it, with ffmpeg."),
               {rule(RuleType::Simple, QStringLiteral("~"))},
               false,
               QStringLiteral("extract-audio")),
        preset(i18nc("@item automator preset", "Fix MP3 song name"),
               i18nc("@info", "For MP3 music. Format as\n01 - Song\nusing embedded ID3 data"),
               {rule(RuleType::Mp3, QStringLiteral("$Track")),
                rule(RuleType::RegexReplace, QStringLiteral("(^[0-9]$)"), QStringLiteral("0$0")),
                rule(RuleType::Mp3, QStringLiteral("~ - $Artist")),
                rule(RuleType::Mp3, QStringLiteral("~ - $Song"))},
               false),
        preset(i18nc("@item automator preset", "Remove everything in brackets"),
               i18nc("@info", "Removes what is in (), [] and {} from the names."),
               {rule(RuleType::RegexReplace, QStringLiteral("\\s*[\\(\\[\\{][^\\)\\]\\}]*[\\)\\]\\}]"), QString())},
               false),
        preset(i18nc("@item automator preset", "Replace IMG_ with custom album name"),
               i18nc("@info", "Change \"Album\" in the rule to the name of the album."),
               {rule(RuleType::Replace, QStringLiteral("IMG_"), QStringLiteral("Album "))},
               false),
        preset(i18nc("@item automator preset", "Simple rename"),
               i18nc("@info", "The name with a number: ~ is the name, # the number."),
               {rule(RuleType::Simple, QStringLiteral("~ (##)"))},
               true),
        preset(i18nc("@item automator preset", "Update number sequence"),
               i18nc("@info", "The number at the end of the names becomes a new sequence."),
               {rule(RuleType::RegexReplace, QStringLiteral("\\d+$"), QStringLiteral("###"))},
               true),
    };
    const KConfigGroup group(KSharedConfig::openConfig(), QStringLiteral("Commander"));
    const QJsonObject saved = QJsonDocument::fromJson(group.readEntry(presetsConfigKey(), QByteArray())).object();
    for (auto it = saved.constBegin(); it != saved.constEnd(); ++it) {
        Preset p;
        p.name = it.key();
        p.job = fromJson(it.value().toObject());
        p.builtIn = false;
        list << p;
    }
    return list;
}

void FileAutomator::savePreset(const QString &name, const Job &job)
{
    KConfigGroup group(KSharedConfig::openConfig(), QStringLiteral("Commander"));
    QJsonObject saved = QJsonDocument::fromJson(group.readEntry(presetsConfigKey(), QByteArray())).object();
    saved.insert(name, toJson(job));
    group.writeEntry(presetsConfigKey(), QJsonDocument(saved).toJson(QJsonDocument::Compact));
    group.sync();
}

QStringList FileAutomator::imageFormats()
{
    return {QStringLiteral("jpg"),
            QStringLiteral("png"),
            QStringLiteral("webp"),
            QStringLiteral("avif"),
            QStringLiteral("heic"),
            QStringLiteral("jxl"),
            QStringLiteral("gif"),
            QStringLiteral("tiff"),
            QStringLiteral("bmp"),
            QStringLiteral("ico"),
            QStringLiteral("pdf")};
}

QStringList FileAutomator::videoFormats()
{
    return {QStringLiteral("mp4"),
            QStringLiteral("mkv"),
            QStringLiteral("webm"),
            QStringLiteral("mov"),
            QStringLiteral("mp3"),
            QStringLiteral("m4a"),
            QStringLiteral("ogg"),
            QStringLiteral("flac")};
}

// ---- The window ----

namespace
{
const char *const RuleTypeLabels[] = {"Simple", "Replace", "RegEx Replace", "MP3", "Image", "Video", "Document"};

/** One row of the naming rules: on or off, the type, what it does, up and down, and away. */
class RuleRow : public QWidget
{
public:
    RuleRow(const FileAutomator::Rule &rule, QWidget *parent)
        : QWidget(parent)
    {
        setObjectName(QStringLiteral("automatorRule"));
        auto *layout = new QHBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        up = new QToolButton(this);
        up->setText(QStringLiteral("↑"));
        up->setToolTip(i18nc("@info:tooltip", "Earlier"));
        down = new QToolButton(this);
        down->setText(QStringLiteral("↓"));
        down->setToolTip(i18nc("@info:tooltip", "Later"));
        enabled = new QCheckBox(this);
        enabled->setChecked(rule.enabled);
        type = new QComboBox(this);
        for (const char *label : RuleTypeLabels) {
            type->addItem(i18nc("@item:inlistbox automator rule", label));
        }
        type->setCurrentIndex(int(rule.type));
        pattern = new QLineEdit(rule.pattern, this);
        arrow = new QLabel(QStringLiteral("→"), this);
        caseSensitive = new QToolButton(this);
        caseSensitive->setText(QStringLiteral("A=a"));
        caseSensitive->setCheckable(true);
        caseSensitive->setChecked(!rule.caseSensitive);
        caseSensitive->setToolTip(i18nc("@info:tooltip", "Letter case does not matter"));
        replacement = new QLineEdit(rule.replacement, this);
        remove = new QToolButton(this);
        remove->setIcon(QIcon::fromTheme(QStringLiteral("edit-delete-remove"), QIcon::fromTheme(QStringLiteral("list-remove"))));
        remove->setToolTip(i18nc("@info:tooltip", "Remove the rule"));
        for (QWidget *widget : {static_cast<QWidget *>(up), static_cast<QWidget *>(down), static_cast<QWidget *>(enabled), static_cast<QWidget *>(type)}) {
            layout->addWidget(widget);
        }
        layout->addWidget(pattern, 1);
        layout->addWidget(caseSensitive);
        layout->addWidget(arrow);
        layout->addWidget(replacement, 1);
        layout->addWidget(remove);
        updateFields();
        connect(type, &QComboBox::currentIndexChanged, this, [this]() {
            updateFields();
        });
    }

    void updateFields()
    {
        const auto t = FileAutomator::RuleType(type->currentIndex());
        const bool replacing = t == FileAutomator::RuleType::Replace || t == FileAutomator::RuleType::RegexReplace;
        arrow->setVisible(replacing);
        replacement->setVisible(replacing);
        caseSensitive->setVisible(t == FileAutomator::RuleType::RegexReplace);
        pattern->setPlaceholderText(replacing ? i18nc("@info:placeholder", "Find") : i18nc("@info:placeholder", "~ (##)"));
    }

    FileAutomator::Rule rule() const
    {
        FileAutomator::Rule r;
        r.enabled = enabled->isChecked();
        r.type = FileAutomator::RuleType(type->currentIndex());
        r.pattern = pattern->text();
        r.replacement = replacement->text();
        r.caseSensitive = !caseSensitive->isChecked();
        return r;
    }

    QToolButton *up;
    QToolButton *down;
    QCheckBox *enabled;
    QComboBox *type;
    QLineEdit *pattern;
    QLabel *arrow;
    QToolButton *caseSensitive;
    QLineEdit *replacement;
    QToolButton *remove;
};

enum Column {
    NumberColumn,
    OperationColumn,
    FileColumn,
    NewNameColumn,
    SourceColumn,
    DestinationColumn,
    StateColumn,
    StatusColumn,
    ColumnCount
};
}

FileAutomatorDialog::FileAutomatorDialog(const KFileItemList &items, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(i18nc("@title:window", "File Automator"));
    setObjectName(QStringLiteral("fileAutomator"));
    setAcceptDrops(true);
    resize(1020, 620);

    auto *outer = new QHBoxLayout(this);
    auto *splitter = new QSplitter(this);
    outer->addWidget(splitter);

    // The left side: presets, the operation, the naming, as OneCommander's.
    auto *scroll = new QScrollArea(splitter);
    m_scroll = scroll;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *left = new QWidget(scroll);
    scroll->setWidget(left);
    auto *leftLayout = new QVBoxLayout(left);
    const auto heading = [left, leftLayout](const QString &text) {
        auto *label = new QLabel(text, left);
        QFont font = label->font();
        font.setPointSizeF(font.pointSizeF() * 1.5);
        label->setFont(font);
        leftLayout->addWidget(label);
    };

    heading(i18nc("@title:group", "Presets"));
    m_presets = new QListWidget(left);
    m_presets->setObjectName(QStringLiteral("automatorPresets"));
    // All the presets show, as in OneCommander, and the left side scrolls as a whole.
    m_presets->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_presets->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_presets->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    leftLayout->addWidget(m_presets);
    auto *saveAs = new QPushButton(i18nc("@action:button", "Save as"), left);
    saveAs->setObjectName(QStringLiteral("automatorSaveAs"));
    auto *saveRow = new QHBoxLayout;
    saveRow->addStretch();
    saveRow->addWidget(saveAs);
    leftLayout->addLayout(saveRow);

    heading(i18nc("@title:group", "Operation"));
    m_operation = new QComboBox(left);
    m_operation->setObjectName(QStringLiteral("automatorOperation"));
    m_operation->addItem(i18nc("@item:inlistbox", "Rename"), QStringLiteral("rename"));
    m_operation->addItem(i18nc("@item:inlistbox", "Run script"), QStringLiteral("script"));
    const bool magick =
        !QStandardPaths::findExecutable(QStringLiteral("magick")).isEmpty() || !QStandardPaths::findExecutable(QStringLiteral("convert")).isEmpty();
    const bool ffmpeg = !QStandardPaths::findExecutable(QStringLiteral("ffmpeg")).isEmpty();
    for (const QString &format : FileAutomator::imageFormats()) {
        const int index = m_operation->count();
        m_operation->addItem(i18nc("@item:inlistbox", "Convert to %1 (image)", format.toUpper()), QString(QStringLiteral("convert:") + format));
        if (!magick) {
            m_operation->setItemData(index, false, Qt::UserRole - 1); // needs ImageMagick
        }
    }
    for (const QString &format : FileAutomator::videoFormats()) {
        const int index = m_operation->count();
        m_operation->addItem(i18nc("@item:inlistbox", "Convert to %1 (video, sound)", format.toUpper()), QString(QStringLiteral("convert:") + format));
        if (!ffmpeg) {
            m_operation->setItemData(index, false, Qt::UserRole - 1);
        }
    }
    m_operation->addItem(i18nc("@item:inlistbox", "Extract audio track from a video"), QStringLiteral("extract-audio"));
    leftLayout->addWidget(m_operation);
    auto *descriptionRow = new QFormLayout;
    m_description = new QPlainTextEdit(left);
    m_description->setMaximumHeight(60);
    descriptionRow->addRow(i18nc("@label", "Description"), m_description);
    leftLayout->addLayout(descriptionRow);

    heading(i18nc("@title:group", "Naming"));
    leftLayout->addWidget(new QLabel(i18nc("@label", "Destination folder rules"), left));
    m_destination = new QLineEdit(left);
    m_destination->setObjectName(QStringLiteral("automatorDestination"));
    m_destination->setPlaceholderText(i18nc("@info:placeholder", "Same as source folder"));
    m_destination->setToolTip(i18nc("@info:tooltip", "A folder relative to each file's folder, or a whole path; ~, $Y, $M and the like work here too."));
    leftLayout->addWidget(m_destination);
    m_showFolders = new QCheckBox(i18nc("@option:check", "Show Source and Destination columns in the files list"), left);
    leftLayout->addWidget(m_showFolders);

    leftLayout->addWidget(new QLabel(i18nc("@label", "File naming rules"), left));
    auto *rulesBox = new QWidget(left);
    m_rulesLayout = new QVBoxLayout(rulesBox);
    m_rulesLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->addWidget(rulesBox);
    auto *addRule = new QPushButton(i18nc("@action:button", "Add rule"), left);
    addRule->setObjectName(QStringLiteral("automatorAddRule"));
    auto *addRow = new QHBoxLayout;
    addRow->addStretch();
    addRow->addWidget(addRule);
    leftLayout->addLayout(addRow);

    auto *form = new QFormLayout;
    m_forcedExtension = new QLineEdit(left);
    form->addRow(i18nc("@label", "Forced new file extension"), m_forcedExtension);
    m_numbering = new QCheckBox(i18nc("@option:check", "Convert # into sequential number starting at"), left);
    m_numberStart = new QSpinBox(left);
    m_numberStart->setRange(0, 999999);
    form->addRow(m_numbering, m_numberStart);
    m_replaceInvalid = new QCheckBox(i18nc("@option:check", "Replace invalid characters with"), left);
    m_invalidReplacement = new QLineEdit(left);
    form->addRow(m_replaceInvalid, m_invalidReplacement);
    const auto caseBox = [left]() {
        auto *box = new QComboBox(left);
        box->addItem(i18nc("@item:inlistbox letter case", "Unchanged"));
        box->addItem(i18nc("@item:inlistbox letter case", "UPPERCASE"));
        box->addItem(i18nc("@item:inlistbox letter case", "lowercase"));
        return box;
    };
    m_nameCase = caseBox();
    m_extensionCase = caseBox();
    form->addRow(i18nc("@label", "File name letter case"), m_nameCase);
    form->addRow(i18nc("@label", "Extension letter case"), m_extensionCase);
    leftLayout->addLayout(form);
    leftLayout->addStretch();

    // The right side: the files and what happens to them.
    auto *right = new QWidget(splitter);
    auto *rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    m_table = new QTableWidget(0, ColumnCount, right);
    m_table->setObjectName(QStringLiteral("automatorFiles"));
    m_table->setHorizontalHeaderLabels({QStringLiteral("#"),
                                        i18nc("@title:column", "Operation"),
                                        i18nc("@title:column", "File"),
                                        i18nc("@title:column", "New file name"),
                                        i18nc("@title:column", "Source"),
                                        i18nc("@title:column", "Destination"),
                                        QString(),
                                        i18nc("@title:column", "Status")});
    m_table->verticalHeader()->hide();
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->horizontalHeader()->setSectionResizeMode(FileColumn, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(NewNameColumn, QHeaderView::Stretch);
    m_table->setColumnWidth(NumberColumn, 36);
    m_table->setColumnWidth(StateColumn, 24);
    rightLayout->addWidget(m_table);
    auto *buttons = new QHBoxLayout;
    auto *preview = new QPushButton(i18nc("@action:button", "Preview"), right);
    m_processButton = new QPushButton(i18nc("@action:button", "Process"), right);
    m_processButton->setObjectName(QStringLiteral("automatorProcess"));
    m_cancelButton = new QPushButton(i18nc("@action:button", "Cancel"), right);
    m_cancelButton->setEnabled(false);
    auto *clear = new QPushButton(i18nc("@action:button", "Clear"), right);
    m_progress = new QProgressBar(right);
    m_progress->setTextVisible(false);
    for (QWidget *widget :
         {static_cast<QWidget *>(preview), static_cast<QWidget *>(m_processButton), static_cast<QWidget *>(m_cancelButton), static_cast<QWidget *>(clear)}) {
        buttons->addWidget(widget);
    }
    buttons->addWidget(m_progress, 1);
    rightLayout->addLayout(buttons);
    // The left side scrolls up and down only, and is wide enough for what it holds.
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setMinimumWidth(left->minimumSizeHint().width() + scroll->verticalScrollBar()->sizeHint().width());
    splitter->setCollapsible(0, false);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({430, 590});

    // What changes the names shows them again.
    connect(m_presets, &QListWidget::currentRowChanged, this, &FileAutomatorDialog::loadPreset);
    connect(saveAs, &QPushButton::clicked, this, [this]() {
        bool ok = false;
        const QString name =
            QInputDialog::getText(this, i18nc("@title:window", "Save Preset"), i18nc("@label", "Name of the preset:"), QLineEdit::Normal, QString(), &ok);
        if (ok && !name.trimmed().isEmpty()) {
            FileAutomator::savePreset(name.trimmed(), job());
            fillPresets();
        }
    });
    connect(addRule, &QPushButton::clicked, this, [this]() {
        addRuleRow(FileAutomator::Rule());
        updatePreview();
    });
    connect(m_operation, &QComboBox::currentIndexChanged, this, &FileAutomatorDialog::updatePreview);
    for (QLineEdit *edit : {m_destination, m_forcedExtension, m_invalidReplacement}) {
        connect(edit, &QLineEdit::textChanged, this, &FileAutomatorDialog::updatePreview);
    }
    for (QCheckBox *box : {m_numbering, m_replaceInvalid, m_showFolders}) {
        connect(box, &QCheckBox::toggled, this, &FileAutomatorDialog::updatePreview);
    }
    connect(m_numberStart, &QSpinBox::valueChanged, this, &FileAutomatorDialog::updatePreview);
    connect(m_nameCase, &QComboBox::currentIndexChanged, this, &FileAutomatorDialog::updatePreview);
    connect(m_extensionCase, &QComboBox::currentIndexChanged, this, &FileAutomatorDialog::updatePreview);
    connect(preview, &QPushButton::clicked, this, &FileAutomatorDialog::updatePreview);
    connect(m_processButton, &QPushButton::clicked, this, &FileAutomatorDialog::process);
    connect(m_cancelButton, &QPushButton::clicked, this, [this]() {
        m_nextRow = -1;
        if (m_process) {
            m_process->kill();
        }
        if (m_job) {
            m_job->kill();
        }
        m_cancelButton->setEnabled(false);
        m_processButton->setEnabled(true);
    });
    connect(clear, &QPushButton::clicked, this, [this]() {
        m_items.clear();
        updatePreview();
    });

    for (QWidget *widget : {static_cast<QWidget *>(m_operation),
                            static_cast<QWidget *>(m_numberStart),
                            static_cast<QWidget *>(m_nameCase),
                            static_cast<QWidget *>(m_extensionCase)}) {
        scrollPastWheel(widget);
    }
    m_items = items;
    fillPresets();
    // OneCommander starts with its Simple rename.
    for (int i = 0; i < m_presets->count(); ++i) {
        if (m_presets->item(i)->data(Qt::UserRole + 1).toString() == QLatin1String("simple")) {
            m_presets->setCurrentRow(i);
        }
    }
    if (m_ruleRows.isEmpty()) {
        FileAutomator::Job start;
        start.rules = {FileAutomator::Rule()};
        start.rules.first().pattern = QStringLiteral("~ (##)");
        setJob(start);
    }
}

FileAutomatorDialog::~FileAutomatorDialog() = default;

void FileAutomatorDialog::fillPresets()
{
    QSignalBlocker blocker(m_presets);
    m_presets->clear();
    const QList<FileAutomator::Preset> list = FileAutomator::presets();
    static const char *const ids[] = {"date", "text", "mp4", "audio", "mp3", "brackets", "album", "simple", "sequence"};
    for (int i = 0; i < list.size(); ++i) {
        const FileAutomator::Preset &preset = list.at(i);
        const bool program = preset.job.operation != QLatin1String("rename");
        auto *item = new QListWidgetItem(QIcon::fromTheme(program ? QStringLiteral("system-run") : QStringLiteral("edit-rename")), preset.name, m_presets);
        item->setData(Qt::UserRole, FileAutomator::toJson(preset.job));
        item->setData(Qt::UserRole + 1, preset.builtIn && i < int(std::size(ids)) ? QString::fromLatin1(ids[i]) : QString());
    }
    const int rowHeight = qMax(m_presets->sizeHintForRow(0), fontMetrics().height() + 6);
    m_presets->setFixedHeight(rowHeight * m_presets->count() + 2 * m_presets->frameWidth() + 2);
}

void FileAutomatorDialog::loadPreset(int index)
{
    if (index < 0 || index >= m_presets->count()) {
        return;
    }
    setJob(FileAutomator::fromJson(m_presets->item(index)->data(Qt::UserRole).toJsonObject()));
}

void FileAutomatorDialog::addRuleRow(const FileAutomator::Rule &rule)
{
    auto *row = new RuleRow(rule, this);
    scrollPastWheel(row->type);
    m_rulesLayout->addWidget(row);
    m_ruleRows << row;
    const auto changed = [this]() {
        updatePreview();
    };
    connect(row->enabled, &QCheckBox::toggled, this, changed);
    connect(row->type, &QComboBox::currentIndexChanged, this, changed);
    connect(row->pattern, &QLineEdit::textChanged, this, changed);
    connect(row->replacement, &QLineEdit::textChanged, this, changed);
    connect(row->caseSensitive, &QToolButton::toggled, this, changed);
    connect(row->remove, &QToolButton::clicked, this, [this, row]() {
        m_ruleRows.removeAll(row);
        row->deleteLater();
        updatePreview();
    });
    const auto moveBy = [this, row](int step) {
        const int from = int(m_ruleRows.indexOf(row));
        const int to = from + step;
        if (from < 0 || to < 0 || to >= m_ruleRows.size()) {
            return;
        }
        m_ruleRows.move(from, to);
        m_rulesLayout->removeWidget(row);
        m_rulesLayout->insertWidget(to, row);
        updatePreview();
    };
    connect(row->up, &QToolButton::clicked, this, [moveBy]() {
        moveBy(-1);
    });
    connect(row->down, &QToolButton::clicked, this, [moveBy]() {
        moveBy(1);
    });
}

void FileAutomatorDialog::clearRuleRows()
{
    for (QWidget *row : std::as_const(m_ruleRows)) {
        row->hide();
        row->deleteLater();
    }
    m_ruleRows.clear();
}

FileAutomator::Job FileAutomatorDialog::job() const
{
    FileAutomator::Job job;
    job.operation = m_operation->currentData().toString();
    job.description = m_description->toPlainText();
    for (QWidget *row : m_ruleRows) {
        job.rules << static_cast<RuleRow *>(row)->rule();
    }
    FileAutomator::Options &o = job.options;
    o.destination = m_destination->text();
    o.forcedExtension = m_forcedExtension->text();
    o.numbering = m_numbering->isChecked();
    o.numberStart = m_numberStart->value();
    o.replaceInvalid = m_replaceInvalid->isChecked();
    o.invalidReplacement = m_invalidReplacement->text();
    o.nameCase = FileAutomator::LetterCase(m_nameCase->currentIndex());
    o.extensionCase = FileAutomator::LetterCase(m_extensionCase->currentIndex());
    o.showFolders = m_showFolders->isChecked();
    // A conversion gives the files the extension of its format; extracting the sound gives m4a.
    if (job.operation.startsWith(QLatin1String("convert:")) && o.forcedExtension.isEmpty()) {
        o.forcedExtension = job.operation.mid(8);
    } else if (job.operation == QLatin1String("extract-audio") && o.forcedExtension.isEmpty()) {
        o.forcedExtension = QStringLiteral("m4a");
    }
    return job;
}

void FileAutomatorDialog::setJob(const FileAutomator::Job &job)
{
    m_loading = true;
    const int operation = m_operation->findData(job.operation.startsWith(QLatin1String("script:")) ? QStringLiteral("script") : job.operation);
    m_operation->setCurrentIndex(qMax(0, operation));
    m_description->setPlainText(job.description);
    clearRuleRows();
    for (const FileAutomator::Rule &rule : job.rules) {
        addRuleRow(rule);
    }
    const FileAutomator::Options &o = job.options;
    m_destination->setText(o.destination);
    m_forcedExtension->setText(o.forcedExtension);
    m_numbering->setChecked(o.numbering);
    m_numberStart->setValue(o.numberStart);
    m_replaceInvalid->setChecked(o.replaceInvalid);
    m_invalidReplacement->setText(o.invalidReplacement);
    m_nameCase->setCurrentIndex(int(o.nameCase));
    m_extensionCase->setCurrentIndex(int(o.extensionCase));
    m_showFolders->setChecked(o.showFolders);
    m_loading = false;
    updatePreview();
}

KFileItemList FileAutomatorDialog::items() const
{
    return m_items;
}

void FileAutomatorDialog::addItems(const KFileItemList &items)
{
    for (const KFileItem &item : items) {
        if (!m_items.contains(item)) {
            m_items << item;
        }
    }
    updatePreview();
}

QStringList FileAutomatorDialog::newNames() const
{
    const FileAutomator::Job current = job();
    const bool tagged = std::any_of(current.rules.cbegin(), current.rules.cend(), [](const FileAutomator::Rule &rule) {
        return rule.enabled && rule.type >= FileAutomator::RuleType::Mp3;
    });
    QStringList names;
    for (int i = 0; i < m_items.size(); ++i) {
        const KFileItem &item = m_items.at(i);
        const QHash<QString, QString> tags = tagged && item.isLocalFile() ? FileAutomator::tagsOf(item.localPath()) : QHash<QString, QString>();
        names << FileAutomator::newName(item.name(), item.isDir(), current, i, item.time(KFileItem::ModificationTime), tags);
    }
    return names;
}

void FileAutomatorDialog::updatePreview()
{
    if (m_loading) {
        return;
    }
    const FileAutomator::Job current = job();
    const QStringList names = newNames();
    m_table->setColumnHidden(SourceColumn, !current.options.showFolders);
    m_table->setColumnHidden(DestinationColumn, !current.options.showFolders);
    m_table->setRowCount(int(m_items.size()));
    QSet<QString> seen;
    bool valid = !m_items.isEmpty();
    const QString operationText = m_operation->currentText();
    for (int row = 0; row < m_items.size(); ++row) {
        const KFileItem &item = m_items.at(row);
        const QString folder = item.url().adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash).toLocalFile();
        const QString destination = FileAutomator::destinationFolder(folder, item.name(), current, row, item.time(KFileItem::ModificationTime));
        const QString target = destination + QLatin1Char('/') + names.at(row);
        // Two files must not end up with one name, and a new name must not be a file that is there and is not renamed.
        const bool clash = names.at(row).isEmpty() || seen.contains(target)
            || (target != item.localPath() && QFileInfo::exists(target) && current.operation == QLatin1String("rename"));
        seen.insert(target);
        valid = valid && !clash;
        m_table->setItem(row, NumberColumn, new QTableWidgetItem(QString::number(row + 1)));
        m_table->setItem(row, OperationColumn, new QTableWidgetItem(operationText));
        m_table->setItem(row, FileColumn, new QTableWidgetItem(item.name()));
        auto *newItem = new QTableWidgetItem(names.at(row));
        if (clash) {
            newItem->setForeground(Qt::red);
            newItem->setToolTip(i18nc("@info:tooltip", "Another file has this name"));
        }
        m_table->setItem(row, NewNameColumn, newItem);
        m_table->setItem(row, SourceColumn, new QTableWidgetItem(folder));
        m_table->setItem(row, DestinationColumn, new QTableWidgetItem(destination));
        auto *state = new QTableWidgetItem;
        state->setBackground(clash ? QColor(207, 34, 46) : QColor(108, 190, 69));
        m_table->setItem(row, StateColumn, state);
        m_table->setItem(row, StatusColumn, new QTableWidgetItem(clash ? i18nc("@info status", "Name taken") : QString()));
    }
    m_processButton->setEnabled(valid && m_nextRow < 0);
    m_plannedNames = names;
}

void FileAutomatorDialog::process()
{
    if (m_items.isEmpty() || m_nextRow >= 0) {
        return;
    }
    QString operation = m_operation->currentData().toString();
    if (operation == QLatin1String("script")) {
        // A script of the scripts folder, or any program, runs once for each file with its old and new paths.
        const QString scripts = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QLatin1String("/scripts");
        const QString script = QFileDialog::getOpenFileName(this, i18nc("@title:window", "Script to Run"), scripts);
        if (script.isEmpty()) {
            return;
        }
        setProperty("script", script);
    }
    m_plannedNames = newNames();
    m_failures = 0;
    m_nextRow = 0;
    m_progress->setRange(0, int(m_items.size()));
    m_progress->setValue(0);
    m_processButton->setEnabled(false);
    m_cancelButton->setEnabled(true);
    processNext();
}

void FileAutomatorDialog::processNext()
{
    if (m_nextRow < 0) {
        return;
    }
    if (m_nextRow >= m_items.size()) {
        m_nextRow = -1;
        m_cancelButton->setEnabled(false);
        m_processButton->setEnabled(true);
        Q_EMIT processed(m_failures);
        return;
    }
    const int row = m_nextRow;
    const KFileItem item = m_items.at(row);
    const FileAutomator::Job current = job();
    const QString folder = item.url().adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash).toLocalFile();
    const QString destination = FileAutomator::destinationFolder(folder, item.name(), current, row, item.time(KFileItem::ModificationTime));
    const QString target = destination + QLatin1Char('/') + m_plannedNames.value(row);
    QDir().mkpath(destination);
    if (m_table->item(row, StatusColumn)) {
        m_table->item(row, StatusColumn)->setText(i18nc("@info status", "Working…"));
    }

    const QString operation = m_operation->currentData().toString();
    if (operation == QLatin1String("rename")) {
        if (target == item.localPath()) {
            finishFile(row, true, i18nc("@info status", "Unchanged"));
            return;
        }
        KIO::CopyJob *move = KIO::moveAs(item.url(), QUrl::fromLocalFile(target), KIO::HideProgressInfo);
        m_job = move;
        connect(move, &KJob::result, this, [this, row](KJob *job) {
            finishFile(row, job->error() == 0, job->error() == 0 ? i18nc("@info status", "Done") : job->errorString());
        });
        return;
    }

    // The programs: ImageMagick and ffmpeg for conversions, or the chosen script.
    QString program;
    QStringList arguments;
    if (operation == QLatin1String("script")) {
        program = property("script").toString();
        arguments << item.localPath() << target;
    } else if (operation == QLatin1String("extract-audio")) {
        program = QStringLiteral("ffmpeg");
        arguments << QStringLiteral("-y") << QStringLiteral("-i") << item.localPath() << QStringLiteral("-vn") << QStringLiteral("-c:a")
                  << QStringLiteral("aac") << target;
    } else if (operation.startsWith(QLatin1String("convert:"))) {
        const QString format = operation.mid(8);
        if (FileAutomator::videoFormats().contains(format)) {
            program = QStringLiteral("ffmpeg");
            arguments << QStringLiteral("-y") << QStringLiteral("-i") << item.localPath() << target;
        } else {
            program = QStandardPaths::findExecutable(QStringLiteral("magick")).isEmpty() ? QStringLiteral("convert") : QStringLiteral("magick");
            arguments << item.localPath() << target;
        }
    }
    auto *process = new QProcess(this);
    m_process = process;
    process->setWorkingDirectory(folder);
    connect(process, &QProcess::finished, this, [this, row, process](int exitCode, QProcess::ExitStatus status) {
        const bool ok = status == QProcess::NormalExit && exitCode == 0;
        finishFile(row,
                   ok,
                   ok ? i18nc("@info status", "Done") : QString::fromLocal8Bit(process->readAllStandardError()).trimmed().section(QLatin1Char('\n'), -1));
        process->deleteLater();
    });
    connect(process, &QProcess::errorOccurred, this, [this, row, process](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            finishFile(row, false, i18nc("@info status", "Could not start %1", process->program()));
            process->deleteLater();
        }
    });
    process->start(program, arguments);
}

void FileAutomatorDialog::finishFile(int row, bool success, const QString &status)
{
    if (!success) {
        ++m_failures;
    }
    if (QTableWidgetItem *state = m_table->item(row, StateColumn)) {
        state->setBackground(success ? QColor(108, 190, 69) : QColor(207, 34, 46));
    }
    if (QTableWidgetItem *text = m_table->item(row, StatusColumn)) {
        text->setText(status);
    }
    m_progress->setValue(row + 1);
    if (m_nextRow >= 0) {
        ++m_nextRow;
        processNext();
    }
}

void FileAutomatorDialog::scrollPastWheel(QWidget *widget)
{
    widget->setFocusPolicy(Qt::StrongFocus);
    widget->installEventFilter(this);
}

bool FileAutomatorDialog::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Wheel) {
        auto *widget = qobject_cast<QWidget *>(watched);
        if (widget && !widget->hasFocus() && m_scroll->isAncestorOf(widget)) {
            QCoreApplication::sendEvent(m_scroll->verticalScrollBar(), event);
            return true;
        }
    }
    return QDialog::eventFilter(watched, event);
}

void FileAutomatorDialog::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void FileAutomatorDialog::dropEvent(QDropEvent *event)
{
    // OneCommander's automator takes files dropped onto it into its list.
    KFileItemList dropped;
    for (const QUrl &url : event->mimeData()->urls()) {
        if (url.isLocalFile()) {
            dropped << KFileItem(url);
        }
    }
    addItems(dropped);
    event->acceptProposedAction();
}
