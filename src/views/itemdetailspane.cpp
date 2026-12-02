/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "itemdetailspane.h"

#include "commandersettings.h"

#include <KActionCollection>
#include <KFileMetaData/Extractor>
#include <KFileMetaData/ExtractorCollection>
#include <KFileMetaData/PropertyInfo>
#include <KFileMetaData/SimpleExtractionResult>
#include <KFormat>
#include <KIO/PreviewJob>
#include <KIconLoader>
#include <KLocalizedString>
#include <KXmlGuiWindow>

#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLocale>
#include <QMimeDatabase>
#include <QPointer>
#include <QToolButton>
#include <QVBoxLayout>

namespace
{
constexpr int PictureSize = 72;
const char *const Keys[] = {"Name", "Type", "Created", "Modified", "Age", "Size"};
}

QStringList ItemDetailsPane::metadataSummary(const QString &path)
{
    using KFileMetaData::Property::Property;
    static const QList<Property> wanted = {KFileMetaData::Property::Width,
                                           KFileMetaData::Property::Height,
                                           KFileMetaData::Property::Duration,
                                           KFileMetaData::Property::Artist,
                                           KFileMetaData::Property::Title,
                                           KFileMetaData::Property::Album,
                                           KFileMetaData::Property::Genre,
                                           KFileMetaData::Property::BitRate,
                                           KFileMetaData::Property::PageCount,
                                           KFileMetaData::Property::Manufacturer,
                                           KFileMetaData::Property::Model};
    const QMimeType mime = QMimeDatabase().mimeTypeForFile(path);
    QStringList summary;
    KFileMetaData::ExtractorCollection extractors;
    QMap<KFileMetaData::Property::Property, QVariant> all;
    for (KFileMetaData::Extractor *extractor : extractors.fetchExtractors(mime.name())) {
        KFileMetaData::SimpleExtractionResult result(path, mime.name(), KFileMetaData::ExtractionResult::ExtractMetaData);
        extractor->extract(&result);
        const auto properties = result.properties();
        for (auto it = properties.cbegin(); it != properties.cend(); ++it) {
            all.insert(it.key(), it.value());
        }
    }
    for (const Property property : wanted) {
        const auto found = all.constFind(property);
        if (found == all.cend() || found->toString().isEmpty()) {
            continue;
        }
        const KFileMetaData::PropertyInfo info(property);
        summary << info.displayName() + QLatin1String(": ") + info.formatAsDisplayString(*found);
    }
    return summary;
}

ItemDetailsPane::ItemDetailsPane(QWidget *parent)
    : QWidget(parent)
{
    auto *outer = new QBoxLayout(QBoxLayout::LeftToRight, this);
    m_outer = outer;
    outer->setContentsMargins(6, 2, 6, 2);
    m_picture = new QLabel(this);
    m_picture->setFixedSize(PictureSize, PictureSize);
    m_picture->setAlignment(Qt::AlignCenter);
    outer->addWidget(m_picture);

    auto *text = new QVBoxLayout;
    text->setSpacing(0);
    m_summary = new QLabel(this);
    QFont bold = m_summary->font();
    bold.setBold(true);
    m_summary->setFont(bold);
    // The summary line has OneCommander's buttons beside it: cut, copy, rename and delete the selection.
    auto *summaryRow = new QHBoxLayout;
    summaryRow->setContentsMargins(0, 0, 0, 0);
    summaryRow->addWidget(m_summary, 1);
    const struct {
        const char *action;
        const char *icon;
        const char *tip;
    } buttons[] = {{"edit_cut", "edit-cut", "Cut"},
                   {"edit_copy", "edit-copy", "Copy"},
                   {"renamefile", "edit-rename", "Rename"},
                   {"movetotrash", "edit-delete", "Move to Trash"}};
    for (const auto &entry : buttons) {
        auto *button = new QToolButton(this);
        button->setObjectName(QString::fromLatin1(entry.action));
        button->setAutoRaise(true);
        button->setIcon(QIcon::fromTheme(QString::fromLatin1(entry.icon)));
        button->setIconSize(QSize(14, 14));
        button->setToolTip(i18nc("@info:tooltip", entry.tip));
        const QString name = QString::fromLatin1(entry.action);
        connect(button, &QToolButton::clicked, this, [this, name]() {
            // The action of the main window that has this name does the work, on the selection of the side that is active.
            if (auto *window = qobject_cast<KXmlGuiWindow *>(this->window())) {
                if (QAction *action = window->actionCollection()->action(name)) {
                    action->trigger();
                }
            }
        });
        summaryRow->addWidget(button);
    }
    text->addLayout(summaryRow);
    auto *grid = new QGridLayout;
    m_grid = grid;
    grid->setHorizontalSpacing(10);
    grid->setVerticalSpacing(0);
    for (const char *key : Keys) {
        auto *name = new QLabel(i18nc("@label details pane row", key), this);
        name->setEnabled(false);
        auto *value = new QLabel(this);
        value->setTextInteractionFlags(Qt::TextSelectableByMouse);
        value->setMinimumWidth(10);
        m_rows.append(qMakePair(name, value));
    }
    placeRows();
    text->addLayout(grid);
    m_metadata = new QLabel(this);
    m_metadata->setEnabled(false);
    m_metadata->setTextFormat(Qt::PlainText);
    m_metadata->setWordWrap(false);
    m_metadata->setMinimumWidth(10);
    text->addWidget(m_metadata);
    outer->addLayout(text, 1);
}

