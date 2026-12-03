/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef COLUMNSSTRIP_H
#define COLUMNSSTRIP_H

#include "dolphin_export.h"

#include <QElapsedTimer>
#include <QList>
#include <QPointer>
#include <QSplitter>
#include <QTimer>
#include <QUrl>

#include <functional>

class KFileItem;
class KFileItemModel;
class KItemListController;
class QResizeEvent;

/**
 * @brief Miller columns: a horizontal strip with one column per folder of the current path, the current folder last.
 *
 * The columns share the width of the strip and can be resized by dragging the dividers
 * between them. If there is not enough room for all of them, the columns that are farthest
 * back in the path are hidden, so the strip never needs to be scrolled.
 *
 * Every column lists the contents of one folder and highlights the child that leads to the
 * next column. Clicking a folder asks for navigation to it via urlRequested() and the owner
 * answers by calling setUrl(), which reuses matching columns and trims or appends the rest.
 */
class DOLPHIN_EXPORT ColumnsStrip : public QSplitter
{
    Q_OBJECT

public:
    explicit ColumnsStrip(QWidget *parent = nullptr);
    ~ColumnsStrip() override;

    /** Shows the columns for @p url. Does not emit urlRequested(). */
    void setUrl(const QUrl &url);
    QUrl url() const;

    void setShowHiddenFiles(bool show);

    /**
     * The model of the list under the strip. The column of the shown folder uses it instead of reading the
     * folder a second time, so it lists what the list lists.
     */
    void setCurrentFolderModel(KFileItemModel *model);

    /**
     * A first column before the folders, as OneCommander's "This PC" with the drives. @p rootOf names the folder a
     * column path starts from (the drive's mount point); the folders above it get no column. The strip shows
     * @p body but does not own it.
     */
    void setFirstColumn(QWidget *body, const QString &title, const std::function<QUrl(const QUrl &)> &rootOf);

    /** Room at the left of the title row for a button over the strip's corner ("≡"). */
    void setLeadingSpace(int space);
    /** Room at the right end of the row of names, for the button over that corner. */
    void setTrailingSpace(int space);

    /** The column widened because the cursor rests on it ("Expand Column when cursor enters it"), or -1. */
    int expandedColumn() const;

    /** While locked, the dividers between the columns cannot be dragged (OneCommander's F8). Applies to every strip. */
    static void setResizingLocked(bool locked);
    static bool isResizingLocked();

Q_SIGNALS:
    /** Emitted when the user picks a folder in any column. */
    void urlRequested(const QUrl &url);
    /** Emitted when the user clicks a file in a column: OneCommander selects it in the list, in its folder. */
    void fileSelectionRequested(const QUrl &folder, const QUrl &file);
    /** The name over a column was clicked (OneCommander opens its path editor then); @p url is the column's folder,
     * empty for the first column. */
    void titleClicked(const QUrl &url);

protected:
    QSplitterHandle *createHandle() override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    struct Column {
        QUrl url;
        QWidget *widget = nullptr;
        /** A narrow strip with the name of the folder, shown instead of the column while it is hidden. */
        QWidget *label = nullptr;
        KFileItemModel *model = nullptr;
        KItemListController *controller = nullptr;
        /** "Empty", over the list of a folder that has nothing in it. */
        QWidget *emptyLabel = nullptr;
        /** Whether the column lists with the model of the list under the strip, which it does not own. */
        bool sharesModel = false;
        /** The name of the folder over the list. */
        QWidget *title = nullptr;
    };

    Column createColumn(const QUrl &url, KFileItemModel *sharedModel = nullptr);
    void removeLastColumn();
    /** Sets the sizes, over OneCommander's "Expand duration" when a column expands or folds, or new ones come. */
    void applySizes(const QList<int> &target);
    static bool isExpandingOnHover();
    void selectChild(Column &column, const QUrl &childUrl);
    void slotItemActivated(const Column &column, int index);
    /** Hides the columns that do not fit and distributes the width among the others. */
    void updateColumnLayout();

private:
    QList<Column> m_columns;
    /** Takes the width the columns do not need, so that they do not have to be stretched. */
    QWidget *m_filler = nullptr;
    /** The width wanted for each column, by position in the path. It is what the user dragged them to. */
    QList<int> m_columnWidths;
    int m_firstVisibleColumn = 0;
    int m_leadingSpace = 0;
    int m_trailingSpace = 0;
    int m_hoverColumn = -1;
    int m_pendingHoverColumn = -1;
    QTimer *m_hoverTimer = nullptr;
    QTimer *m_sizeTimer = nullptr;
    QElapsedTimer m_sizeClock;
    bool m_animateNextLayout = false;
    /** How many columns came with the last change of folder, to grow them in. */
    int m_addedColumns = 0;
    QUrl m_url;
    bool m_showHiddenFiles = false;
    /** The file clicked last and when, so that a second click on it opens it. */
    QUrl m_lastClickedFile;
    QPointer<KFileItemModel> m_currentFolderModel;
    QPointer<QWidget> m_firstColumnBody;
    QString m_firstColumnTitle;
    std::function<QUrl(const QUrl &)> m_rootOf;
    QElapsedTimer m_lastClickTime;
};

#endif
