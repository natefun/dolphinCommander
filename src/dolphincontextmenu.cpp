/*
 * SPDX-FileCopyrightText: 2006 Peter Penz (peter.penz@gmx.at) and Cvetoslav Ludmiloff
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "dolphincontextmenu.h"

#include "dolphin_contextmenusettings.h"
#include "dolphin_generalsettings.h"
#include "dolphinmainwindow.h"
#include "dolphinnewfilemenu.h"
#include "dolphinplacesmodelsingleton.h"
#include "dolphinremoveaction.h"
#include "dolphinviewcontainer.h"
#include "global.h"
#include "search/dolphinquery.h"
#include "settings/dolphinsettingsdialog.h"
#include "trash/dolphintrash.h"
#include "views/dolphinview.h"

#include <KActionCollection>
#include <KActionMenu>
#include <KFileItemListProperties>
#include <KHamburgerMenu>
#include <KIO/EmptyTrashJob>
#include <KIO/JobUiDelegate>
#include <KIO/JobUiDelegateFactory>
#include <KIO/OpenUrlJob>
#include <KIO/Paste>
#include <KIO/RestoreJob>
#include <KJobWidgets>
#include <KLocalizedString>
#include <KNewFileMenu>
#include <KStandardAction>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QPainter>
#include <QStyle>
#include <QWidgetAction>

DolphinContextMenu::DolphinContextMenu(DolphinMainWindow *parent,
                                       const KFileItem &fileInfo,
                                       const KFileItemList &selectedItems,
                                       const QUrl &baseUrl,
                                       KFileItemActions *fileItemActions)
    : QMenu(parent)
    , m_mainWindow(parent)
    , m_fileInfo(fileInfo)
    , m_baseUrl(baseUrl)
    , m_baseFileItem(nullptr)
    , m_selectedItems(selectedItems)
    , m_selectedItemsProperties(nullptr)
    , m_context(NoContext)
    , m_copyToMenu(parent)
    , m_removeAction(nullptr)
    , m_fileItemActions(fileItemActions)
{
    QApplication::instance()->installEventFilter(this);

    addAllActions();
}

DolphinContextMenu::~DolphinContextMenu()
{
    delete m_baseFileItem;
    m_baseFileItem = nullptr;
    delete m_selectedItemsProperties;
    m_selectedItemsProperties = nullptr;
}

void DolphinContextMenu::addAllActions()
{
    // OneCommander's menu has no "Menu" entry on top: the pane's menu button has the menus.

    // get the context information
    const auto scheme = m_baseUrl.scheme();
    if (scheme == QLatin1String("trash")) {
        m_context |= TrashContext;
    } else if (scheme.contains(QLatin1String("search"))) {
        const auto query = Search::DolphinQuery(m_baseUrl, QUrl());
        const bool allItemsInTrash = std::all_of(m_selectedItems.cbegin(), m_selectedItems.cend(), [](const KFileItem &item) {
            return item.url().scheme() == QLatin1String("trash");
        });
        if (query.searchPath().scheme() == QLatin1String("trash") || allItemsInTrash) {
            m_context |= TrashContext;
        } else {
            m_context |= SearchContext;
        }
    } else if (scheme.contains(QLatin1String("timeline"))) {
        m_context |= TimelineContext;
    } else if (scheme == QStringLiteral("recentlyused")) {
        m_context |= RecentlyUsedContext;
    } else if (scheme == QStringLiteral("snapshot")) {
        const auto snapshotMode = m_baseUrl.path().section(QChar('/'), 0, 0, QString::SectionSkipEmpty);
        if (snapshotMode == QLatin1String("file")) {
            m_context = FileSnapshotsContext;
        }
    }

    if (!m_fileInfo.isNull() && !m_selectedItems.isEmpty()) {
        m_context |= ItemContext;
        // TODO: handle other use cases like devices + desktop files
    }

    // open the corresponding popup for the context
    if (m_context & TrashContext) {
        if (m_context & ItemContext) {
            addTrashItemContextMenu();
        } else {
            addTrashContextMenu();
        }
    } else if (m_context & ItemContext) {
        addItemContextMenu();
    } else {
        addViewportContextMenu();
    }
}

bool DolphinContextMenu::eventFilter(QObject *object, QEvent *event)
{
    Q_UNUSED(object)

    if (event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease) {
        QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);

        if (m_removeAction && keyEvent->key() == Qt::Key_Shift) {
            if (event->type() == QEvent::KeyPress) {
                m_removeAction->update(DolphinRemoveAction::ShiftState::Pressed);
            } else {
                m_removeAction->update(DolphinRemoveAction::ShiftState::Released);
            }
        }
    }

    return false;
}

void DolphinContextMenu::addTrashContextMenu()
{
    // Insert 'Sort By' and 'View Mode'
    if (ContextMenuSettings::showSortBy()) {
        addAction(m_mainWindow->actionCollection()->action(QStringLiteral("sort")));
    }
    if (ContextMenuSettings::showViewMode()) {
        addAction(m_mainWindow->actionCollection()->action(QStringLiteral("view_mode")));
    }

    if (ContextMenuSettings::showSortBy() || ContextMenuSettings::showViewMode()) {
        addSeparator();
    }

    Q_ASSERT(m_context & TrashContext);

    QAction *emptyTrashAction = addAction(QIcon::fromTheme(QStringLiteral("edit-delete")), i18nc("@action:inmenu", "Empty Trash"), this, [this]() {
        Trash::empty(m_mainWindow);
    });
    emptyTrashAction->setEnabled(!Trash::isEmpty());

    connect(&Trash::instance(), &Trash::emptinessChanged, this, [emptyTrashAction](bool isEmpty) {
        emptyTrashAction->setEnabled(!isEmpty);
    });

    addSeparator();

    auto *configureTrashAction = new QAction(QIcon::fromTheme(QStringLiteral("configure")), i18nc("@action:inmenu", "Configure Trash…"), this);
    connect(configureTrashAction, &QAction::triggered, this, &DolphinContextMenu::configureTrash);
    addAction(configureTrashAction);
}

void DolphinContextMenu::configureTrash()
{
    DolphinSettingsDialog *settingsDialog = new DolphinSettingsDialog(m_baseUrl, m_mainWindow);
    settingsDialog->setCurrentPage(settingsDialog->trashSettings);
    settingsDialog->setAttribute(Qt::WA_DeleteOnClose);
    settingsDialog->show();
}

void DolphinContextMenu::addTrashItemContextMenu()
{
    Q_ASSERT(m_context & TrashContext);
    Q_ASSERT(m_context & ItemContext);

    addAction(QIcon::fromTheme(QStringLiteral("edit-reset")),
              i18ncp("@action:inmenu Restore the selected files that are in the trash to the place they lived at the moment they were trashed. Minimize the "
                     "length of this string if possible.",
                     "Restore to Former Location",
                     "Restore to Former Locations",
                     m_selectedItems.count()),
              this,
              [this]() {
                  QList<QUrl> selectedUrls;
                  selectedUrls.reserve(m_selectedItems.count());
                  for (const KFileItem &item : std::as_const(m_selectedItems)) {
                      selectedUrls.append(item.url());
                  }

                  KIO::RestoreJob *job = KIO::restoreFromTrash(selectedUrls);
                  KJobWidgets::setWindow(job, m_mainWindow);
                  job->uiDelegate()->setAutoErrorHandlingEnabled(true);
              });

    addSeparator();

    addAction(m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Cut)));
    addAction(m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Copy)));

    addSeparator();

    QAction *deleteAction = m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::DeleteFile));
    addAction(deleteAction);

    addSeparator();

    addAction(m_mainWindow->actionCollection()->action(QStringLiteral("properties")));
}

void DolphinContextMenu::addDirectoryItemContextMenu()
{
    // insert 'Open in new window' and 'Open in new tab' entries
    const KFileItemListProperties &selectedItemsProps = selectedItemsProperties();
    if (ContextMenuSettings::showOpenInNewTab()) {
        addAction(m_mainWindow->actionCollection()->action(QStringLiteral("open_in_new_tab")));
    }
    if (ContextMenuSettings::showOpenInNewWindow()) {
        addAction(m_mainWindow->actionCollection()->action(QStringLiteral("open_in_new_window")));
    }

    if (ContextMenuSettings::showOpenInSplitView()) {
        addAction(m_mainWindow->actionCollection()->action(QStringLiteral("open_in_split_view")));
    }

    // Insert 'Open With' entries
    addOpenWithActions();

    // set up 'Create New' menu
    QAction *newDirAction = m_mainWindow->actionCollection()->action(QStringLiteral("create_subdir"));
    QAction *newFileAction = m_mainWindow->actionCollection()->action(QStringLiteral("create_file"));
    // Do not parent this to the menu, it has to outlive it. It is deleted manually below once a file has been created.
    DolphinNewFileMenu *newFileMenu = new DolphinNewFileMenu(newDirAction, newFileAction, m_mainWindow);
    newFileMenu->checkUpToDate();
    newFileMenu->setWorkingDirectory(m_fileInfo.url());
    newFileMenu->setEnabled(selectedItemsProps.supportsWriting());
    connect(newFileMenu, &DolphinNewFileMenu::fileCreated, newFileMenu, &DolphinNewFileMenu::deleteLater);
    connect(newFileMenu, &DolphinNewFileMenu::fileCreationRejected, newFileMenu, &DolphinNewFileMenu::deleteLater);
    connect(newFileMenu, &DolphinNewFileMenu::directoryCreated, newFileMenu, [newFileMenu, mainWindow = m_mainWindow](const QUrl &newDirectory) {
        mainWindow->activeViewContainer()->view()->expandToUrl(newDirectory);
        newFileMenu->deleteLater();
    });
    connect(newFileMenu, &DolphinNewFileMenu::directoryCreationRejected, newFileMenu, &DolphinNewFileMenu::deleteLater);

    QMenu *menu = newFileMenu->menu();
    menu->setTitle(i18nc("@title:menu Create new folder, file, link, etc.", "Create New"));
    menu->setIcon(QIcon::fromTheme(QStringLiteral("list-add")));
    addMenu(menu);

    addSeparator();
}

void DolphinContextMenu::addOpenParentFolderActions()
{
    addAction(QIcon::fromTheme(QStringLiteral("document-open-folder")), i18nc("@action:inmenu", "Open Path"), this, [this]() {
        const QUrl url = m_fileInfo.targetUrl();
        const QUrl parentUrl = KIO::upUrl(url);
        m_mainWindow->changeUrl(parentUrl);
        m_mainWindow->activeViewContainer()->view()->markUrlsAsSelected({url});
        m_mainWindow->activeViewContainer()->view()->markUrlAsCurrent(url);
    });

    addAction(QIcon::fromTheme(QStringLiteral("tab-new")), i18nc("@action:inmenu", "Open Path in New Tab"), this, [this]() {
        const QUrl url = m_fileInfo.targetUrl();
        const QUrl parentUrl = KIO::upUrl(url);
        DolphinTabPage *tabPage = m_mainWindow->openNewTab(parentUrl);
        tabPage->activeViewContainer()->view()->markUrlsAsSelected({url});
        tabPage->activeViewContainer()->view()->markUrlAsCurrent(url);
    });

    addAction(QIcon::fromTheme(QStringLiteral("window-new")), i18nc("@action:inmenu", "Open Path in New Window"), this, [this]() {
        Dolphin::openNewWindow({m_fileInfo.targetUrl()}, m_mainWindow, Dolphin::OpenNewWindowFlag::Select);
    });
}

void DolphinContextMenu::addItemContextMenu()
{
    Q_ASSERT(!m_fileInfo.isNull());

    const KFileItemListProperties &selectedItemsProps = selectedItemsProperties();
    // This is updated live in DolphinMainWindow::slotSelectionChanged but there can
    // be situations where there are no selected items.
    m_fileItemActions->setItemListProperties(selectedItemsProps);

    const KActionCollection *collection = m_mainWindow->actionCollection();
    const bool single = m_selectedItems.count() == 1;
    const bool onlyFolders = std::all_of(m_selectedItems.cbegin(), m_selectedItems.cend(), [](const KFileItem &item) {
        return !DolphinView::openItemAsFolderUrl(item).isEmpty();
    });

    // The entries and their order are OneCommander's: the tag colors, then what is special to it.
    addColorSwatches();
    if (single) {
        // OneCommander has Rename at the top and again at the bottom; a menu holds an action only once.
        QAction *rename = collection->action(KStandardAction::name(KStandardAction::RenameFile));
        QAction *topRename = addAction(rename->icon(), rename->text() + QLatin1Char('\t') + rename->shortcut().toString(QKeySequence::NativeText));
        topRename->setObjectName(QStringLiteral("rename_top"));
        topRename->setEnabled(rename->isEnabled());
        connect(topRename, &QAction::triggered, rename, &QAction::trigger);
    } else {
        addNamedAction(QStringLiteral("batch_rename"));
    }
    if (selectedItemsProps.supportsMoving()) {
        addNamedAction(QStringLiteral("new_folder_from_selection"));
    }
    if (single && !m_fileInfo.isDir()) {
        addNamedAction(QStringLiteral("save_as_template"));
    }
    if (onlyFolders) {
        addOpenInMenu();
    }
    addNamedAction(QStringLiteral("compress_zip"));
    if (selectedItemsProps.isLocal()) {
        addNamedAction(QStringLiteral("regenerate_thumbnails"));
    }
    // Where OneCommander mounts the folder as a drive letter, it goes to the places.
    if (single && m_fileInfo.isDir() && ContextMenuSettings::showAddToPlaces() && !placeExists(m_fileInfo.url())) {
        addNamedAction(QStringLiteral("add_to_places"));
    }
    addSeparator();

    if (single) {
        addOpenAction();
        if (m_context & TimelineContext || m_context & SearchContext || m_context & RecentlyUsedContext || m_context & FileSnapshotsContext) {
            addOpenParentFolderActions();
        }
    }
    addOpenWithActions();
    if (single && m_fileInfo.isLink()) {
        addNamedAction(QStringLiteral("show_target"));
    }
    addSeparator();

    addAction(collection->action(KStandardAction::name(KStandardAction::Cut)));
    addAction(collection->action(KStandardAction::name(KStandardAction::Copy)));
    // OneCommander always has the opposite pane, so its copy and move entries are always there.
    addNamedAction(QStringLiteral("copy_to_inactive_split_view"));
    addNamedAction(QStringLiteral("move_to_inactive_split_view"));
    addNamedAction(QStringLiteral("copy_selected_path"));
    if (QAction *pasteAction = createPasteAction()) {
        addAction(pasteAction);
    }
    if (ContextMenuSettings::showDuplicateHere()) {
        addNamedAction(QStringLiteral("duplicate"));
    }
    addNamedAction(QStringLiteral("copy_to_recent"));
    addNamedAction(QStringLiteral("move_to_recent"));
    if (ContextMenuSettings::showCopyMoveMenu()) {
        m_copyToMenu.setUrls(m_selectedItems.urlList());
        m_copyToMenu.setReadOnly(!selectedItemsProps.supportsWriting());
        m_copyToMenu.setAutoErrorHandlingEnabled(true);
        m_copyToMenu.addActionsTo(this);
    }
    addSeparator();

    addNamedAction(QStringLiteral("create_link"));
    addRemoveAction(selectedItemsProps);
    addAction(collection->action(KStandardAction::name(KStandardAction::RenameFile)));
    if (single && m_fileInfo.isLink()) {
        addNamedAction(QStringLiteral("open_link_target"));
    }

    // The service menus of KDE take the place of the Explorer entries of Windows.
    addAdditionalActions(selectedItemsProps);

    addSeparator();
    addAction(collection->action(QStringLiteral("properties")));
}

QAction *DolphinContextMenu::addNamedAction(const QString &name)
{
    QAction *action = m_mainWindow->actionCollection()->action(name);
    if (action) {
        addAction(action);
    }
    return action;
}

namespace
{
/** One circle of the color tag row; the dotted one takes the tag away. */
class SwatchButton : public QAbstractButton
{
public:
    SwatchButton(const QColor &color, const QString &toolTip, QWidget *parent)
        : QAbstractButton(parent)
        , m_color(color)
    {
        setToolTip(toolTip);
        setAccessibleName(toolTip);
        setFixedSize(26, 24);
        setCursor(Qt::PointingHandCursor);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const QRectF circle = QRectF(rect()).adjusted(3.5, 2.5, -3.5, -2.5);
        QPen pen(palette().color(QPalette::Text));
        if (m_color.isValid()) {
            pen.setWidthF(1.5);
            painter.setPen(underMouse() ? pen : QPen(Qt::NoPen));
            painter.setBrush(m_color);
        } else {
            pen.setStyle(Qt::DotLine);
            pen.setWidthF(underMouse() ? 1.5 : 1.0);
            painter.setPen(pen);
            painter.setBrush(Qt::NoBrush);
        }
        painter.drawEllipse(circle);
    }
    void enterEvent(QEnterEvent *event) override
    {
        QAbstractButton::enterEvent(event);
        update();
    }
    void leaveEvent(QEvent *event) override
    {
        QAbstractButton::leaveEvent(event);
        update();
    }

private:
    QColor m_color;
};
}

