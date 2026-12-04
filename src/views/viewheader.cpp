/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "viewheader.h"

#include "commandersettings.h"

#include "dolphinurlnavigator.h"
#include "views/dolphinview.h"
#include "views/zoomlevelinfo.h"

#include <KActionMenu>
#include <KFileItem>
#include <KIO/Global>
#include <KLocalizedString>
#include <KStandardAction>

#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolButton>
#include <QVBoxLayout>

namespace
{
std::function<void(QWidget *)> s_menuHandler;
std::function<QAction *(QWidget *, const QString &)> s_actionProvider;

/** OneCommander's lightning bolt of its Scripts button (the icon themes have none), in @p color. */
QIcon boltIcon(const QColor &color)
{
    QIcon icon;
    for (int size : {16, 22, 32, 48}) {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.scale(size / 16.0, size / 16.0);
        QPainterPath bolt;
        bolt.moveTo(10, 1);
        bolt.lineTo(3.5, 9);
        bolt.lineTo(7.5, 9);
        bolt.lineTo(6, 15);
        bolt.lineTo(12.5, 7);
        bolt.lineTo(8.5, 7);
        bolt.closeSubpath();
        painter.setPen(QPen(color, 1.1, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(bolt);
        painter.end();
        icon.addPixmap(pixmap);
    }
    return icon;
}

/** OneCommander's way of showing a toggle: its icon bright when on, dim when off. */
void showOnOrOff(QToolButton *button, bool on)
{
    const QIcon icon = QIcon::fromTheme(button->property("iconName").toString());
    if (on) {
        button->setIcon(icon);
    } else {
        QIcon dim;
        for (int size : {16, 22, 32}) {
            dim.addPixmap(icon.pixmap(QSize(size, size), QIcon::Disabled));
        }
        button->setIcon(dim);
    }
}

/** The sorting named as OneCommander's A-Z and Z-A buttons say it ("name", "date", …). */
QString sortRoleName(const QByteArray &role)
{
    if (role == "text") {
        return i18nc("@info sort role", "name");
    } else if (role == "modificationtime") {
        return i18nc("@info sort role", "date");
    } else if (role == "size") {
        return i18nc("@info sort role", "size");
    } else if (role == "type") {
        return i18nc("@info sort role", "type");
    }
    return QString::fromLatin1(role);
}

QToolButton *createButton(QWidget *parent, const QString &iconName, const QString &toolTip)
{
    auto *button = new QToolButton(parent);
    button->setAutoRaise(true);
    button->setFocusPolicy(Qt::NoFocus);
    button->setIcon(QIcon::fromTheme(iconName));
    button->setProperty("iconName", iconName);
    button->setToolTip(toolTip);
    return button;
}
}

ViewHeader::ViewHeader(DolphinView *view, DolphinUrlNavigator *navigator, QWidget *parent)
    : QWidget(parent)
    , m_view(view)
    , m_navigator(navigator)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 2, 4, 2);
    layout->setSpacing(0);

    auto *titleRow = new QHBoxLayout;
    titleRow->setSpacing(0);
    layout->addLayout(titleRow);
    m_title = new QLabel(this);
    m_title->setObjectName(QStringLiteral("headerFolderName"));
    QFont titleFont = m_title->font();
    titleFont.setPointSizeF(titleFont.pointSizeF() * 1.6);
    m_title->setFont(titleFont);
    m_title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    titleRow->addWidget(m_title, 1);
    addTitleButtons(titleRow);
    // OneCommander's column toggle at the end of the row: while the Miller columns are hidden, the way to show them
    // again (the container hides it while they show and has a toggle on their row then).
    m_millerColumnsButton = createButton(this, QStringLiteral("view-split-left-right"), i18nc("@info:tooltip", "Show the parent folders as columns"));
    m_millerColumnsButton->setObjectName(QStringLiteral("headerMillerColumns"));
    connect(m_millerColumnsButton, &QToolButton::clicked, this, &ViewHeader::millerColumnsRequested);
    titleRow->addWidget(m_millerColumnsButton);

