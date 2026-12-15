/*
    This file is part of the KDE project
    SPDX-FileCopyrightText: 2020 Felix Ernst <felixernst@kde.org>

    SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
*/

#include "dolphinnavigatorswidgetaction.h"

#include "commandersettings.h"

#include "panels/favorites/favoritespanel.h"
#include "views/greendot.h"

#include "trash/dolphintrash.h"

#include <KCoreAddons>
#include <KLocalizedString>
#include <KNotificationJobUiDelegate>
#include <KService>

#include <KIO/ApplicationLauncherJob>
#include <KIO/CommandLauncherJob>
#include <KJob>

#include <KIO/Global>

#include <QApplication>
#include <QClipboard>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QStyle>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidgetAction>

namespace
{
// A flat QPushButton is taller than the url navigator next to it, so the navigator decides
// the height of the row. Otherwise showing one of these buttons moves the whole window
// contents down. See bugs 522650 and 527300
QPushButton *createNavigatorButton(const QString &iconName, const QString &text, QWidget *parent)
{
    auto button = new QPushButton(QIcon::fromTheme(iconName), text, parent);
    button->setFlat(true);
    button->setSizePolicy(button->sizePolicy().horizontalPolicy(), QSizePolicy::Ignored);
    return button;
}
}

DolphinNavigatorsWidgetAction::DolphinNavigatorsWidgetAction(QWidget *parent)
    : QWidgetAction{parent}
    , m_splitter{new QSplitter(Qt::Horizontal)}
    , m_adjustSpacingTimer{new QTimer(this)}
    , m_viewGeometriesHelper{m_splitter.get(), this}
{
    updateText();
    setIcon(QIcon::fromTheme(QStringLiteral("dialog-scripts")));

    m_splitter->setChildrenCollapsible(false);

    m_splitter->addWidget(createNavigatorWidget(Primary));
    m_splitter->setFocusProxy(primaryUrlNavigator());

    m_adjustSpacingTimer->setInterval(100);
    m_adjustSpacingTimer->setSingleShot(true);
    connect(m_adjustSpacingTimer.get(), &QTimer::timeout, this, &DolphinNavigatorsWidgetAction::adjustSpacing);
}

void DolphinNavigatorsWidgetAction::adjustSpacing()
{
    m_previousWindowWidth = qobject_cast<QWidget *>(parent())->window()->width();
    auto viewGeometries = m_viewGeometriesHelper.viewGeometries();
    const int widthOfSplitterPrimary = viewGeometries.globalXOfPrimary + viewGeometries.widthOfPrimary - viewGeometries.globalXOfNavigatorsWidget;
    const QList<int> splitterSizes = {widthOfSplitterPrimary, m_splitter->width() - widthOfSplitterPrimary - m_splitter->handleWidth()};
    m_splitter->setSizes(splitterSizes);

    // primary side of m_splitter
    int leadingSpacing = viewGeometries.globalXOfPrimary - viewGeometries.globalXOfNavigatorsWidget;
    if (leadingSpacing < 0) {
        leadingSpacing = 0;
    }
    int trailingSpacing = (viewGeometries.globalXOfNavigatorsWidget + m_splitter->width()) - (viewGeometries.globalXOfPrimary + viewGeometries.widthOfPrimary);
    if (trailingSpacing < 0 || emptyTrashButton(Primary)->isVisible() || networkFolderButton(Primary)->isVisible() || kdeConnectButton(Primary)->isVisible()) {
        trailingSpacing = 0;
    }
    const int widthLeftForUrlNavigator = m_splitter->widget(0)->width() - leadingSpacing - trailingSpacing;
    const int widthNeededForUrlNavigator = primaryUrlNavigator()->sizeHint().width() - widthLeftForUrlNavigator;
    if (widthNeededForUrlNavigator > 0) {
        trailingSpacing -= widthNeededForUrlNavigator;
        if (trailingSpacing < 0) {
            leadingSpacing += trailingSpacing;
            trailingSpacing = 0;
        }
        if (leadingSpacing < 0) {
            leadingSpacing = 0;
        }
    }
    spacing(Primary, Leading)->setMinimumWidth(leadingSpacing);
    spacing(Primary, Trailing)->setFixedWidth(trailingSpacing);

    // secondary side of m_splitter
    if (viewGeometries.globalXOfSecondary == INT_MIN) {
        Q_ASSERT(viewGeometries.widthOfSecondary == INT_MIN);
        return;
    }
    spacing(Primary, Trailing)->setFixedWidth(0);

    trailingSpacing = (viewGeometries.globalXOfNavigatorsWidget + m_splitter->width()) - (viewGeometries.globalXOfSecondary + viewGeometries.widthOfSecondary);
    if (trailingSpacing < 0 || emptyTrashButton(Secondary)->isVisible() || networkFolderButton(Secondary)->isVisible()
        || kdeConnectButton(Secondary)->isVisible()) {
        trailingSpacing = 0;
    } else {
        const int widthLeftForUrlNavigator2 = m_splitter->widget(1)->width() - trailingSpacing;
        const int widthNeededForUrlNavigator2 = secondaryUrlNavigator()->sizeHint().width() - widthLeftForUrlNavigator2;
        if (widthNeededForUrlNavigator2 > 0) {
            trailingSpacing -= widthNeededForUrlNavigator2;
            if (trailingSpacing < 0) {
                trailingSpacing = 0;
            }
        }
    }
    spacing(Secondary, Trailing)->setMinimumWidth(trailingSpacing);
}