void DolphinContextMenu::addColorSwatches()
{
    auto *labelMenu = qobject_cast<KActionMenu *>(m_mainWindow->actionCollection()->action(QStringLiteral("color_label")));
    if (!labelMenu) {
        return;
    }
    // OneCommander's softer tag colors; the rows are tinted with the plain ones.
    static const QHash<QString, QColor> swatchColors = {{QStringLiteral("red"), QColor(239, 112, 99)},
                                                        {QStringLiteral("orange"), QColor(237, 169, 93)},
                                                        {QStringLiteral("yellow"), QColor(239, 207, 104)},
                                                        {QStringLiteral("green"), QColor(136, 200, 102)},
                                                        {QStringLiteral("blue"), QColor(111, 184, 239)},
                                                        {QStringLiteral("purple"), QColor(199, 142, 221)},
                                                        {QStringLiteral("gray"), QColor(124, 124, 127)}};
    auto *row = new QWidget(this);
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(style()->pixelMetric(QStyle::PM_SmallIconSize) + 12, 4, 8, 2);
    layout->setSpacing(0);
    QList<QAction *> actions = labelMenu->menu()->actions();
    // The circle without a color comes first, as in OneCommander.
    std::stable_partition(actions.begin(), actions.end(), [](QAction *action) {
        return action->data().toString() == QLatin1String("none");
    });
    for (QAction *action : std::as_const(actions)) {
        const QString name = action->data().toString();
        if (name.isEmpty()) {
            continue;
        }
        QString text = action->text();
        if (text.startsWith(QLatin1Char('&'))) {
            text = text.section(QLatin1Char(' '), 1); // Without the "&1 " accelerator.
        }
        auto *button = new SwatchButton(name == QLatin1String("none") ? QColor() : swatchColors.value(name, QColor(name)), text, row);
        button->setObjectName(name);
        connect(button, &QAbstractButton::clicked, this, [this, action]() {
            close();
            action->trigger();
        });
        layout->addWidget(button);
    }
    layout->addStretch();
    auto *swatches = new QWidgetAction(this);
    swatches->setObjectName(QStringLiteral("color_swatches"));
    swatches->setDefaultWidget(row);
    addAction(swatches);
}