    auto *countsRow = new QHBoxLayout;
    countsRow->setSpacing(0);
    layout->addLayout(countsRow);
    m_counts = new QLabel(this);
    m_counts->setEnabled(false);
    QFont countsFont = m_counts->font();
    countsFont.setPointSizeF(countsFont.pointSizeF() * 0.9);
    m_counts->setFont(countsFont);
    countsRow->addWidget(m_counts, 1);
    m_sizes = new QLabel(this);
    m_sizes->setObjectName(QStringLiteral("selectionSize"));
    m_sizes->setEnabled(false);
    m_sizes->setFont(countsFont);
    countsRow->addWidget(m_sizes);

    auto *row = new QHBoxLayout;
    row->setSpacing(0);
    layout->addLayout(row);

    auto *menuButton = createButton(this, QStringLiteral("application-menu"), i18nc("@info:tooltip", "Menu"));
    row->addWidget(menuButton);
    row->addSpacing(4);
    connect(menuButton, &QToolButton::clicked, this, [menuButton]() {
        if (s_menuHandler) {
            s_menuHandler(menuButton);
        }
    });

    m_back = createButton(this, QStringLiteral("go-previous"), i18nc("@info:tooltip", "Back"));
    m_forward = createButton(this, QStringLiteral("go-next"), i18nc("@info:tooltip", "Forward"));
    m_up = createButton(this, QStringLiteral("go-up"), i18nc("@info:tooltip", "Up"));
    row->addWidget(m_back);
    row->addWidget(m_forward);
    row->addWidget(m_up);
    row->addSpacing(8);

    connect(m_back, &QToolButton::clicked, this, [this]() {
        m_navigator->goBack();
        if (m_navigator->locationState().isEmpty()) {
            // An empty location state indicates a redirection URL, which must be skipped too.
            m_navigator->goBack();
        }
    });
    connect(m_forward, &QToolButton::clicked, m_navigator, &KUrlNavigator::goForward);
    connect(m_up, &QToolButton::clicked, m_navigator, &KUrlNavigator::goUp);
    connect(m_navigator, &KUrlNavigator::historyChanged, this, &ViewHeader::updateNavigation);
    connect(CommanderSettings::notifier(), &CommanderSettings::Notifier::changed, this, [this](const QString &key) {
        if (key == QLatin1String("ShowFilesViewToolbar") || key == QLatin1String("ShowKeepFoldersOnTopToggle")) {
            updateModes();
        }
    });

    // OneCommander's row: back, forward, up, then folders above files, A-Z and Z-A, then the views.
    // They show their state as OneCommander does: bright when on, dim when off, without a frame.
    m_foldersFirst = createButton(this, QStringLiteral("folder"), i18nc("@info:tooltip", "Keep folders above files (On/Off)"));
    m_foldersFirst->setObjectName(QStringLiteral("headerFoldersFirst"));
    m_foldersFirst->setCheckable(true);
    connect(m_foldersFirst, &QToolButton::clicked, this, [this](bool on) {
        m_view->setSortFoldersFirst(on);
    });
    row->addWidget(m_foldersFirst);
    m_ascending = createButton(this, QStringLiteral("go-up"), QString());
    m_ascending->setObjectName(QStringLiteral("headerSortAscending"));
    m_ascending->setCheckable(true);
    connect(m_ascending, &QToolButton::clicked, this, [this]() {
        m_view->setSortOrder(Qt::AscendingOrder);
        updateSorting();
    });
    row->addWidget(m_ascending);
    m_descending = createButton(this, QStringLiteral("go-down"), QString());
    m_descending->setObjectName(QStringLiteral("headerSortDescending"));
    m_descending->setCheckable(true);
    for (QToolButton *button : {m_foldersFirst, m_ascending, m_descending}) {
        button->setStyleSheet(QStringLiteral("QToolButton:checked { background: transparent; border: none; }"));
        connect(button, &QToolButton::toggled, button, [button](bool on) {
            showOnOrOff(button, on);
        });
        showOnOrOff(button, false);
    }
    connect(m_descending, &QToolButton::clicked, this, [this]() {
        m_view->setSortOrder(Qt::DescendingOrder);
        updateSorting();
    });
    row->addWidget(m_descending);
    row->addSpacing(8);