void DolphinNavigatorsWidgetAction::createSecondaryUrlNavigator()
{
    Q_ASSERT(m_splitter->count() == 1);
    m_splitter->addWidget(createNavigatorWidget(Secondary));
    Q_ASSERT(m_splitter->count() == 2);
    secondaryUrlNavigator()->setBackgroundEnabled(primaryUrlNavigator()->isBackgroundEnabled());
    updateText();
}

void DolphinNavigatorsWidgetAction::followViewContainersGeometry(QWidget *primaryViewContainer, QWidget *secondaryViewContainer)
{
    m_viewGeometriesHelper.setViewContainers(primaryViewContainer, secondaryViewContainer);
    adjustSpacing();
}

bool DolphinNavigatorsWidgetAction::isInToolbar() const
{
    return qobject_cast<QToolBar *>(m_splitter->parentWidget());
}

DolphinUrlNavigator *DolphinNavigatorsWidgetAction::primaryUrlNavigator() const
{
    Q_ASSERT(m_splitter);
    return m_splitter->widget(0)->findChild<DolphinUrlNavigator *>();
}

DolphinUrlNavigator *DolphinNavigatorsWidgetAction::secondaryUrlNavigator() const
{
    Q_ASSERT(m_splitter);
    if (m_splitter->count() < 2) {
        return nullptr;
    }
    return m_splitter->widget(1)->findChild<DolphinUrlNavigator *>();
}

void DolphinNavigatorsWidgetAction::setSecondaryNavigatorVisible(bool visible)
{
    if (visible) {
        Q_ASSERT(m_splitter->count() == 2);
        m_splitter->widget(0)->setContentsMargins(0, 0, m_splitter->style()->pixelMetric(QStyle::PM_LayoutRightMargin), 0);
        m_splitter->widget(1)->setContentsMargins(m_splitter->style()->pixelMetric(QStyle::PM_LayoutLeftMargin), 0, 0, 0);
        m_splitter->widget(1)->setVisible(true);
    } else if (m_splitter->count() > 1) {
        m_splitter->widget(1)->setVisible(false);
        m_splitter->widget(0)->setContentsMargins(0, 0, 0, 0);
        m_splitter->widget(1)->setContentsMargins(0, 0, 0, 0);
        // Fix an unlikely event of wrong trash button visibility.
        emptyTrashButton(Secondary)->setVisible(false);
    }
    primaryUrlNavigator()->setHighlightFocusIndicator(visible);
    if (secondaryUrlNavigator()) {
        secondaryUrlNavigator()->setHighlightFocusIndicator(visible);
    }
    updateText();
}

void DolphinNavigatorsWidgetAction::setBackgroundEnabled(bool enabled)
{
    // Breeze wants a plain rectangle to fill the frame,
    // but let other QStyles style the navbar how they please
    const bool isBreezeStyle = m_splitter->style()->name() == QStringLiteral("breeze");
    m_splitter->setAutoFillBackground(!enabled && isBreezeStyle);
    m_splitter->setBackgroundRole(enabled ? QPalette::Window : QPalette::Base);
    primaryUrlNavigator()->setBackgroundEnabled(isBreezeStyle ? enabled : true);
    if (secondaryUrlNavigator()) {
        secondaryUrlNavigator()->setBackgroundEnabled(isBreezeStyle ? enabled : true);
    }
}

