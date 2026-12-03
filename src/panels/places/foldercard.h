/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef FOLDERCARD_H
#define FOLDERCARD_H

#include <QList>
#include <QUrl>
#include <QWidget>

/**
 * @brief One of OneCommander's cards: a rounded card with a title and a list of folders, used for History (the folders opened last,
 * newest first) and for every favorite group. A click on a line opens that folder. The "+" button, when shown, asks to add the current folder.
 */
class FolderCard : public QWidget
{
    Q_OBJECT

public:
    explicit FolderCard(QWidget *parent = nullptr);

    QSize sizeHint() const override;

    void setTitle(const QString &title);
    QString title() const;
    /** Shows the "+" button at the right of the title. */
    void setPlusShown(bool shown);
    void setMaxEntries(int count);
    /** Makes a click on the title emit @c titleClicked, as the Network card opens the network. */
    void setTitleClickable(bool clickable);
    /** Shows OneCommander's "…" button in the title, left of the "+"; a click emits @c menuRequested. */
    void setMenuShown(bool shown);
    /** The names shown for the folders, in their order; a folder without one shows its own name. */
    void setNames(const QStringList &names);

    /** The folders shown: the first entries of @p urls, as many as the card allows. */
    void setUrls(const QList<QUrl> &urls);
    QList<QUrl> urls() const;

    static constexpr int MaxEntries = 6;

Q_SIGNALS:
    void urlActivated(const QUrl &url);
    void plusClicked();
    void titleClicked();
    /** The "…" button was clicked; @p globalPos is under it, where its menu opens. */
    void menuRequested(const QPoint &globalPos);
    /** A folder of the card was clicked with the right mouse button. */
    void urlContextMenuRequested(const QUrl &url, const QPoint &globalPos);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    QRect lineRect(int index) const;
    /** The line a drop at @p pos goes to, or -1. */
    int dropIndexAt(const QPoint &pos) const;
    int m_dropIndex = -1;
    /** The line under the mouse, lit up as OneCommander's sidebar does, or -1. */
    int m_hoverIndex = -1;

public:
    /** The line the mouse is over, or -1. */
    int hoveredIndex() const
    {
        return m_hoverIndex;
    }

private:
    QRect plusRect() const;
    QRect menuRect() const;
    QString nameAt(int index) const;
    bool m_menuShown = false;
    QStringList m_names;

    QList<QUrl> m_urls;
    QString m_title;
    bool m_plusShown = false;
    bool m_titleClickable = false;
    int m_maxEntries = MaxEntries;
};

#endif
