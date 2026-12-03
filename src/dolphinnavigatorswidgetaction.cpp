/*
    This file is part of the KDE project
    SPDX-FileCopyrightText: 2020 Felix Ernst <felixernst@kde.org>

    SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
*/

#include "dolphinnavigatorswidgetaction.h"

#include "commandersettings.h"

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
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QStyle>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QWidgetAction>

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

QToolButton *DolphinNavigatorsWidgetAction::newPathMenuButton(DolphinUrlNavigator *urlNavigator, QWidget *parent)
{
    // OneCommander's "≡" at the left of the path: the path to edit or copy, the parent folders and the tab's history.
    auto *button = new QToolButton(parent);
    button->setObjectName(QStringLiteral("pathMenuButton"));
    new GreenDot(button);
    button->setIcon(QIcon::fromTheme(QStringLiteral("application-menu")));
    button->setToolTip(i18nc("@info:tooltip", "Path, parent folders and history"));
    button->setAutoRaise(true);
    button->setFocusPolicy(Qt::NoFocus);
    button->setPopupMode(QToolButton::InstantPopup);
    auto *menu = new QMenu(button);
    button->setMenu(menu);
    connect(menu, &QMenu::aboutToShow, menu, [menu, urlNavigator, button]() {
        menu->clear();
        // OneCommander's "Use new Path Edit dropdown": off, the "≡" makes the path editable instead of opening the menu.
        if (!CommanderSettings::boolValue(QStringLiteral("UseNewPathEdit"), true)) {
            QTimer::singleShot(0, menu, [menu, urlNavigator]() {
                menu->close();
                urlNavigator->setUrlEditable(true);
                urlNavigator->setFocus();
            });
            return;
        }
        // A click on the name of a column edits that column's path; otherwise the path of the folder shown.
        QUrl current = button->property("pathToEdit").toUrl();
        button->setProperty("pathToEdit", QVariant());
        if (current.isEmpty()) {
            current = urlNavigator->locationUrl();
        }

        // The path, selected, to type over or copy.
        auto *pathRow = new QWidget(menu);
        auto *pathLayout = new QHBoxLayout(pathRow);
        pathLayout->setContentsMargins(6, 4, 6, 4);
        auto *pathEdit = new QLineEdit(current.toDisplayString(QUrl::PreferLocalFile), pathRow);
        pathEdit->setObjectName(QStringLiteral("pathMenuEdit"));
        pathEdit->setMinimumWidth(360);
        pathEdit->selectAll();
        pathLayout->addWidget(pathEdit);
        auto *copy = new QToolButton(pathRow);
        copy->setIcon(QIcon::fromTheme(QStringLiteral("edit-copy")));
        copy->setToolTip(i18nc("@info:tooltip", "Copy the path"));
        copy->setAutoRaise(true);
        pathLayout->addWidget(copy);
        QObject::connect(copy, &QToolButton::clicked, menu, [pathEdit, menu]() {
            QApplication::clipboard()->setText(pathEdit->text());
            menu->close();
        });
        QObject::connect(pathEdit, &QLineEdit::returnPressed, menu, [pathEdit, menu, urlNavigator]() {
            const QUrl url = QUrl::fromUserInput(pathEdit->text(), QString(), QUrl::AssumeLocalFile);
            menu->close();
            if (url.isValid()) {
                urlNavigator->setLocationUrl(url);
            }
        });
        auto *pathAction = new QWidgetAction(menu);
        pathAction->setDefaultWidget(pathRow);
        menu->addAction(pathAction);
        QTimer::singleShot(0, pathEdit, [pathEdit]() {
            pathEdit->setFocus();
        });

        const auto addFolder = [menu, urlNavigator](const QUrl &url) {
            QString name = url.adjusted(QUrl::StripTrailingSlash).fileName();
            if (name.isEmpty()) {
                name = url.toDisplayString(QUrl::PreferLocalFile);
            }
            QAction *action = menu->addAction(QIcon::fromTheme(QStringLiteral("folder")), name);
            action->setToolTip(url.toDisplayString(QUrl::PreferLocalFile));
            QObject::connect(action, &QAction::triggered, urlNavigator, [urlNavigator, url]() {
                urlNavigator->setLocationUrl(url);
            });
        };
        // OneCommander's headings over the lists; a section of a menu is only a line with a style sheet.
        const auto addHeading = [menu](const QString &text) {
            auto *heading = new QLabel(text, menu);
            QFont font = heading->font();
            font.setPointSizeF(font.pointSizeF() * 1.2);
            heading->setFont(font);
            heading->setContentsMargins(10, 8, 10, 2);
            auto *headingAction = new QWidgetAction(menu);
            headingAction->setDefaultWidget(heading);
            headingAction->setEnabled(false);
            menu->addAction(headingAction);
        };
        addHeading(i18nc("@title:menu", "Parent folders"));
        for (QUrl up = KIO::upUrl(current); up.isValid() && up != current && !up.path().isEmpty();) {
            addFolder(up);
            const QUrl next = KIO::upUrl(up);
            if (next == up) {
                break;
            }
            up = next;
        }
        addHeading(i18nc("@title:menu", "Tab's history"));
        // OneCommander's "Remove duplicates from tab's path history": a folder is listed once, or each time it was visited.
        const bool withoutDuplicates = CommanderSettings::boolValue(QStringLiteral("RemoveDuplicatesFromTabsHistory"), true);
        QList<QUrl> seen;
        for (int i = 0; i < urlNavigator->historySize() && seen.size() < 15; ++i) {
            const QUrl url = urlNavigator->locationUrl(i);
            if (url.isValid() && !url.isEmpty() && (!withoutDuplicates || !seen.contains(url))) {
                seen << url;
                addFolder(url);
            }
        }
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
    auto emptyTrashButton = new QPushButton(QIcon::fromTheme(QStringLiteral("edit-delete")), i18nc("@action:button", "Empty Trash"), parent);
    emptyTrashButton->setToolTip(i18n("Empties Trash to create free space"));

    emptyTrashButton->setFlat(true);
    // A flat QPushButton is taller than the url navigator next to it, so let the navigator
    // decide the height of that row. Otherwise showing this button moves the whole window
    // contents down. See bug 522650
    emptyTrashButton->setSizePolicy(emptyTrashButton->sizePolicy().horizontalPolicy(), QSizePolicy::Ignored);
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
    auto networkFolderButton = new QPushButton(QIcon::fromTheme(QStringLiteral("folder-add")), i18nc("@action:button", "Add Network Folder"), parent);
    networkFolderButton->setFlat(true);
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
    auto kdeConnectButton = new QPushButton(QIcon::fromTheme(QStringLiteral("kdeconnect")), i18nc("@action:button", "Open KDE Connect"), parent);
    kdeConnectButton->setObjectName(QStringLiteral("KdeConnectButton"));
    kdeConnectButton->setFlat(true);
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