QWidget *DolphinNavigatorsWidgetAction::createWidget(QWidget *parent)
{
    QWidget *oldParent = m_splitter->parentWidget();
    if (oldParent && oldParent->layout()) {
        oldParent->layout()->removeWidget(m_splitter.get());
        QGridLayout *layout = qobject_cast<QGridLayout *>(oldParent->layout());
        if (qobject_cast<QToolBar *>(parent) && layout) {
            // in DolphinTabPage::insertNavigatorsWidget the minimumHeight of this row was
            // set to fit the m_splitter. Since we are now removing it again, the
            // minimumHeight can be reset to 0.
            layout->setRowMinimumHeight(0, 0);
        }
    }
    m_splitter->setParent(parent);
    return m_splitter.get();
}

void DolphinNavigatorsWidgetAction::deleteWidget(QWidget *widget)
{
    Q_UNUSED(widget)
    m_splitter->setParent(nullptr);
}

QWidget *DolphinNavigatorsWidgetAction::createNavigatorWidget(Side side) const
{
    auto navigatorWidget = new QWidget(m_splitter.get());
    auto layout = new QHBoxLayout{navigatorWidget};
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);

    if (side == Primary) {
        auto leadingSpacing = new QWidget{navigatorWidget};
        layout->addWidget(leadingSpacing);
    }
    auto urlNavigator = new DolphinUrlNavigator(navigatorWidget);
    layout->addWidget(newPathMenuButton(urlNavigator, navigatorWidget));
    layout->addWidget(urlNavigator);

    auto emptyTrashButton = newEmptyTrashButton(urlNavigator, navigatorWidget);
    layout->addWidget(emptyTrashButton);

    auto networkFolderButton = newNetworkFolderButton(urlNavigator, navigatorWidget);
    layout->addWidget(networkFolderButton);

    auto kdeConnectButton = newKdeConnectButton(urlNavigator, navigatorWidget);
    layout->addWidget(kdeConnectButton);

    connect(
        urlNavigator,
        &KUrlNavigator::urlChanged,
        this,
        [urlNavigator, this]() {
            // Update URL navigator to show a server URL entry placeholder text if we
            // just loaded the remote:/ page, to make it easier for users to figure out
            // that they can enter arbitrary remote URLs. See bug 414670
            if (urlNavigator->locationUrl().scheme() == QLatin1String("remote")) {
                if (!urlNavigator->isUrlEditable()) {
                    urlNavigator->setUrlEditable(true);
                }
                urlNavigator->clearText();
                urlNavigator->setPlaceholderText(i18n("Enter server URL (e.g. smb://[ip address])"));
            } else {
                urlNavigator->setPlaceholderText(QString());
            }

            // We have to wait for DolphinUrlNavigator::sizeHint() to update which
            // happens a little bit later than when urlChanged is emitted.
            this->m_adjustSpacingTimer->start();
        },
        Qt::QueuedConnection);

    auto trailingSpacing = new QWidget{navigatorWidget};
    layout->addWidget(trailingSpacing);
    return navigatorWidget;
}

