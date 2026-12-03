/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef FILEAUTOMATOR_H
#define FILEAUTOMATOR_H

#include <KFileItem>

#include <QDateTime>
#include <QDialog>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QPointer>
#include <QString>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QListWidget;
class QProgressBar;
class QPushButton;
class QSpinBox;
class QTableWidget;
class QPlainTextEdit;
class QVBoxLayout;
class QProcess;
class QScrollArea;
class KJob;

/**
 * OneCommander's File Automator: files get new names from a list of naming rules, and are renamed (or moved), handed
 * to a script, or converted to another format, with a preview of every new name first.
 *
 * A rule builds on the name the rules before it made: in a pattern "~" is that name (the original one for the first
 * rule), "*" is the original name, a run of "#" becomes the number of the file in the list, and "$Y", "$M", "$D",
 * "$H", "$m" and "$S" are the date and time the file was changed. The MP3, Image, Video and Document rules know the
 * tags of the file as well ("$Artist", "$Song", "$Width", "$Author" and so on).
 */
namespace FileAutomator
{
enum class RuleType {
    Simple,
    Replace,
    RegexReplace,
    Mp3,
    Image,
    Video,
    Document,
};

struct Rule {
    bool enabled = true;
    RuleType type = RuleType::Simple;
    /** The pattern of a Simple, MP3, Image, Video or Document rule; what is looked for in a Replace or RegEx rule. */
    QString pattern = QStringLiteral("~");
    /** What a Replace or RegEx rule puts in its place ("$1" and the like are the groups of a regular expression). */
    QString replacement;
    bool caseSensitive = false;
};

enum class LetterCase {
    Unchanged,
    Upper,
    Lower,
};

struct Options {
    /** Empty, or a folder for the files: relative to the folder of each file, or a whole path. The same patterns as the rules. */
    QString destination;
    QString forcedExtension;
    bool numbering = true;
    int numberStart = 1;
    bool replaceInvalid = true;
    QString invalidReplacement = QStringLiteral("_");
    LetterCase nameCase = LetterCase::Unchanged;
    LetterCase extensionCase = LetterCase::Unchanged;
    bool showFolders = false;
};

/** What happens to the files: "rename", "script:<path>", "convert:<extension>" or "extract-audio". */
struct Job {
    QString operation = QStringLiteral("rename");
    QString description;
    QList<Rule> rules;
    Options options;
};

struct Preset {
    QString name;
    Job job;
    bool builtIn = true;
};

/** The tags a rule can name for the file at @p path ("Artist", "Song", "Width", …), empty if the file has none. */
QHash<QString, QString> tagsOf(const QString &path);

/**
 * The new name (with its extension) of a file called @p fileName, the @p index -th of the list (from 0), changed at
 * @p modified, with @p tags (see tagsOf()).
 */
QString newName(const QString &fileName, bool isFolder, const Job &job, int index, const QDateTime &modified, const QHash<QString, QString> &tags = {});

/** The folder a file of the folder @p sourceFolder goes to: @p sourceFolder itself unless the job names another. */
QString destinationFolder(const QString &sourceFolder, const QString &fileName, const Job &job, int index, const QDateTime &modified);

/** OneCommander's presets: Add date and time, Add text after name, Convert to mp4, Extract audio track from a video, Fix
 * MP3 song name, Remove everything in brackets, Replace IMG_ with custom album name, Simple rename, Update number
 * sequence. Then the ones the user saved. */
QList<Preset> presets();
void savePreset(const QString &name, const Job &job);

QJsonObject toJson(const Job &job);
Job fromJson(const QJsonObject &object);

/** The formats files can be converted to: images through ImageMagick, videos and sound through ffmpeg. */
QStringList imageFormats();
QStringList videoFormats();
}

/** OneCommander's File Automator window: presets, the operation, the naming rules, and the files with their new names. */
class FileAutomatorDialog : public QDialog
{
    Q_OBJECT
public:
    FileAutomatorDialog(const KFileItemList &items, QWidget *parent);
    ~FileAutomatorDialog() override;

    /** The job the window shows now. */
    FileAutomator::Job job() const;
    void setJob(const FileAutomator::Job &job);
    /** The new names of the files, in the order of the list, as the preview shows them. */
    QStringList newNames() const;
    /** The files in the list. */
    KFileItemList items() const;
    void addItems(const KFileItemList &items);

public Q_SLOTS:
    void updatePreview();
    /** Does the job with every file of the list: renames, converts or runs the script. */
    void process();

Q_SIGNALS:
    /** All files were handled; @p failures of them failed. */
    void processed(int failures);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    void addRuleRow(const FileAutomator::Rule &rule);
    void clearRuleRows();
    void loadPreset(int index);
    void fillPresets();
    /** The wheel over a box or a number field that is not being edited scrolls the left side instead of changing it. */
    void scrollPastWheel(QWidget *widget);
    void processNext();
    void finishFile(int row, bool success, const QString &status);

    KFileItemList m_items;
    QScrollArea *m_scroll;
    QListWidget *m_presets;
    QComboBox *m_operation;
    QPlainTextEdit *m_description;
    QLineEdit *m_destination;
    QCheckBox *m_showFolders;
    QVBoxLayout *m_rulesLayout;
    QList<QWidget *> m_ruleRows;
    QLineEdit *m_forcedExtension;
    QCheckBox *m_numbering;
    QSpinBox *m_numberStart;
    QCheckBox *m_replaceInvalid;
    QLineEdit *m_invalidReplacement;
    QComboBox *m_nameCase;
    QComboBox *m_extensionCase;
    QTableWidget *m_table;
    QPushButton *m_processButton;
    QPushButton *m_cancelButton;
    QProgressBar *m_progress;
    bool m_loading = false;

    // While processing: the next row, what failed, and the program or job at work.
    int m_nextRow = -1;
    int m_failures = 0;
    QStringList m_plannedNames;
    QPointer<QProcess> m_process;
    QPointer<KJob> m_job;
};

#endif