    // OneCommander's four file views, with its names for them.
    const struct {
        const char *fileView;
        const char *icon;
        QString toolTip;
    } fileViews[] = {
        {"default", "view-list-details", i18nc("@info:tooltip a file view", "Default")},
        {"thumbs-details", "view-list-icons", i18nc("@info:tooltip a file view", "Thumbs+Details")},
        {"adaptive", "view-preview", i18nc("@info:tooltip a file view", "Adaptive")},
        {"thumbnail-grid", "view-grid", i18nc("@info:tooltip a file view", "ThumbnailGrid")},
    };
    for (const auto &f : fileViews) {
        QToolButton *button = createButton(this, QString::fromLatin1(f.icon), f.toolTip);
        button->setCheckable(true);
        const QString fileView = QString::fromLatin1(f.fileView);
        button->setObjectName(QStringLiteral("headerFileView-") + fileView);
        button->setProperty("fileView", fileView);
        button->setProperty("viewMode", int(fileViewMode(fileView)));
        connect(button, &QToolButton::clicked, this, [this, fileView]() {
            Q_EMIT viewModeRequested(fileViewMode(fileView));
            applyFileView(m_view, fileView);
            updateModes();
        });
        row->addWidget(button);
        m_modeButtons << button;
    }
    row->addSpacing(8);
    row->addStretch();

    // Every button sorts by one role. A second click on the button of the current role reverses the order.
    const struct {
        const char *role;
        QString label;
    } roles[] = {
        {"text", i18nc("@action:button sort by", "Name")},
        {"type", i18nc("@action:button sort by", "Type")},
        {"modificationtime", i18nc("@action:button sort by", "Date")},
        {"size", i18nc("@action:button sort by", "Size")},
    };
    for (const auto &r : roles) {
        auto *button = new QToolButton(this);
        button->setAutoRaise(true);
        button->setFocusPolicy(Qt::NoFocus);
        button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        button->setLayoutDirection(Qt::RightToLeft);
        button->setText(r.label);
        button->setCheckable(true);
        button->setToolTip(i18nc("@info:tooltip", "Sort by %1", r.label));
        connect(button, &QToolButton::clicked, this, [this, role = QByteArray(r.role)]() {
            sortBy(role);
        });
        row->addWidget(button);
        m_sortButtons.insert(r.role, button);
    }

    connectView();
}

void ViewHeader::setView(DolphinView *view)
{
    if (view == m_view) {
        return;
    }
    if (m_view) {
        disconnect(m_view, nullptr, this, nullptr);
    }
    m_view = view;
    connectView();
}

void ViewHeader::connectView()
{
    connect(m_view, &DolphinView::urlChanged, this, &ViewHeader::updateNavigation);
    connect(m_view, &DolphinView::urlChanged, this, &ViewHeader::updateTitle);
    connect(m_view, &DolphinView::itemCountChanged, this, &ViewHeader::updateCounts);
    connect(m_view, &DolphinView::selectionChanged, this, &ViewHeader::updateCounts);
    connect(m_view, &DolphinView::modeChanged, this, &ViewHeader::updateModes);
    connect(m_view, &DolphinView::sortRoleChanged, this, &ViewHeader::updateSorting);
    connect(m_view, &DolphinView::sortOrderChanged, this, &ViewHeader::updateSorting);
    connect(m_view, &DolphinView::sortFoldersFirstChanged, this, &ViewHeader::updateModes);
    connect(m_view, &DolphinView::previewsShownChanged, this, &ViewHeader::updateModes);
    connect(m_view, &DolphinView::zoomLevelChanged, this, &ViewHeader::updateModes);

    updateTitle();
    updateCounts();
    updateNavigation();
    updateModes();
    updateSorting();
}

void ViewHeader::updateTitle()
{
    const QUrl url = m_view->url();
    QString name = url.adjusted(QUrl::StripTrailingSlash).fileName();
    if (name.isEmpty()) {
        name = url.isLocalFile() ? i18nc("@title the root folder", "Root") : url.host();
    }
    m_title->setText(name);
}