namespace
{
/** Turns a click on the empty part of the path (KUrlNavigator's toggle button) into a click on the "≡". */
class EmptyPathClick : public QObject
{
public:
    EmptyPathClick(DolphinUrlNavigator *navigator, QToolButton *button)
        : QObject(button)
        , m_navigator(navigator)
        , m_button(button)
    {
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        Q_UNUSED(watched)
        if ((event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseButtonRelease)
            && static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton && !m_navigator->isUrlEditable()
            && CommanderSettings::boolValue(QStringLiteral("UseNewPathEdit"), true)) {
            if (event->type() == QEvent::MouseButtonRelease) {
                m_button->click();
            }
            return true;
        }
        return false;
    }

private:
    DolphinUrlNavigator *m_navigator;
    QToolButton *m_button;
};

/** A card of OneCommander's path editor: a title over folders, a click on one of which opens it. */
QWidget *pathEditorCard(const QString &title,
                        const QList<QUrl> &urls,
                        const std::function<void(const QUrl &)> &open,
                        QWidget *parent,
                        const std::function<QString(const QUrl &)> &nameOf = {})
{
    auto *card = new QFrame(parent);
    card->setObjectName(QStringLiteral("pathEditorCard"));
    card->setAccessibleName(title);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->setSpacing(0);
    auto *heading = new QLabel(title, card);
    QFont font = heading->font();
    font.setPointSizeF(font.pointSizeF() * 1.25);
    heading->setFont(font);
    heading->setContentsMargins(0, 0, 0, 6);
    layout->addWidget(heading);
    for (const QUrl &url : urls) {
        QString name = nameOf ? nameOf(url) : QString();
        if (name.isEmpty()) {
            name = url.adjusted(QUrl::StripTrailingSlash).fileName();
        }
        if (name.isEmpty()) {
            name = url.toDisplayString(QUrl::PreferLocalFile);
        }
        const QIcon icon = url.isLocalFile() ? QIcon::fromTheme(QStringLiteral("folder")) : QIcon::fromTheme(KIO::iconNameForUrl(url));
        auto *row = new QPushButton(icon, name, card);
        row->setObjectName(QStringLiteral("pathEditorFolder"));
        row->setFlat(true);
        row->setFocusPolicy(Qt::NoFocus);
        row->setToolTip(url.toDisplayString(QUrl::PreferLocalFile));
        row->setCursor(Qt::PointingHandCursor);
        QObject::connect(row, &QPushButton::clicked, card, [open, url]() {
            open(url);
        });
        layout->addWidget(row);
    }
    return card;
}
}

