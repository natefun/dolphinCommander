/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef VIEWHEADER_H
#define VIEWHEADER_H

#include "dolphin_export.h"
#include "dolphinview.h"

#include <QByteArray>
#include <QHash>
#include <QPointer>
#include <QWidget>

#include <functional>

class DolphinUrlNavigator;
class QAction;
class QBoxLayout;
class QLabel;
class QToolButton;

/**
 * @brief The header of a view: the name of the folder, how many items it has, back, forward and up
 * buttons for this view only, the buttons for the view mode, and a button for every way of sorting.
 */
class DOLPHIN_EXPORT ViewHeader : public QWidget
{
    Q_OBJECT

public:
    /** @p navigator keeps the history of @p view and must live as long as the header. */
    ViewHeader(DolphinView *view, DolphinUrlNavigator *navigator, QWidget *parent = nullptr);

    /** Follows @p view from now on, in place of the view it had. The container replaces its view to switch to the columns view and back. */
    void setView(DolphinView *view);

    /** Called with the menu button when it is clicked. The main window shows its menus there, as OneCommander has no menu bar. */
    static void setMenuHandler(std::function<void(QWidget *button)> handler);
    /** Gives the header the actions by name of the window @p from is in, for the buttons next to the folder name. */
    static void setActionProvider(std::function<QAction *(QWidget *from, const QString &name)> provider);

    /**
     * OneCommander's file views: "name-only", "default", "detailed", "thumbs-details", "adaptive" and
     * "thumbnail-grid". The mode a file view needs; the view has to be switched to it first.
     */
    static DolphinView::Mode fileViewMode(const QString &fileView);
    /** Gives @p view the previews, columns and size of @p fileView (its mode is set apart, see fileViewMode()). */
    static void applyFileView(DolphinView *view, const QString &fileView);
    /** The file view @p view looks like, or an empty string for none of them. */
    static QString fileViewOf(const DolphinView *view);

Q_SIGNALS:
    /** Emitted when a button of a view mode is clicked. The container sets the mode, as it may have to replace the view for it. */
    void viewModeRequested(DolphinView::Mode mode);
    /** Emitted when the button that shows the Miller columns again is clicked. */
    void millerColumnsRequested();

public:
    /** Shows the button that brings the Miller columns back, for while they are hidden. */
    void setMillerColumnsButtonShown(bool shown);

private:
    void connectView();
    void updateTitle();
    void updateCounts();
    /** OneCommander's buttons right of the folder name: sorting, file views, new items, the clipboard and the scripts. */
    void addTitleButtons(QBoxLayout *row);
    void updateNavigation();
    void updateModes();
    void updateSorting();
    void sortBy(const QByteArray &role);

private:
    DolphinView *m_view;
    DolphinUrlNavigator *m_navigator;
    QLabel *m_title = nullptr;
    QToolButton *m_millerColumnsButton = nullptr;
    QLabel *m_counts = nullptr;
    /** The size of what is selected and of everything shown, under the buttons. */
    QLabel *m_sizes = nullptr;
    QToolButton *m_back = nullptr;
    QToolButton *m_forward = nullptr;
    QToolButton *m_up = nullptr;
    QList<QToolButton *> m_modeButtons;
    /** OneCommander's toggle for listing folders above files, shown when the settings ask for it. */
    QToolButton *m_foldersFirst = nullptr;
    /** OneCommander's A-Z and Z-A buttons after it: the order of the current sorting. */
    QToolButton *m_ascending = nullptr;
    QToolButton *m_descending = nullptr;
    QHash<QByteArray, QToolButton *> m_sortButtons;
};

#endif