void DolphinContextMenu::addOpenInMenu()
{
    const KActionCollection *collection = m_mainWindow->actionCollection();
    QMenu *menu = addMenu(QIcon::fromTheme(QStringLiteral("folder-open")), i18nc("@title:menu", "Open in…"));
    menu->setObjectName(QStringLiteral("open_in_menu"));
    const QString newTab = m_selectedItems.count() > 1 ? QStringLiteral("open_in_new_tabs") : QStringLiteral("open_in_new_tab");
    const std::pair<QString, QString> entries[] = {
        {newTab,
         i18nc("@action:inmenu", "New Tab") + QLatin1Char('\t')
             + i18nc("@action:inmenu Shortcut, middle click to trigger menu item, keep short", "Middle Click")},
        {QStringLiteral("open_in_other_pane_tab"), i18nc("@action:inmenu", "New Tab on the Other Side")},
        {QStringLiteral("open_in_new_window"), i18nc("@action:inmenu", "New Window")},
    };
    for (const auto &[name, text] : entries) {
        if (QAction *target = collection->action(name)) {
            QAction *entry = menu->addAction(target->icon(), text);
            connect(entry, &QAction::triggered, target, &QAction::trigger);
        }
    }
}

void DolphinContextMenu::addOpenAction()
{
    QAction *open = addAction(QIcon::fromTheme(QStringLiteral("document-open")), i18nc("@action:inmenu", "Open"));
    open->setObjectName(QStringLiteral("open_item"));
    connect(open, &QAction::triggered, m_mainWindow, [mainWindow = m_mainWindow, item = m_fileInfo]() {
        const QUrl folder = DolphinView::openItemAsFolderUrl(item, GeneralSettings::browseThroughArchives());
        if (!folder.isEmpty()) {
            mainWindow->changeUrl(folder);
            return;
        }
        auto *job = new KIO::OpenUrlJob(item.targetUrl(), item.mimetype());
        job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, mainWindow));
        job->setShowOpenOrExecuteDialog(true);
        job->start();
    });
}