QToolButton *DolphinNavigatorsWidgetAction::newPathMenuButton(DolphinUrlNavigator *urlNavigator, QWidget *parent)
{
    // OneCommander's "≡" at the left of the path: its path editor, a panel as wide as the pane over the path, with the
    // path to type over or copy, and cards of folders to go to: the parent folders, the tab's history, the groups of
    // favorites and the history.
    auto *button = new QToolButton(parent);
    button->setObjectName(QStringLiteral("pathMenuButton"));
    new GreenDot(button);
    button->setIcon(QIcon::fromTheme(QStringLiteral("application-menu")));
    button->setToolTip(i18nc("@info:tooltip", "Edit the path, or go to a parent folder, a favorite or a folder of the history"));
    button->setAutoRaise(true);
    button->setFocusPolicy(Qt::NoFocus);
    // A click on the empty part of the path opens the editor too, as in OneCommander.
    urlNavigator->setProperty("pathMenuButton", QVariant::fromValue<QObject *>(button));
    // KUrlNavigator makes the path editable on a click on its empty part, which is the navigator itself or its
    // toggle button at the end.
    auto *emptyClick = new EmptyPathClick(urlNavigator, button);

    urlNavigator->installEventFilter(emptyClick);
    for (QAbstractButton *child : urlNavigator->findChildren<QAbstractButton *>()) {
        if (QByteArray(child->metaObject()->className()).endsWith("KUrlNavigatorToggleButton")) {
            child->installEventFilter(emptyClick);
        }
    }
    auto *menu = new QMenu(button);
    menu->setObjectName(QStringLiteral("pathEditor"));
    menu->setStyleSheet(
        QStringLiteral("QMenu#pathEditor { padding: 8px; }"
                       "QFrame#pathEditorCard { background: palette(button); border-radius: 6px; }"
                       "QPushButton#pathEditorFolder { text-align: left; border: none; padding: 2px 4px; }"
                       "QPushButton#pathEditorFolder:hover { background: rgba(128, 128, 128, 50); border-radius: 3px; }"));
    button->setProperty("pathEditor", QVariant::fromValue<QObject *>(menu));
    QObject::connect(button, &QToolButton::clicked, button, [button, menu, urlNavigator]() {
        // OneCommander's "Use new Path Edit dropdown": off, the "≡" makes the path editable instead.
        if (!CommanderSettings::boolValue(QStringLiteral("UseNewPathEdit"), true)) {
            urlNavigator->setUrlEditable(true);
            urlNavigator->setFocus();
            return;
        }
        Q_EMIT menu->aboutToShow();
        // Over the path, from the left edge of the pane to its right edge: the row of the "≡", or of the path bar when
        // the "≡" is not shown (one over the Miller columns, while they are hidden).
        QWidget *anchor = button->isVisible() ? static_cast<QWidget *>(button) : static_cast<QWidget *>(urlNavigator);
        QWidget *pane = button->isVisible() ? button->parentWidget() : urlNavigator->parentWidget();
        if (!pane) {
            pane = anchor;
        }
        const QPoint topLeft(pane->mapToGlobal(QPoint(0, 0)).x(), anchor->mapToGlobal(QPoint(0, 0)).y());
        menu->setFixedWidth(qMax(360, pane->width()));
        menu->popup(topLeft);
    });
    connect(menu, &QMenu::aboutToShow, menu, [menu, button, urlNavigator]() {
        if (!CommanderSettings::boolValue(QStringLiteral("UseNewPathEdit"), true)) {
            return;
        }
        // One panel, made again inside each time the editor opens.
        auto *panel = menu->findChild<QWidget *>(QStringLiteral("pathEditorPanel"));
        if (!panel) {
            panel = new QWidget(menu);
            panel->setObjectName(QStringLiteral("pathEditorPanel"));
            auto *panelAction = new QWidgetAction(menu);
            panelAction->setDefaultWidget(panel);
            menu->addAction(panelAction);
        }
        qDeleteAll(panel->findChildren<QWidget *>(Qt::FindDirectChildrenOnly));
        delete panel->layout();
        QUrl current = button->property("pathToEdit").toUrl();
        button->setProperty("pathToEdit", QVariant());
        if (current.isEmpty()) {
            current = urlNavigator->locationUrl();
        }
        const auto open = [menu, urlNavigator](const QUrl &url) {
            menu->close();
            urlNavigator->setLocationUrl(url);
        };

        auto *panelLayout = new QVBoxLayout(panel);
        panelLayout->setContentsMargins(0, 0, 0, 0);
        panelLayout->setSpacing(8);

        // The path, selected, to type over or copy; the field clears with its ×, and the panel closes with the last one.
        auto *pathRow = new QHBoxLayout;
        pathRow->setSpacing(4);
        auto *pathEdit = new QLineEdit(current.toDisplayString(QUrl::PreferLocalFile), panel);
        pathEdit->setObjectName(QStringLiteral("pathMenuEdit"));
        pathEdit->setClearButtonEnabled(true);
        pathEdit->selectAll();
        pathRow->addWidget(pathEdit, 1);
        auto *copy = new QToolButton(panel);
        copy->setObjectName(QStringLiteral("pathEditorCopy"));
        copy->setIcon(QIcon::fromTheme(QStringLiteral("edit-copy")));
        copy->setToolTip(i18nc("@info:tooltip", "Copy the path"));
        copy->setAutoRaise(true);
        pathRow->addWidget(copy);
        auto *close = new QToolButton(panel);
        close->setIcon(QIcon::fromTheme(QStringLiteral("window-close")));
        close->setToolTip(i18nc("@info:tooltip", "Close"));
        close->setAutoRaise(true);
        pathRow->addWidget(close);
        panelLayout->addLayout(pathRow);
        QObject::connect(copy, &QToolButton::clicked, menu, [pathEdit, menu]() {
            QApplication::clipboard()->setText(pathEdit->text());
            menu->close();
        });
        QObject::connect(close, &QToolButton::clicked, menu, &QMenu::close);
        QObject::connect(pathEdit, &QLineEdit::returnPressed, menu, [pathEdit, open]() {
            const QUrl url = QUrl::fromUserInput(pathEdit->text(), QString(), QUrl::AssumeLocalFile);
            if (url.isValid()) {
                open(url);
            }
        });

        // The cards, in a list that scrolls when they are more than the window has room for.
        auto *scroll = new QScrollArea(panel);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setWidgetResizable(true);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        auto *cards = new QWidget(scroll);
        cards->setAutoFillBackground(false);
        auto *cardsLayout = new QVBoxLayout(cards);
        cardsLayout->setContentsMargins(0, 0, 0, 0);
        cardsLayout->setSpacing(8);
        scroll->setWidget(cards);
        scroll->viewport()->setAutoFillBackground(false);

        QList<QUrl> parents;
        for (QUrl up = KIO::upUrl(current); up.isValid() && up != current && !up.path().isEmpty();) {
            parents << up;
            const QUrl next = KIO::upUrl(up);
            if (next == up) {
                break;
            }
            up = next;
        }
        if (!parents.isEmpty()) {
            cardsLayout->addWidget(pathEditorCard(i18nc("@title:group", "Parent folders"), parents, open, cards));
        }
        // OneCommander's "Remove duplicates from tab's path history": a folder is listed once, or each time it was visited.
        const bool withoutDuplicates = CommanderSettings::boolValue(QStringLiteral("RemoveDuplicatesFromTabsHistory"), false);
        QList<QUrl> tabHistory;
        for (int i = 0; i < urlNavigator->historySize() && tabHistory.size() < 15; ++i) {
            const QUrl url = urlNavigator->locationUrl(i);
            if (url.isValid() && !url.isEmpty() && (!withoutDuplicates || !tabHistory.contains(url))) {
                tabHistory << url;
            }
        }
        if (!tabHistory.isEmpty()) {
            cardsLayout->addWidget(pathEditorCard(i18nc("@title:group", "Tab's history"), tabHistory, open, cards));
        }
        if (auto *favorites = button->window()->findChild<FavoritesPanel *>()) {
            // The names the sidebar gives the folders, aliases included.
            const auto nameOf = [favorites](const QUrl &url) {
                return url.scheme() == QLatin1String("trash") ? i18nc("@item the trash folder", "Trash") : favorites->displayName(url);
            };
            for (const QString &group : favorites->groups()) {
                const QList<QUrl> urls = favorites->favorites(group);
                if (!urls.isEmpty()) {
                    cardsLayout->addWidget(pathEditorCard(group, urls, open, cards, nameOf));
                }
            }
            const QList<QUrl> history = favorites->history();
            if (!history.isEmpty()) {
                cardsLayout->addWidget(pathEditorCard(i18nc("@title:group", "History"), history, open, cards, nameOf));
            }
        }
        cardsLayout->addStretch();
        // As tall as the cards, up to most of the window.
        const int room = qMax(200, button->window()->height() - (button->mapTo(button->window(), QPoint(0, 0)).y()) - 80);
        scroll->setFixedHeight(qMin(room, cards->sizeHint().height() + 2));
        panelLayout->addWidget(scroll);

        QTimer::singleShot(0, pathEdit, [pathEdit]() {
            pathEdit->setFocus();
            pathEdit->selectAll();
        });
    });
    return button;
}

