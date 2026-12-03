/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef DRIVESCARD_H
#define DRIVESCARD_H

#include <QIcon>
#include <QList>
#include <QPersistentModelIndex>
#include <QUrl>
#include <QWidget>

class QTimer;

/**
 * @brief OneCommander's Drives card: a rounded card above the places with one line per drive,
 * its mount point, a bar for how full it is and "used / total GB". A click on a line opens the drive.
 */
class DrivesCard : public QWidget
{
    Q_OBJECT

public:
    explicit DrivesCard(QWidget *parent = nullptr);

    QSize sizeHint() const override;

    /** The title of the card: "Drives", or the alias that was set for it. */
    QString title() const;
    /** The name of the first column pane, with the drives: OneCommander's "Root folder alias". */
    static QString columnTitle();

    /** The mount points shown, in order. */
    QStringList mountPoints() const;

    /** "1,204 / 1,991 GB" for the used and total bytes. */
    static QString usageText(qint64 usedBytes, qint64 totalBytes);

    /** The names shown, in order. */
    QStringList names() const;

    /**
     * As the first column of OneCommander's column pane ("This PC"): no card, title or "…", and the drive of
     * the current folder (see setCurrentPath()) highlighted.
     */
    void setColumnStyle(bool column);
    /** The drive that holds @p path is the one highlighted in the column style. */
    void setCurrentPath(const QString &path);
    /** The mount point that holds @p path: the longest of the drives' mount points it is in, or empty. */
    QString mountPointOf(const QString &path) const;

Q_SIGNALS:
    void driveActivated(const QUrl &url);
    /** The "Hide drives from sidebar" entry of the context menu was chosen. */
    void hideRequested();
    /** OneCommander's "…" button of the card was clicked. */
    void menuRequested(const QPoint &globalPos);
    /** A drive was clicked with the right mouse button; @p url is empty for a drive that is not mounted. */
    void driveContextMenuRequested(const QUrl &url, const QPoint &globalPos);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    struct Drive {
        QString path;
        QString name;
        QIcon icon;
        qint64 total = 0;
        qint64 used = 0;
        /** For a drive that is not mounted: its entry in the places, which mounts it. */
        QPersistentModelIndex device;
    };
    void refresh();
    static QString displayName(const Drive &drive);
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
    QRect menuRect() const;
    void activate(int index);

    QList<Drive> m_drives;
    QPersistentModelIndex m_pendingSetup;
    bool m_columnStyle = false;
    QString m_currentPath;
    QTimer *m_timer = nullptr;
};

#endif