void DolphinContextMenu::addCommandShellMenu()
{
    const KActionCollection *collection = m_mainWindow->actionCollection();
    QMenu *menu = addMenu(QIcon::fromTheme(QStringLiteral("utilities-terminal")), i18nc("@title:menu", "Open in Command Shell"));
    menu->setObjectName(QStringLiteral("command_shell_menu"));
    for (const char *name : {"open_terminal_here", "show_terminal_panel", "open_terminal_as_administrator"}) {
        if (QAction *action = collection->action(QString::fromLatin1(name))) {
            menu->addAction(action);
        }
    }
}

void DolphinContextMenu::addViewportContextMenu()
{
    const KFileItemListProperties baseUrlProperties(KFileItemList() << baseFileItem());
    m_fileItemActions->setItemListProperties(baseUrlProperties);
    const KActionCollection *collection = m_mainWindow->actionCollection();

    // OneCommander's "New…": a folder, a file, a note, and then the templates of KDE.
    QMenu *newMenu = addMenu(QIcon::fromTheme(QStringLiteral("list-add")), i18nc("@title:menu Create a new folder, file or note", "New…"));
    newMenu->setObjectName(QStringLiteral("new_menu"));
    for (const char *name : {"new_folder_dialog", "new_file_from_template", "new_note"}) {
        if (QAction *action = collection->action(QString::fromLatin1(name))) {
            newMenu->addAction(action);
        }
    }
    KNewFileMenu *newFileMenu = m_mainWindow->newFileMenu();
    newFileMenu->checkUpToDate();
    newFileMenu->setWorkingDirectory(m_baseUrl);
    newMenu->addSeparator();
    newMenu->addMenu(newFileMenu->menu());

    // Where OneCommander mounts the folder as a drive letter, it goes to the places.
    if (ContextMenuSettings::showAddToPlaces() && !placeExists(m_mainWindow->activeViewContainer()->url())) {
        addNamedAction(QStringLiteral("add_to_places"));
    }
    addSeparator();

    // Show "open with" menu items even if the dir is empty, because there are legitimate
    // use cases for this, such as opening an empty dir in Kate or VSCode or something
    addOpenWithActions();
    if (m_baseUrl.isLocalFile()) {
        addCommandShellMenu();
    }
    addSeparator();

    addNamedAction(QStringLiteral("copy_selected_path"));
    if (QAction *pasteAction = createPasteAction()) {
        addAction(pasteAction);
    }
    addSeparator();

    // Insert 'Sort By' and 'View Mode'
    if (ContextMenuSettings::showSortBy()) {
        addNamedAction(QStringLiteral("sort"));
    }
    if (ContextMenuSettings::showViewMode()) {
        addNamedAction(QStringLiteral("view_mode"));
    }

    addAdditionalActions(baseUrlProperties);

    addSeparator();
    addNamedAction(QStringLiteral("properties"));
}