void ViewHeader::updateCounts()
{
    const int selected = m_view->selectedItemsCount();
    QString text = i18ncp("@info", "%1 item", "%1 items", m_view->itemsCount());
    if (selected > 0) {
        text += i18nc("@info", "  ·  %1 selected", selected);
    }
    m_counts->setText(text);

    // OneCommander's size under the buttons: of the selection and of all files shown, or only of all.
    KIO::filesize_t total = 0;
    for (const KFileItem &item : m_view->items()) {
        if (!item.isDir()) {
            total += item.size();
        }
    }
    KIO::filesize_t selectedSize = 0;
    for (const KFileItem &item : m_view->selectedItems()) {
        if (!item.isDir()) {
            selectedSize += item.size();
        }
    }
    m_sizes->setText(selected > 0 ? QStringLiteral("%1 / %2").arg(KIO::convertSize(selectedSize), KIO::convertSize(total)) : KIO::convertSize(total));
}

void ViewHeader::setMillerColumnsButtonShown(bool shown)
{
    m_millerColumnsButton->setVisible(shown);
}

void ViewHeader::addTitleButtons(QBoxLayout *row)
{
    if (!s_actionProvider) {
        return;
    }
    const auto addMenuButton = [this, row](const QString &objectName, const QString &icon, const QString &toolTip, std::function<void(QMenu *)> fill) {
        auto *button = createButton(this, icon, toolTip);
        button->setObjectName(objectName);
        button->setPopupMode(QToolButton::InstantPopup);
        auto *menu = new QMenu(button);
        connect(menu, &QMenu::aboutToShow, menu, [menu, fill]() {
            menu->clear();
            fill(menu);
        });
        button->setMenu(menu);
        row->addWidget(button);
    };
    const auto addNamed = [this](QMenu *menu, const QString &name) {
        if (QAction *action = s_actionProvider(this, name)) {
            if (auto *actionMenu = qobject_cast<KActionMenu *>(action)) {
                menu->addMenu(actionMenu->menu());
            } else {
                menu->addAction(action);
            }
        }
    };
    const auto addMenuOf = [this](QMenu *menu, const QString &name) {
        if (auto *actionMenu = qobject_cast<KActionMenu *>(s_actionProvider(this, name))) {
            menu->addActions(actionMenu->menu()->actions());
        }
    };
    addMenuButton(QStringLiteral("headerSort"), QStringLiteral("view-sort"), i18nc("@info:tooltip", "Sort files"), [addMenuOf](QMenu *menu) {
        addMenuOf(menu, QStringLiteral("sort"));
    });
    addMenuButton(QStringLiteral("headerFileViews"), QStringLiteral("view-choose"), i18nc("@info:tooltip", "Change files view"), [addMenuOf](QMenu *menu) {
        addMenuOf(menu, QStringLiteral("file_views"));
    });
    // OneCommander's "+": a folder, a file, a note and a link, then the templates.
    addMenuButton(QStringLiteral("headerNew"), QStringLiteral("list-add"), i18nc("@info:tooltip", "New..."), [addNamed](QMenu *menu) {
        for (const char *name : {"new_folder_dialog", "new_file_from_template", "new_note", "create_link"}) {
            addNamed(menu, QString::fromLatin1(name));
        }
        menu->addSeparator();
        addNamed(menu, QStringLiteral("new_menu"));
    });
    // OneCommander's "Show a single New Item button instead of 3 buttons for New File/Folder/Note": off, the three.
    QList<QToolButton *> threeNew;
    const struct {
        const char *objectName;
        const char *icon;
        const char *tip;
        const char *action;
    } newButtons[] = {{"headerNewFile", "document-new", "New File", "new_file_from_template"},
                      {"headerNewFolder", "folder-new", "New Folder", "new_folder_dialog"},
                      {"headerNewNote", "note", "New Note", "new_note"}};
    for (const auto &entry : newButtons) {
        auto *button = createButton(this, QString::fromLatin1(entry.icon), i18nc("@info:tooltip", entry.tip));
        button->setObjectName(QString::fromLatin1(entry.objectName));
        const QString actionName = QString::fromLatin1(entry.action);
        connect(button, &QToolButton::clicked, this, [this, actionName]() {
            if (QAction *action = s_actionProvider(this, actionName)) {
                action->trigger();
            }
        });
        row->addWidget(button);
        threeNew << button;
    }
    auto *singleNew = findChild<QToolButton *>(QStringLiteral("headerNew"));
    const auto applyNewButtons = [singleNew, threeNew]() {
        const bool single = CommanderSettings::boolValue(QStringLiteral("UseSingleNewItemButton"), true);
        if (singleNew) {
            singleNew->setVisible(single);
        }
        for (QToolButton *button : threeNew) {
            button->setVisible(!single);
        }
    };
    applyNewButtons();
    connect(CommanderSettings::notifier(), &CommanderSettings::Notifier::changed, this, [applyNewButtons](const QString &key) {
        if (key == QLatin1String("UseSingleNewItemButton")) {
            applyNewButtons();
        }
    });
    addMenuButton(QStringLiteral("headerClipboard"), QStringLiteral("edit-paste"), i18nc("@info:tooltip", "Paste from Clipboard"), [addNamed](QMenu *menu) {
        addNamed(menu, KStandardAction::name(KStandardAction::Paste));
        for (const char *name : {"paste_as_links", "paste_as_hard_links", "paste_clipboard_as_file", "new_tab_from_clipboard"}) {
            addNamed(menu, QString::fromLatin1(name));
        }
    });
    addMenuButton(QStringLiteral("headerScripts"), QString(), i18nc("@info:tooltip", "Scripts"), [addMenuOf](QMenu *menu) {
        addMenuOf(menu, QStringLiteral("scripts_menu"));
    });
    // OneCommander's "Show Scripts button" is this one, at the end of the row (on in its own configuration).
    auto *scripts = findChild<QToolButton *>(QStringLiteral("headerScripts"));
    scripts->setIcon(boltIcon(scripts->palette().color(QPalette::ButtonText)));
    scripts->setVisible(CommanderSettings::boolValue(QStringLiteral("ShowScriptsButton"), true));
    connect(CommanderSettings::notifier(), &CommanderSettings::Notifier::changed, scripts, [scripts](const QString &key) {
        if (key == QLatin1String("ShowScriptsButton")) {
            scripts->setVisible(CommanderSettings::boolValue(key, true));
        }
    });
}