QPushButton *DolphinNavigatorsWidgetAction::emptyTrashButton(DolphinNavigatorsWidgetAction::Side side)
{
    int sideIndex = (side == Primary ? 0 : 1);
    if (side == Primary) {
        return static_cast<QPushButton *>(m_splitter->widget(sideIndex)->layout()->itemAt(2)->widget());
    }
    return static_cast<QPushButton *>(m_splitter->widget(sideIndex)->layout()->itemAt(1)->widget());
}

QPushButton *DolphinNavigatorsWidgetAction::newEmptyTrashButton(const DolphinUrlNavigator *urlNavigator, QWidget *parent) const
{
    auto emptyTrashButton = createNavigatorButton(QStringLiteral("edit-delete"), i18nc("@action:button", "Empty Trash"), parent);
    emptyTrashButton->setToolTip(i18n("Empties Trash to create free space"));
    connect(emptyTrashButton, &QPushButton::clicked, this, [parent, emptyTrashButton]() {
        emptyTrashButton->setDisabled(true);
        auto *job = Trash::empty(parent);
        QObject::connect(job, &KJob::result, emptyTrashButton, [emptyTrashButton]() {
            emptyTrashButton->setDisabled(Trash::isEmpty());
        });
    });
    connect(&Trash::instance(), &Trash::emptinessChanged, emptyTrashButton, &QPushButton::setDisabled);
    emptyTrashButton->hide();
    connect(urlNavigator, &KUrlNavigator::urlChanged, this, [emptyTrashButton, urlNavigator]() {
        emptyTrashButton->setVisible(urlNavigator->locationUrl().scheme() == QLatin1String("trash"));
    });
    emptyTrashButton->setDisabled(Trash::isEmpty());
    return emptyTrashButton;
}