void DolphinContextMenu::insertDefaultItemActions(const KFileItemListProperties &properties)
{
    const KActionCollection *collection = m_mainWindow->actionCollection();

    // Insert 'Cut', 'Copy', 'Copy Location' and 'Paste'
    addAction(collection->action(KStandardAction::name(KStandardAction::Cut)));
    addAction(collection->action(KStandardAction::name(KStandardAction::Copy)));
    if (ContextMenuSettings::showCopyLocation()) {
        QAction *copyPathAction = collection->action(QStringLiteral("copy_location"));
        copyPathAction->setEnabled(m_selectedItems.size() == 1);
        addAction(copyPathAction);
    }
    QAction *pasteAction = createPasteAction();
    if (pasteAction) {
        addAction(pasteAction);
    }

    // Insert 'Duplicate Here'
    if (ContextMenuSettings::showDuplicateHere()) {
        addAction(m_mainWindow->actionCollection()->action(QStringLiteral("duplicate")));
    }

    // Insert 'Rename'
    addAction(collection->action(KStandardAction::name(KStandardAction::RenameFile)));

    // Insert 'Add to Places' entry if appropriate
    if (ContextMenuSettings::showAddToPlaces() && m_selectedItems.count() == 1 && m_fileInfo.isDir() && !placeExists(m_fileInfo.url())) {
        addAction(m_mainWindow->actionCollection()->action(QStringLiteral("add_to_places")));
    }

    addSeparator();

    addRemoveAction(properties);
}