void ViewHeader::updateNavigation()
{
    m_back->setEnabled(m_navigator->historyIndex() < m_navigator->historySize() - 1);
    m_forward->setEnabled(m_navigator->historyIndex() > 0);
    const QUrl url = m_view->url().adjusted(QUrl::StripTrailingSlash);
    m_up->setEnabled(!url.path().isEmpty() && url.path() != QLatin1String("/"));
}

void ViewHeader::updateModes()
{
    // OneCommander's "Show Files View toolbar buttons".
    const bool buttonsShown = CommanderSettings::boolValue(QStringLiteral("ShowFilesViewToolbar"), true);
    for (QToolButton *button : std::as_const(m_modeButtons)) {
        button->setVisible(buttonsShown);
    }
    const QString fileView = fileViewOf(m_view);
    for (QToolButton *button : std::as_const(m_modeButtons)) {
        button->setChecked(button->property("fileView").toString() == fileView);
    }
    // OneCommander's "Show toggle for listing folders above files".
    const bool toggleShown = buttonsShown && CommanderSettings::boolValue(QStringLiteral("ShowKeepFoldersOnTopToggle"), true);
    m_foldersFirst->setVisible(toggleShown);
    m_foldersFirst->setChecked(m_view->sortFoldersFirst());
    m_ascending->setVisible(toggleShown);
    m_descending->setVisible(toggleShown);
    // The details view has a header of its own, with the sorting over each column.
    for (QToolButton *button : std::as_const(m_sortButtons)) {
        button->setVisible(buttonsShown && m_view->viewMode() != DolphinView::DetailsView);
    }
}