void ItemDetailsPane::placeRows()
{
    for (const auto &row : std::as_const(m_rows)) {
        m_grid->removeWidget(row.first);
        m_grid->removeWidget(row.second);
    }
    for (int column = 0; column < 4; ++column) {
        m_grid->setColumnStretch(column, 0);
        m_grid->setColumnMinimumWidth(column, 0);
    }
    for (int row = 0; row < m_rows.size(); ++row) {
        if (m_upright) {
            // One column of rows under the picture, as OneCommander's pane right of the list.
            m_grid->addWidget(m_rows.at(row).first, row, 0, Qt::AlignTop);
            m_grid->addWidget(m_rows.at(row).second, row, 1);
        } else {
            // Two columns of three rows keep the pane low.
            m_grid->addWidget(m_rows.at(row).first, row % 3, (row / 3) * 2, Qt::AlignTop);
            m_grid->addWidget(m_rows.at(row).second, row % 3, (row / 3) * 2 + 1);
        }
    }
    if (m_upright) {
        m_grid->setColumnStretch(1, 1);
    } else {
        m_grid->setColumnStretch(1, 3);
        m_grid->setColumnStretch(3, 2);
        m_grid->setColumnMinimumWidth(2, 12);
    }
}

void ItemDetailsPane::setUpright(bool upright)
{
    if (upright == m_upright) {
        return;
    }
    m_upright = upright;
    m_outer->setDirection(upright ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    m_outer->setAlignment(m_picture, upright ? Qt::AlignHCenter : Qt::Alignment());
    placeRows();
    // Upright, the rows come right under the picture and the rest of the height stays empty.
    if (upright) {
        m_outer->addStretch(1);
    } else if (QLayoutItem *stretch = m_outer->itemAt(m_outer->count() - 1); stretch && stretch->spacerItem()) {
        delete m_outer->takeAt(m_outer->count() - 1);
    }
    updateGeometry();
}

bool ItemDetailsPane::isUpright() const
{
    return m_upright;
}

QSize ItemDetailsPane::sizeHint() const
{
    return QSize(300, PictureSize + 8);
}

QString ItemDetailsPane::ageText(const QDateTime &time, const QDateTime &now)
{
    if (!time.isValid()) {
        return QString();
    }
    const qint64 days = qMax<qint64>(time.daysTo(now), 0);
    if (days < 45) {
        return i18nc("@item:intext age in days", "%1 d", days);
    }
    if (days < 730) {
        return i18nc("@item:intext age in months", "%1 M", days / 30);
    }
    return i18nc("@item:intext age in years", "%1 y", days / 365);
}

QString ItemDetailsPane::summaryText() const
{
    return m_summary->text();
}

QString ItemDetailsPane::textExcerpt(const QString &path, int lines)
{
    const QStringList types =
        CommanderSettings::stringValue(QStringLiteral("MetadataExcerpts"),
                                       QStringLiteral("txt,text,md,ini,xml,json,html,htm,config,conf,cfg,srt,sub,ascii,asc,readme,1st,url"))
            .split(QLatin1Char(','), Qt::SkipEmptyParts);
    const QString suffix = QFileInfo(path).suffix().toLower();
    bool listed = false;
    for (const QString &type : types) {
        listed = listed || type.trimmed().toLower() == suffix;
    }
    if (!listed || lines <= 0) {
        return QString();
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }
    // The first lines with something in them, from the first few kilobytes.
    const QStringList all = QString::fromUtf8(file.read(4096)).split(QLatin1Char('\n'));
    QStringList shown;
    for (const QString &line : all) {
        if (!line.trimmed().isEmpty()) {
            shown << line.trimmed();
        }
        if (shown.size() == lines) {
            break;
        }
    }
    return shown.join(QLatin1Char('\n'));
}

QString ItemDetailsPane::metadataText() const
{
    return m_metadata->text();
}

QString ItemDetailsPane::valueOf(const QString &key) const
{
    for (int i = 0; i < m_rows.size(); ++i) {
        if (QString::fromLatin1(Keys[i]) == key) {
            return m_rows.at(i).second->text();
        }
    }
    return QString();
}

void ItemDetailsPane::setContents(const KFileItem &folder, int itemCount, const KFileItemList &selection)
{
    ++m_generation;
    const KFormat format;
    QString summary = i18ncp("@info", "%1 item", "%1 items", itemCount);
    if (!selection.isEmpty()) {
        KIO::filesize_t total = 0;
        for (const KFileItem &item : selection) {
            if (item.isFile()) {
                total += item.size();
            }
        }
        summary += i18nc("@info separates the counts", ", ") + i18ncp("@info", "%1 selected", "%1 selected", selection.count());
        if (total > 0) {
            summary += QLatin1String(", ") + format.formatByteSize(total);
        }
    }
    m_summary->setText(summary);

    // One selected item is described; several or none describe the folder.
    const KFileItem item = selection.count() == 1 ? selection.first() : folder;
    QStringList values;
    if (item.isNull()) {
        for (const auto &row : std::as_const(m_rows)) {
            row.second->clear();
        }
        m_picture->clear();
        m_metadata->clear();
        return;
    }
    const QLocale locale;
    const QDateTime modified = item.time(KFileItem::ModificationTime);
    const QDateTime created = item.time(KFileItem::CreationTime);
    values = {item.name(),
              item.mimeComment(),
              created.isValid() ? locale.toString(created, QLocale::ShortFormat) : QString(),
              modified.isValid() ? locale.toString(modified, QLocale::ShortFormat) : QString(),
              ageText(modified),
              item.isDir() ? QString() : format.formatByteSize(item.size())};
    for (int i = 0; i < m_rows.size(); ++i) {
        m_rows.at(i).second->setText(values.at(i));
        m_rows.at(i).second->setToolTip(values.at(i));
    }

    // A file gets its thumbnail; until it comes, and for everything without one, the icon of its kind.
    // OneCommander's "Lines of text" (0 hides the line) and "Show text excerpts for these file types": the start of a
    // text file of those types, or what the file says about itself.
    const int lines = qBound(0, CommanderSettings::intValue(QStringLiteral("MetadataLineCount"), 3), 6);
    QString metadata;
    // OneCommander's "Show Metadata on network files" (on by default): off, a file on a network mount says nothing more.
    const bool onNetwork = item.isSlow();
    if (item.isFile() && item.isLocalFile() && lines > 0 && (!onNetwork || CommanderSettings::boolValue(QStringLiteral("ShowMetadataOnNetwork"), true))) {
        metadata = textExcerpt(item.localPath(), lines);
        if (metadata.isEmpty()) {
            metadata = metadataSummary(item.localPath()).join(QString::fromUtf8(" · "));
        }
    }
    m_metadata->setVisible(lines > 0);
    m_metadata->setWordWrap(lines > 1);
    m_metadata->setMaximumHeight(lines > 0 ? m_metadata->fontMetrics().lineSpacing() * lines + 2 : 0);
    m_metadata->setText(metadata);
    m_metadata->setToolTip(metadata);
    m_picture->setPixmap(QIcon::fromTheme(item.iconName()).pixmap(QSize(PictureSize / 2, PictureSize / 2), devicePixelRatioF()));
    if (item.isFile() && !selection.isEmpty()) {
        auto *job = new KIO::PreviewJob(KFileItemList{item}, QSize(PictureSize, PictureSize) * devicePixelRatioF());
        QPointer<ItemDetailsPane> self(this);
        const quint64 generation = m_generation;
        connect(job, &KIO::PreviewJob::gotPreview, this, [self, generation](const KFileItem &, const QPixmap &pixmap) {
            if (self && self->m_generation == generation) {
                self->m_picture->setPixmap(
                    pixmap.scaled(QSize(PictureSize, PictureSize) * self->devicePixelRatioF(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
            }
        });
        job->start();
    }
}