void DolphinContextMenu::addRemoveAction(const KFileItemListProperties &properties)
{
    // Insert 'Move to Trash' and/or 'Delete'
    const bool showDeleteAction = (KSharedConfig::openConfig()->group(QStringLiteral("KDE")).readEntry("ShowDeleteCommand", false) || !properties.isLocal());
    const bool showMoveToTrashAction = (properties.isLocal() && properties.supportsMoving());

    if (showDeleteAction && showMoveToTrashAction) {
        delete m_removeAction;
        m_removeAction = nullptr;
        addAction(m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::MoveToTrash)));
        addAction(m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::DeleteFile)));
    } else if (showDeleteAction && !showMoveToTrashAction) {
        addAction(m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::DeleteFile)));
    } else {
        if (!m_removeAction) {
            m_removeAction = new DolphinRemoveAction(this, m_mainWindow->actionCollection());
        }
        addAction(m_removeAction);
        m_removeAction->update();
    }
}

bool DolphinContextMenu::placeExists(const QUrl &url) const
{
    const KFilePlacesModel *placesModel = DolphinPlacesModelSingleton::instance().placesModel();

    QModelIndex url_index = placesModel->closestItem(url);
    return url_index.isValid() && placesModel->url(url_index).matches(url, QUrl::StripTrailingSlash);
}