void ViewHeader::updateSorting()
{
    const bool ascending = m_view->sortOrder() == Qt::AscendingOrder;
    m_ascending->setChecked(ascending);
    m_descending->setChecked(!ascending);
    const QString role = sortRoleName(m_view->sortRole());
    m_ascending->setToolTip(i18nc("@info:tooltip %1 is a sort role such as name", "Sorts items by %1 (A-Z)", role));
    m_descending->setToolTip(i18nc("@info:tooltip %1 is a sort role such as name", "Sorts items by %1 (Z-A)", role));
    for (auto it = m_sortButtons.cbegin(); it != m_sortButtons.cend(); ++it) {
        const bool current = it.key() == m_view->sortRole();
        QToolButton *button = it.value();
        button->setChecked(current);
        const QString icon = m_view->sortOrder() == Qt::AscendingOrder ? QStringLiteral("arrow-up") : QStringLiteral("arrow-down");
        button->setIcon(current ? QIcon::fromTheme(icon) : QIcon());
    }
}

void ViewHeader::sortBy(const QByteArray &role)
{
    if (role == m_view->sortRole()) {
        m_view->setSortOrder(m_view->sortOrder() == Qt::AscendingOrder ? Qt::DescendingOrder : Qt::AscendingOrder);
    } else {
        m_view->setSortRole(role);
        m_view->setSortOrder(m_view->preferredSortOrder(role));
    }
}

DolphinView::Mode ViewHeader::fileViewMode(const QString &fileView)
{
    if (fileView == QLatin1String("thumbnail-grid")) {
        return DolphinView::IconsView;
    } else if (fileView == QLatin1String("name-only")) {
        return DolphinView::CompactView;
    }
    return DolphinView::DetailsView;
}

namespace
{
int zoomFor(int iconSize)
{
    return qBound(ZoomLevelInfo::minimumLevel(), ZoomLevelInfo::zoomLevelForIconSize(QSize(iconSize, iconSize)), ZoomLevelInfo::maximumLevel());
}
}

void ViewHeader::applyFileView(DolphinView *view, const QString &fileView)
{
    // As OneCommander's designs (its FileDesigns folder): rows of 16-pixel icons for Default and Detailed, 64-pixel
    // rows with thumbnails for Thumbs+Details, bigger ones with the age for Adaptive, and a grid of thumbnails.
    if (fileView == QLatin1String("name-only")) {
        view->setPreviewsShown(false);
    } else if (fileView == QLatin1String("thumbnail-grid")) {
        view->setPreviewsShown(true);
    } else if (fileView == QLatin1String("default") || fileView == QLatin1String("details")) {
        view->setPreviewsShown(false);
        view->setVisibleRoles({"text", "extension", "modificationtime", "size"});
        view->setZoomLevel(zoomFor(16));
    } else if (fileView == QLatin1String("detailed")) {
        view->setPreviewsShown(false);
        view->setVisibleRoles({"text", "extension", "creationtime", "modificationtime", "size", "permissions", "owner"});
        view->setZoomLevel(zoomFor(16));
    } else if (fileView == QLatin1String("thumbs-details")) {
        view->setPreviewsShown(true);
        view->setVisibleRoles({"text", "size", "extension", "modificationtime"});
        view->setZoomLevel(zoomFor(64));
    } else if (fileView == QLatin1String("adaptive") || fileView == QLatin1String("rich")) {
        view->setPreviewsShown(true);
        view->setVisibleRoles({"text", "size", "extension", "modificationtime"});
        view->setZoomLevel(qMin(ZoomLevelInfo::minimumLevel() + 6, ZoomLevelInfo::maximumLevel()));
    }
}

QString ViewHeader::fileViewOf(const DolphinView *view)
{
    switch (view->viewMode()) {
    case DolphinView::IconsView:
        return QStringLiteral("thumbnail-grid");
    case DolphinView::DetailsView:
        if (!view->previewsShown()) {
            return QStringLiteral("default");
        }
        return view->zoomLevel() >= qMin(ZoomLevelInfo::minimumLevel() + 6, ZoomLevelInfo::maximumLevel()) ? QStringLiteral("adaptive")
                                                                                                           : QStringLiteral("thumbs-details");
    default:
        return QString();
    }
}

void ViewHeader::setMenuHandler(std::function<void(QWidget *)> handler)
{
    s_menuHandler = std::move(handler);
}

void ViewHeader::setActionProvider(std::function<QAction *(QWidget *, const QString &)> provider)
{
    s_actionProvider = std::move(provider);
}