QPushButton *DolphinNavigatorsWidgetAction::networkFolderButton(DolphinNavigatorsWidgetAction::Side side)
{
    int sideIndex = (side == Primary ? 0 : 1);
    if (side == Primary) {
        return static_cast<QPushButton *>(m_splitter->widget(sideIndex)->layout()->itemAt(3)->widget());
    }
    return static_cast<QPushButton *>(m_splitter->widget(sideIndex)->layout()->itemAt(2)->widget());
}

QPushButton *DolphinNavigatorsWidgetAction::newNetworkFolderButton(const DolphinUrlNavigator *urlNavigator, QWidget *parent) const
{
    auto networkFolderButton = createNavigatorButton(QStringLiteral("folder-add"), i18nc("@action:button", "Add Network Folder"), parent);
    connect(networkFolderButton, &QPushButton::clicked, this, [networkFolderButton]() {
        const KService::Ptr service = KService::serviceByDesktopName(QStringLiteral("org.kde.knetattach"));
        auto *job = new KIO::ApplicationLauncherJob(service, networkFolderButton);
        auto *delegate = new KNotificationJobUiDelegate;
        delegate->setAutoErrorHandlingEnabled(true);
        job->setUiDelegate(delegate);
        job->start();
    });
    networkFolderButton->hide();
    connect(urlNavigator, &KUrlNavigator::urlChanged, this, [networkFolderButton, urlNavigator]() {
        if (urlNavigator->locationUrl().scheme() == QLatin1String("remote")) {
            // Looking up a service can be a bit slow, so we only do it now when it becomes necessary.
            const KService::Ptr service = KService::serviceByDesktopName(QStringLiteral("org.kde.knetattach"));
            networkFolderButton->setVisible(service);
        } else {
            networkFolderButton->setVisible(false);
        }
    });
    return networkFolderButton;
}

QPushButton *DolphinNavigatorsWidgetAction::kdeConnectButton(DolphinNavigatorsWidgetAction::Side side)
{
    const int sideIndex = (side == Primary ? 0 : 1);
    return m_splitter->widget(sideIndex)->findChild<QPushButton *>(QStringLiteral("KdeConnectButton"));
}

QPushButton *DolphinNavigatorsWidgetAction::newKdeConnectButton(const DolphinUrlNavigator *urlNavigator, QWidget *parent) const
{
    auto kdeConnectButton = createNavigatorButton(QStringLiteral("kdeconnect"), i18nc("@action:button", "Open KDE Connect"), parent);
    kdeConnectButton->setObjectName(QStringLiteral("KdeConnectButton"));
    connect(kdeConnectButton, &QPushButton::clicked, urlNavigator, [kdeConnectButton, urlNavigator]() {
        QStringList args;
        if (const QString deviceId = urlNavigator->locationUrl().host(); !deviceId.isEmpty()) {
            args << QStringLiteral("--device") << deviceId;
        }
        auto *job = new KIO::CommandLauncherJob(QStringLiteral("kdeconnect-app"), args);
        job->setDesktopName(QStringLiteral("org.kde.kdeconnect.app"));
        job->setUiDelegate(new KNotificationJobUiDelegate(KJobUiDelegate::AutoErrorHandlingEnabled));
        job->start();
    });
    kdeConnectButton->hide();
    connect(urlNavigator, &KUrlNavigator::urlChanged, kdeConnectButton, [kdeConnectButton, urlNavigator]() {
        kdeConnectButton->setVisible(urlNavigator->locationUrl().scheme() == QLatin1String("kdeconnect")
                                     && KService::serviceByDesktopName(QStringLiteral("org.kde.kdeconnect.app")));
    });
    return kdeConnectButton;
}

QWidget *DolphinNavigatorsWidgetAction::spacing(Side side, Position position) const
{
    int sideIndex = (side == Primary ? 0 : 1);
    if (position == Leading) {
        Q_ASSERT(side == Primary); // The secondary side of the splitter has no leading spacing.
        return m_splitter->widget(sideIndex)->layout()->itemAt(0)->widget();
    }
    if (side == Primary) {
        return m_splitter->widget(sideIndex)->layout()->itemAt(5)->widget();
    }
    return m_splitter->widget(sideIndex)->layout()->itemAt(4)->widget();
}