QAction *DolphinContextMenu::createPasteAction()
{
    QAction *action = nullptr;
    KFileItem destItem;
    if (!m_fileInfo.isNull() && m_selectedItems.count() <= 1) {
        destItem = m_fileInfo;
    } else {
        destItem = baseFileItem();
    }

    if (!destItem.isNull() && destItem.isDir()) {
        const QMimeData *mimeData = QApplication::clipboard()->mimeData();
        bool canPaste;
        const QString text = KIO::pasteActionText(mimeData, &canPaste, destItem);
        if (canPaste) {
            if (destItem == m_fileInfo) {
                // if paste destination is a selected folder
                action = new QAction(QIcon::fromTheme(QStringLiteral("edit-paste")), text, this);
                connect(action, &QAction::triggered, m_mainWindow, &DolphinMainWindow::pasteIntoFolder);
            } else {
                action = m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Paste));
            }
        }
    }

    return action;
}

KFileItemListProperties &DolphinContextMenu::selectedItemsProperties() const
{
    if (!m_selectedItemsProperties) {
        m_selectedItemsProperties = new KFileItemListProperties(m_selectedItems);
    }
    return *m_selectedItemsProperties;
}

KFileItem DolphinContextMenu::baseFileItem()
{
    if (!m_baseFileItem) {
        const DolphinView *view = m_mainWindow->activeViewContainer()->view();
        KFileItem baseItem = view->rootItem();
        if (baseItem.isNull() || baseItem.url() != m_baseUrl) {
            m_baseFileItem = new KFileItem(m_baseUrl);
        } else {
            m_baseFileItem = new KFileItem(baseItem);
        }
    }
    return *m_baseFileItem;
}

