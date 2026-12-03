/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "viewheader.h"

#include "commandersettings.h"

#include "dolphinurlnavigator.h"
#include "views/dolphinview.h"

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
#include <QToolButton>
#include <QVBoxLayout>

namespace
{
std::function<void(QWidget *)> s_menuHandler;
std::function<QAction *(QWidget *, const QString &)> s_actionProvider;

QToolButton *createButton(QWidget *parent, const QString &iconName, const QString &toolTip)
{
    auto *button = new QToolButton(parent);
    button->setAutoRaise(true);
    button->setFocusPolicy(Qt::NoFocus);
    button->setIcon(QIcon::fromTheme(iconName));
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
    m_title->setCursor(Qt::IBeamCursor);
    m_title->installEventFilter(this);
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

    const struct {
        DolphinView::Mode mode;
        const char *icon;
        QString toolTip;
    } modes[] = {
        {DolphinView::DetailsView, "view-list-details", i18nc("@info:tooltip", "Details")},
        {DolphinView::CompactView, "view-list-text", i18nc("@info:tooltip", "Compact")},
        {DolphinView::IconsView, "view-list-icons", i18nc("@info:tooltip", "Icons")},
        {DolphinView::ColumnsView, "view-file-columns", i18nc("@info:tooltip", "Columns")},
    };
    for (const auto &m : modes) {
        QToolButton *button = createButton(this, QString::fromLatin1(m.icon), m.toolTip);
        button->setCheckable(true);
        button->setProperty("viewMode", int(m.mode));
        connect(button, &QToolButton::clicked, this, [this, mode = m.mode]() {
            Q_EMIT viewModeRequested(mode);
            updateModes();
        });
        row->addWidget(button);
        m_modeButtons << button;
    }
    m_foldersFirst = createButton(this, QStringLiteral("folder"), i18nc("@info:tooltip", "List folders above files"));
    m_foldersFirst->setCheckable(true);
    connect(m_foldersFirst, &QToolButton::clicked, this, [this](bool on) {
        m_view->setSortFoldersFirst(on);
    });
    row->addWidget(m_foldersFirst);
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
    addMenuButton(QStringLiteral("headerSort"), QStringLiteral("view-sort"), i18nc("@info:tooltip", "Sort"), [addMenuOf](QMenu *menu) {
        addMenuOf(menu, QStringLiteral("sort"));
    });
    addMenuButton(QStringLiteral("headerFileViews"), QStringLiteral("view-choose"), i18nc("@info:tooltip", "File Views"), [addMenuOf](QMenu *menu) {
        addMenuOf(menu, QStringLiteral("file_views"));
    });
    // OneCommander's "+": a folder, a file, a note and a link, then the templates.
    addMenuButton(QStringLiteral("headerNew"), QStringLiteral("list-add"), i18nc("@info:tooltip", "New"), [addNamed](QMenu *menu) {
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
    addMenuButton(QStringLiteral("headerClipboard"), QStringLiteral("edit-paste"), i18nc("@info:tooltip", "Clipboard"), [addNamed](QMenu *menu) {
        addNamed(menu, KStandardAction::name(KStandardAction::Paste));
        for (const char *name : {"paste_as_links", "paste_as_hard_links", "paste_clipboard_as_file", "new_tab_from_clipboard"}) {
            addNamed(menu, QString::fromLatin1(name));
        }
    });
    addMenuButton(QStringLiteral("headerScripts"), QStringLiteral("system-run"), i18nc("@info:tooltip", "Scripts"), [addMenuOf](QMenu *menu) {
        addMenuOf(menu, QStringLiteral("scripts_menu"));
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
    for (QToolButton *button : std::as_const(m_sortButtons)) {
        button->setVisible(buttonsShown);
    }
    for (QToolButton *button : std::as_const(m_modeButtons)) {
        button->setChecked(button->property("viewMode").toInt() == int(m_view->viewMode()));
    }
    // OneCommander's "Show toggle for listing folders above files".
    m_foldersFirst->setVisible(buttonsShown && CommanderSettings::boolValue(QStringLiteral("ShowKeepFoldersOnTopToggle"), false));
    m_foldersFirst->setChecked(m_view->sortFoldersFirst());
    // The details view has a header of its own, with the sorting over each column.
    for (QToolButton *button : std::as_const(m_sortButtons)) {
        button->setVisible(m_view->viewMode() != DolphinView::DetailsView);
    }
}

void ViewHeader::updateSorting()
{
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

void ViewHeader::setMenuHandler(std::function<void(QWidget *)> handler)
{
    s_menuHandler = std::move(handler);
}

void ViewHeader::setActionProvider(std::function<QAction *(QWidget *, const QString &)> provider)
{
    s_actionProvider = std::move(provider);
}

bool ViewHeader::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_title && event->type() == QEvent::MouseButtonRelease && static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton) {
        Q_EMIT titleClicked();
        return true;
    }
    return QWidget::eventFilter(watched, event);
}