void DolphinNavigatorsWidgetAction::updateText()
{
    const int urlNavigatorsAmount = m_splitter->count() > 1 && m_splitter->widget(1)->isVisible() ? 2 : 1;
    setText(i18ncp("@action:inmenu", "Location Bar", "Location Bars", urlNavigatorsAmount));
}

DolphinNavigatorsWidgetAction::ViewGeometriesHelper::ViewGeometriesHelper(QWidget *navigatorsWidget, DolphinNavigatorsWidgetAction *navigatorsWidgetAction)
    : m_navigatorsWidget{navigatorsWidget}
    , m_navigatorsWidgetAction{navigatorsWidgetAction}
{
    Q_ASSERT(navigatorsWidget);
    Q_ASSERT(navigatorsWidgetAction);
}

bool DolphinNavigatorsWidgetAction::ViewGeometriesHelper::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Resize) {
        if (qobject_cast<QWidget *>(m_navigatorsWidgetAction->parent())->window()->width() != m_navigatorsWidgetAction->m_previousWindowWidth) {
            // The window is being resized which means not all widgets have gotten their new sizes yet.
            // Let's wait a bit so the sizes of the navigatorsWidget and the viewContainers have all
            // had a chance to be updated.
            m_navigatorsWidgetAction->m_adjustSpacingTimer->start();
        } else {
            m_navigatorsWidgetAction->adjustSpacing();
            // We could always use the m_adjustSpacingTimer instead of calling adjustSpacing() directly
            // here but then the navigatorsWidget doesn't fluently align with the viewContainers when
            // the DolphinTabPage::m_expandViewAnimation is animating.
        }
        return false;
    }
    return QObject::eventFilter(watched, event);
}

void DolphinNavigatorsWidgetAction::ViewGeometriesHelper::setViewContainers(QWidget *primaryViewContainer, QWidget *secondaryViewContainer)
{
    Q_ASSERT(primaryViewContainer);
    if (m_primaryViewContainer) {
        m_primaryViewContainer->removeEventFilter(this);
    }
    primaryViewContainer->installEventFilter(this);
    m_primaryViewContainer = primaryViewContainer;

    // It is not possible to resize the secondaryViewContainer without simultaneously
    // resizing the primaryViewContainer so we don't have to installEventFilter() here.
    m_secondaryViewContainer = secondaryViewContainer;
}

DolphinNavigatorsWidgetAction::ViewGeometriesHelper::Geometries DolphinNavigatorsWidgetAction::ViewGeometriesHelper::viewGeometries()
{
    Q_ASSERT(m_primaryViewContainer);
    Geometries geometries;

    // width
    geometries.widthOfPrimary = m_primaryViewContainer->width();
    if (m_secondaryViewContainer) {
        geometries.widthOfSecondary = m_secondaryViewContainer->width();
    } else {
        geometries.widthOfSecondary = INT_MIN;
    }

    // globalX
    if (QApplication::layoutDirection() == Qt::LeftToRight) {
        geometries.globalXOfNavigatorsWidget = m_navigatorsWidget->mapToGlobal(QPoint(0, 0)).x();
        geometries.globalXOfPrimary = m_primaryViewContainer->mapToGlobal(QPoint(0, 0)).x();
        geometries.globalXOfSecondary = !m_secondaryViewContainer ? INT_MIN : m_secondaryViewContainer->mapToGlobal(QPoint(0, 0)).x();
    } else {
        // When the direction is reversed, globalX does not change.
        // For the adjustSpacing() code to work we need globalX to measure from right to left
        // and to measure up to the rightmost point of a widget instead of the leftmost.
        geometries.globalXOfNavigatorsWidget = (-1) * (m_navigatorsWidget->mapToGlobal(QPoint(0, 0)).x() + m_navigatorsWidget->width());
        geometries.globalXOfPrimary = (-1) * (m_primaryViewContainer->mapToGlobal(QPoint(0, 0)).x() + geometries.widthOfPrimary);
        geometries.globalXOfSecondary =
            !m_secondaryViewContainer ? INT_MIN : (-1) * (m_secondaryViewContainer->mapToGlobal(QPoint(0, 0)).x() + geometries.widthOfSecondary);
    }
    return geometries;
}

#include "moc_dolphinnavigatorswidgetaction.cpp"