void DolphinContextMenu::addOpenWithActions()
{
    // insert 'Open With...' action or sub menu
    m_fileItemActions->insertOpenWithActionsTo(nullptr, this, QStringList{qApp->desktopFileName()});

    // For a single file, hint in "Open with" menu that middle-clicking would open it in the secondary app,
    // and shift + middle-clicking would open it in the third associated app.
    // (Unless those actions would open it as a folder in a new tab (e.g. archives).)
    const QUrl &url = DolphinView::openItemAsFolderUrl(m_fileInfo, GeneralSettings::browseThroughArchives());
    if (m_selectedItems.count() == 1 && url.isEmpty()) {
        if (QAction *openWithSubMenu = findChild<QAction *>(QStringLiteral("openWith_submenu"))) {
            Q_ASSERT(openWithSubMenu->menu());
            Q_ASSERT(!openWithSubMenu->menu()->isEmpty());

            auto *secondaryApp = openWithSubMenu->menu()->actions().constFirst();
            // Add it like a keyboard shortcut, Qt uses \t as a separator.
            if (!secondaryApp->text().contains(QLatin1Char('\t'))) {
                secondaryApp->setText(secondaryApp->text() + QLatin1Char('\t')
                                      + i18nc("@action:inmenu Shortcut, middle click to trigger menu item, keep short", "Middle Click"));
            }

            // To add a hint for the third app, check if it is defined.
            // Note: Apart from apps, the submenu contains an empty action (separator) and "Other application" action (in this order).
            // Thus, add the hint only when there are four actions - two apps + two of the above.
            if (openWithSubMenu->menu()->actions().size() >= 4) {
                auto *thirdApp = openWithSubMenu->menu()->actions().at(1);
                Q_ASSERT(!thirdApp->isSeparator());
                if (!thirdApp->text().contains(QLatin1Char('\t'))) {
                    thirdApp->setText(thirdApp->text() + QLatin1Char('\t')
                                      + i18nc("@action:inmenu Shortcut, shift + middle click to trigger menu item, keep short", "Shift+Middle Click"));
                }
            }
        }
    }
}

void DolphinContextMenu::addAdditionalActions(const KFileItemListProperties &props)
{
    addSeparator();

    QList<QAction *> additionalActions;
    if (props.isLocal() && props.isDirectory() && ContextMenuSettings::showOpenTerminal()) {
        additionalActions << m_mainWindow->actionCollection()->action(QStringLiteral("open_terminal_here"));
    }
    // OneCommander's menus are short: what KDE's service menus add goes into one submenu, as the
    // entries of Windows' own menu go under "Show more options".
    auto *more = new QMenu(i18nc("@title:menu entries that services and plugins add", "More Options"), this);
    more->setObjectName(QStringLiteral("more_options_menu"));
    more->setIcon(QIcon::fromTheme(QStringLiteral("view-more-symbolic"), QIcon::fromTheme(QStringLiteral("overflow-menu"))));
    m_fileItemActions->addActionsTo(more, KFileItemActions::MenuActionSource::All, additionalActions);
    if (more->isEmpty()) {
        delete more;
    } else {
        addMenu(more);
    }

    const DolphinView *view = m_mainWindow->activeViewContainer()->view();
    const QList<QAction *> versionControlActions = view->versionControlActions(m_selectedItems);
    if (!versionControlActions.isEmpty()) {
        addSeparator();
        addActions(versionControlActions);
        addSeparator();
    }
}

#include "moc_dolphincontextmenu.cpp"
