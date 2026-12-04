/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*
 * Tests what dolphinCommander adds to Dolphin or changes in it, so that a merge of a newer
 * Dolphin that breaks one of these features fails here. Dolphin's own tests test Dolphin.
 */

#include "commandersettings.h"
#include "commandertools.h"
#include "dolphin_columnsmodesettings.h"
#include "dolphin_contentdisplaysettings.h"
#include "dolphin_generalsettings.h"
#include "dolphincontextmenu.h"
#include "dolphinmainwindow.h"
#include "dolphinnavigatorswidgetaction.h"
#include "dolphintabbar.h"
#include "dolphintabpage.h"
#include "dolphintabwidget.h"
#include "dolphinviewcontainer.h"
#include "fileautomator.h"
#include "jobqueue.h"
#include "kitemviews/kfileitemlistview.h"
#include "kitemviews/kfileitemlistwidget.h"
#include "kitemviews/kfileitemmodel.h"
#include "kitemviews/kitemlistcontainer.h"
#include "kitemviews/kitemlistcontroller.h"
#include "kitemviews/kitemlistselectionmanager.h"
#include "kitemviews/kitemlistview.h"
#include "kitemviews/kitemlistwidget.h"
#include "kitemviews/private/kfileitemmodelfilter.h"
#include "kitemviews/private/kitemlistroleeditor.h"
#include "kitemviews/private/kitemlistsmoothscroller.h"
#include "panels/favorites/favoritespanel.h"
#include "panels/places/drivescard.h"
#include "panels/places/foldercard.h"
#include "panels/places/placespanel.h"
#include "settings/commandersettingsdialog.h"
#include "sidessplitter.h"
#include "statusbar/dolphinstatusbar.h"
#include "testdir.h"
#include "views/columnsstrip.h"
#include "views/dolphincolumnpane.h"
#include "views/dolphincolumnsview.h"
#include "views/dolphinview.h"
#include "views/draganddrophelper.h"
#include "views/filepreviewwidget.h"
#include "views/itemdetailspane.h"
#include "views/viewheader.h"
#include "views/viewproperties.h"
#include "views/zoomlevelinfo.h"

#include <KActionCollection>
#include <KActionMenu>
#include <KConfigGroup>
#include <KCoreDirLister>
#include <KFileItemActions>
#include <KFileMetaData/UserMetaData>
#include <KSharedConfig>
#include <KZip>

#include <KIO/CopyJob>
#include <KIO/Global>
#include <QAbstractButton>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QColorDialog>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QDir>
#include <QDropEvent>
#include <QFile>
#include <QGraphicsSceneDragDropEvent>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QImage>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMimeData>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QScopeGuard>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalSpy>
#include <QSpinBox>
#include <QSplitterHandle>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QSysInfo>
#include <QSystemTrayIcon>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QTimeZone>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QTreeWidget>
#include <QWheelEvent>
#include <QWidgetAction>
#include <memory>

class DolphinCommanderFeaturesTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();

    void testTheDrivesCardListsTheDrives();
    void testTheFolderCardListsTheLastFolders();
    void testTheNetworkCardOpensTheNetwork();
    void testTheSettingsWindowHasOneCommandersTabsAndSettings();
    void testSettingsChangeWhatTheProgramDoes();
    void testFilesCanBeTreatedAsHidden();
    void testDatesAndSizesFollowTheirFormats();
    void testANewFolderStartsWithTheChosenViewAndSorting();
    void testClickingOutsideARenameRenamesOrCancels();
    void testADropMovesOrCopiesByTheChosenBehavior();
    void testALongNameIsCutShortAndKeepsItsExtension();
    void testOpeningItemsFollowsTheSetting();
    void testFolderSizesFollowTheSetting();
    void testAFolderCanBeMonitoredForChanges();
    void testTheLinuxEquivalentsOfWindowsSettings();
    void testTheRightClickMenusHaveOneCommandersEntries();
    void testCreateLinkMakesALinkNextToTheItem();
    void testTheSidebarAndHeaderAreOneCommanders();
    void testDotFilesCanBeLeftShown();
    void testTheHeaderCanToggleFoldersAboveFiles();
    void testExcludedWatcherKeywordsSilenceChanges();
    void testTheColumnsKeepTheWidthsOfTheSettings();
    void testAFolderCanInheritItsParentsViewAndShowTheCreationDate();
    void testTheHeaderHasAMenuButton();
    void testDetailsIsTheDefaultViewMode();
    void testTheHeaderSwitchesToColumnsAndBack();
    void testTheMillerColumnsWorkAsOneCommanders();
    void testTheColumnTitlesTakeThePlaceOfThePathBar();
    void testMenuPaddingLiveSortAndHistorySettings();
    void testTheColumnPaneExpandsAndAligns();
    void testTheColumnsLayoutExpandsAndAligns();
    void testItemColoringFocusAndFolderThumbnails();
    void testTheLastOfOneCommandersSettings();
    void testTheSettingsFoundInOneCommandersWindow();
    void testDraggingIsOneCommanders();
    void testTheMillerColumnsFollowASwappedView();
    void testTypingFiltersAndEscapeClosesTheFilter_data();
    void testTypingFiltersAndEscapeClosesTheFilter();
    void testATabMovesToTheOtherSide();
    void testATabDroppedAmongPinnedTabsGoesAfterThem();
    void testRenamePatterns_data();
    void testRenamePatterns();
    void testChecksums();
    void testFindDuplicates();
    void testFolderSize();
    void testToDoNames();
    void testConvertImage();
    void testTheTwoSidesCanBeSwapped();
    void testAFolderCanBeMirroredToTheOtherSide();
    void testTheOtherSideCanBeUpdated();
    void testNotesAndColorLabelsAreMadeFromTheMenus();
    void testToDosFileViewsAndLayoutsWork();
    void testThePasteAndQueueActionsWork();
    void testSelectingByPatternAndTheColumnsToggle();
    void testTheDialogsOfTheToolsShowTheirResults();
    void testFoldersCanAlwaysBeSortedByName();
    void testTheNotificationsPanelListsTheMessages();
    void testAToDoIsCheckedOffByClickingItsCheckbox();
    void testTheColorThemesRecolorTheProgram();
    void testACustomThemeUsesTheColorsThatWereChosen();
    void testTheTextSizeAndIconThemeCanBeChosen();
    void testAThemeCanBeSavedToAFileAndLoadedAgain();
    void testAStyleSheetRestylesTheProgramAndTravelsWithTheTheme();
    void testTheQuickViewStepsWithTheUpAndDownKeys();
    void testAViewDesignGoesToAFileAndComesBack();
    void testClosingTheWindowCanOnlyHideIt();
    void testTheTextOfOfficeDocumentsIsShown();
    void testAPictureCanBeShownFittedFilledOrAtItsOwnSize();
    void testTakeScreenshots();
    void testTheQuickViewOffersAMapForAPhotoWithAPosition();
    void testTheQuickViewSeeksAndStepsThroughSound();
    void testADesignCanBeTriedWithoutSavingIt();
    void testTheFirstStartAsksForALayoutAndATheme();
    void testTheFileViewDesignerEditsAndAppliesAView();
    void testColumnsCanBeHiddenWhenTheViewIsNarrow();
    void testF7ShowsOnlyTheNames();
    void testALostWindowCanBeCenteredAndTheThemeReloaded();
    void testEachColumnCanHaveItsOwnHideWidth();
    void testItemScrollingStepsByRows();
    void testASavedFileViewKeepsTheColumnWidths();
    void testAFolderImageIsPaintedBehindTheItems();
    void testColorLabelsAndAgeStripesArePainted();
    void testJobsRunOneAfterAnother();
    void testTheMainToolbarHasOneCommandersButtons();
    void testNewFilesComeFromTemplates();
    void testThePreviewScalesSmoothlyOrPixelated();
    void testThePreviewGuessesHowToShowAPicture();
    void testTheSmallStatusBarKeepsClearOfThePreview();
    void testFilesDroppedOnAFavoriteAreMovedIntoIt();
    void testTheFavoritesPanelKeepsAHistoryAndAliases();
    void testAFolderOfPicturesIsShownWithThumbnails();
    void testTheWindowDocksIntoTheLowerHalfOfTheScreen();
    void testStaleTabsAreThoseNotShownForADay();
    void testAWebAddressBecomesALinkFile();
    void testPathsAreCopiedInTheChosenFormat();
    void testTheNewFolderWindowHasThreeWays();
    void testPastingTextMakesAFile();
    void testRenamingSeveralFilesOpensTheBatchRename();
    void testTheFileAutomatorNamesFilesAsOneCommanders();
    void testTheFileAutomatorWindowIsOneCommanders();
    void testTheFileAutomatorRenamesAndMoves();
    void testColumnTitlesOpenTheirFolders();
    void testThePathEditorIsOneCommanders();
    void testTheNavigationRowAndDefaultsAreOneCommanders();
    void testLinksAreMadeFromTheClipboard();
    void testAFileTellsItsMetadata();
    void testAWorkspaceRemembersTheLayoutAndPosition();
    void testEveryLayoutIsOneCommanders();
    void testTheDetailsPaneHasItsButtons();
    void testTheRichFileViewShowsPreviewsInTallRows();
    void testUserIconsReplaceTheIconsOfAKind();
    void testFavoritesAreKeptInGroups();
    void testADriveSaysHowFullItIs();
    void testTheNordThemeHasItsColors();
    void testTheDatesAreDrawnOnBadges();
    void testTheDetailsPaneDescribesTheSelectedFile();
    void testLockedColumnDividersCannotBeDragged();
    void testClipboardAsFile();
    void testTheMainWindowHasTheOneCommanderActions();

private:
    void waitForViewReady(DolphinViewContainer *container);
    QToolButton *headerModeButton(DolphinView::Mode mode) const;

    TestDir *m_testDir = nullptr;
    DolphinViewContainer *m_container = nullptr;
};

void DolphinCommanderFeaturesTest::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    // What an earlier run left behind (a window state, the sessions, the settings of the fork) is not part of this run.
    QFile::remove(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/dolphincommanderfeaturestestrc"));
    QDir(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/dolphincommanderfeaturestest")).removeRecursively();
    GeneralSettings::setGlobalViewProps(false);
}

void DolphinCommanderFeaturesTest::init()
{
    // A window opens in the layout the last one had; each test starts in the Standard layout.
    CommanderSettings::remove(QStringLiteral("Layout"));
    QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/view_properties")).removeRecursively();

    m_testDir = new TestDir();
    m_testDir->createDir("subdir");
    m_testDir->createFile("subdir/inner.txt");
    m_testDir->createFile("file1.txt");
    m_testDir->createFile("file2.txt");
    KCoreDirLister lister;
    lister.openUrl(m_testDir->url());
    QTRY_VERIFY_WITH_TIMEOUT(lister.isFinished(), 5000);

    m_container = new DolphinViewContainer(m_testDir->url(), nullptr);
    m_container->resize(800, 600);
    m_container->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_container));
    waitForViewReady(m_container);
}

void DolphinCommanderFeaturesTest::cleanup()
{
    delete m_container;
    m_container = nullptr;
    delete m_testDir;
    m_testDir = nullptr;
}

void DolphinCommanderFeaturesTest::waitForViewReady(DolphinViewContainer *container)
{
    QTRY_VERIFY_WITH_TIMEOUT(container->view()->itemsCount() > 0, 5000);
}

QToolButton *DolphinCommanderFeaturesTest::headerModeButton(DolphinView::Mode mode) const
{
    auto *header = m_container->findChild<ViewHeader *>();
    if (!header) {
        return nullptr;
    }
    const auto buttons = header->findChildren<QToolButton *>();
    for (QToolButton *button : buttons) {
        const QVariant buttonMode = button->property("viewMode");
        if (buttonMode.isValid() && buttonMode.toInt() == int(mode)) {
            return button;
        }
    }
    return nullptr;
}

void DolphinCommanderFeaturesTest::testTheDrivesCardListsTheDrives()
{
    QCOMPARE(DrivesCard::usageText(1204'000'000'000, 1991'000'000'000),
             QLocale().toString(1204) + QLatin1String(" / ") + QLocale().toString(1991) + QLatin1String(" GB"));
    DrivesCard card;
    QVERIFY(!card.mountPoints().isEmpty());
    QVERIFY(card.mountPoints().contains(QStringLiteral("/")) || card.mountPoints().contains(QStringLiteral("/home")));
    QVERIFY(card.sizeHint().height() > 30);

    // A click on the first line opens that drive.
    QSignalSpy spy(&card, &DrivesCard::driveActivated);
    card.resize(card.sizeHint());
    QTest::mouseClick(&card, Qt::LeftButton, Qt::NoModifier, QPoint(30, 8 + 28 + 10));
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toUrl(), QUrl::fromLocalFile(card.mountPoints().first()));
}

void DolphinCommanderFeaturesTest::testTheFolderCardListsTheLastFolders()
{
    FolderCard card;
    card.show();
    QVERIFY(card.isHidden() || card.urls().isEmpty()); // nothing opened yet: nothing to show
    QList<QUrl> urls;
    for (int i = 0; i < 9; ++i) {
        urls << QUrl::fromLocalFile(QStringLiteral("/tmp/folder%1").arg(i));
    }
    card.setUrls(urls);
    QCOMPARE(card.urls().size(), int(FolderCard::MaxEntries)); // only the newest ones
    QCOMPARE(card.urls().first(), urls.first());
    QVERIFY(!card.isHidden());

    QSignalSpy spy(&card, &FolderCard::urlActivated);
    card.resize(card.sizeHint());
    QTest::mouseClick(&card, Qt::LeftButton, Qt::NoModifier, QPoint(30, 8 + 28 + 30)); // the second line
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toUrl(), urls.at(1));
    card.setUrls({});
    QVERIFY(card.isHidden());
}

void DolphinCommanderFeaturesTest::testTheNetworkCardOpensTheNetwork()
{
    FolderCard card;
    card.setTitle(QStringLiteral("Network"));
    card.setTitleClickable(true);
    card.setVisible(true);
    card.resize(card.sizeHint());
    QSignalSpy spy(&card, &FolderCard::titleClicked);
    QTest::mouseClick(&card, Qt::LeftButton, Qt::NoModifier, QPoint(30, 20));
    QCOMPARE(spy.count(), 1);
    // A card whose title is not clickable stays quiet.
    card.setTitleClickable(false);
    QTest::mouseClick(&card, Qt::LeftButton, Qt::NoModifier, QPoint(30, 20));
    QCOMPARE(spy.count(), 1);
}

void DolphinCommanderFeaturesTest::testTheSettingsWindowHasOneCommandersTabsAndSettings()
{
    // The tabs are OneCommander's, in its order.
    QCOMPARE(CommanderSettingsDialog::tabs(),
             QStringList({QStringLiteral("General"),
                          QStringLiteral("View"),
                          QStringLiteral("Columns"),
                          QStringLiteral("Preview"),
                          QStringLiteral("Theme"),
                          QStringLiteral("Window"),
                          QStringLiteral("Advanced"),
                          QStringLiteral("Other")}));
    QSet<QString> keys;
    for (const CommanderSettingsDialog::Setting &setting : CommanderSettingsDialog::settings()) {
        QVERIFY2(CommanderSettingsDialog::tabs().contains(setting.tab), qPrintable(setting.key));
        QVERIFY2(!keys.contains(setting.key), qPrintable(QStringLiteral("twice: ") + setting.key));
        keys.insert(setting.key);
        if (setting.kind == CommanderSettingsDialog::Kind::Choice) {
            bool found = false;
            for (const auto &choice : setting.choices) {
                found = found || choice.value == setting.defaultValue.toString();
            }
            QVERIFY2(found, qPrintable(setting.key));
        }
    }
    QVERIFY(keys.size() > 150);

    // Every setting is in the window, and a change is saved and announced at once.
    CommanderSettingsDialog dialog;
    for (const QString &key : std::as_const(keys)) {
        QVERIFY2(dialog.findChild<QWidget *>(QStringLiteral("setting-") + key), qPrintable(key));
    }
    QSignalSpy spy(CommanderSettings::notifier(), &CommanderSettings::Notifier::changed);
    auto *box = dialog.findChild<QCheckBox *>(QStringLiteral("setting-UseDoubleClickToOpenParent"));
    QVERIFY(box);
    const bool before = box->isChecked();
    box->setChecked(!before);
    QCOMPARE(CommanderSettings::boolValue(QStringLiteral("UseDoubleClickToOpenParent"), true), !before);
    QCOMPARE(spy.count(), 1);
    // Settings for Windows are shown and cannot be changed.
    QVERIFY(!dialog.findChild<QWidget *>(QStringLiteral("setting-DialogConnector"))->isEnabled());
    // "Restore to default" puts it back.
    dialog.findChild<QPushButton *>(QStringLiteral("setting-RestoreDefault"))->click();
    QVERIFY(box->isChecked());
    QVERIFY(CommanderSettings::boolValue(QStringLiteral("UseDoubleClickToOpenParent"), true));
}

void DolphinCommanderFeaturesTest::testSettingsChangeWhatTheProgramDoes()
{
    // The double-click threshold is the one the setting says.
    const int interval = QApplication::doubleClickInterval();
    CommanderSettings::setValue(QStringLiteral("MouseDebounceTime"), 555);
    DolphinMainWindow window; // reads it at start and listens to changes
    CommanderSettings::setValue(QStringLiteral("MouseDebounceTime"), 600);
    QCOMPARE(QApplication::doubleClickInterval(), 600);
    CommanderSettings::remove(QStringLiteral("MouseDebounceTime"));
    QApplication::setDoubleClickInterval(interval);

    // The sidebar cards are shown or hidden.
    auto *network = window.findChild<QWidget *>(QStringLiteral("commanderNetworkCard"));
    QVERIFY(network);
    CommanderSettings::setValue(QStringLiteral("ShowNetworksInSidebar"), false);
    QVERIFY(network->isHidden());
    CommanderSettings::setValue(QStringLiteral("ShowNetworksInSidebar"), true);
    QVERIFY(!network->isHidden());
    CommanderSettings::remove(QStringLiteral("ShowNetworksInSidebar"));

    // Tabs show the full path when asked to.
    window.openDirectories(QList<QUrl>{QUrl::fromLocalFile(QDir::tempPath())}, false);
    QTRY_VERIFY_WITH_TIMEOUT(window.activeViewContainer(), 5000);
    // The Scripts button at the end of the folder's buttons shows unless "Show Scripts button" is off.
    auto *scripts = window.findChild<QToolButton *>(QStringLiteral("headerScripts"));
    QVERIFY(scripts);
    QVERIFY(!scripts->isHidden());
    CommanderSettings::setValue(QStringLiteral("ShowScriptsButton"), false);
    QVERIFY(scripts->isHidden());
    CommanderSettings::remove(QStringLiteral("ShowScriptsButton"));
    QVERIFY(!scripts->isHidden());

    DolphinTabWidget *tabsWithATab = nullptr;
    const auto tabWidgets = window.findChildren<DolphinTabWidget *>();
    for (DolphinTabWidget *tabs : tabWidgets) {
        tabsWithATab = tabsWithATab ? tabsWithATab : (tabs->count() > 0 ? tabs : nullptr);
    }
    QVERIFY(tabsWithATab);
    CommanderSettings::setValue(QStringLiteral("TabsShow"), QStringLiteral("full"));
    QVERIFY2(tabsWithATab->tabText(0).startsWith(QLatin1Char('/')), qPrintable(tabsWithATab->tabText(0)));
    CommanderSettings::remove(QStringLiteral("TabsShow"));

    // "Creating a new tab should open path".
    CommanderSettings::setValue(QStringLiteral("NewTab"), QStringLiteral("path"));
    CommanderSettings::setValue(QStringLiteral("NewTabOpenPath"), QStringLiteral("/usr"));
    const int tabsBefore = tabsWithATab->count();
    tabsWithATab->openNewActivatedTab();
    QCOMPARE(tabsWithATab->count(), tabsBefore + 1);
    QCOMPARE(tabsWithATab->currentTabPage()->activeViewContainer()->url().toLocalFile(), QStringLiteral("/usr"));
    CommanderSettings::remove(QStringLiteral("NewTab"));
    CommanderSettings::remove(QStringLiteral("NewTabOpenPath"));

    // A middle-click on a folder opens a tab behind, or in front when asked to.
    DolphinViewContainer *middleContainer = window.activeViewContainer();
    QVERIFY(middleContainer);
    DolphinTabWidget *activeTabs = nullptr;
    for (DolphinTabWidget *tabs : tabWidgets) {
        activeTabs = tabs->currentTabPage() && tabs->currentTabPage()->activeViewContainer() == middleContainer ? tabs : activeTabs;
    }
    QVERIFY(activeTabs);
    const int tabsNow = activeTabs->count();
    CommanderSettings::setValue(QStringLiteral("SwitchToNewTab"), false);
    Q_EMIT middleContainer->view()->tabRequested(QUrl::fromLocalFile(QStringLiteral("/etc")));
    QCOMPARE(activeTabs->count(), tabsNow + 1);
    QVERIFY(activeTabs->currentTabPage()->activeViewContainer()->url().toLocalFile() != QStringLiteral("/etc"));
    CommanderSettings::setValue(QStringLiteral("SwitchToNewTab"), true);
    Q_EMIT middleContainer->view()->tabRequested(QUrl::fromLocalFile(QStringLiteral("/etc")));
    QCOMPARE(activeTabs->count(), tabsNow + 2);
    QCOMPARE(activeTabs->currentTabPage()->activeViewContainer()->url().toLocalFile(), QStringLiteral("/etc"));
    CommanderSettings::remove(QStringLiteral("SwitchToNewTab"));

    // "Open paths from external source in": the current tab, or the tab that has the path already.
    CommanderSettings::setValue(QStringLiteral("OpenArgsPath"), QStringLiteral("current"));
    const int tabsAtStart = activeTabs->count() + 0;
    window.openDirectories(QList<QUrl>{QUrl::fromLocalFile(QStringLiteral("/var"))}, false);
    QCOMPARE(window.activeViewContainer()->url().toLocalFile(), QStringLiteral("/var"));
    CommanderSettings::setValue(QStringLiteral("OpenArgsPath"), QStringLiteral("existing"));
    const int tabsInAll = int(window.findChildren<DolphinTabPage *>().size());
    window.openDirectories(QList<QUrl>{QUrl::fromLocalFile(QStringLiteral("/var"))}, false);
    QCOMPARE(int(window.findChildren<DolphinTabPage *>().size()), tabsInAll);
    CommanderSettings::remove(QStringLiteral("OpenArgsPath"));
    Q_UNUSED(tabsAtStart)

    // "Notification level: errors only" keeps the other messages out of the list of notifications.
    DolphinViewContainer *container = window.activeViewContainer();
    QVERIFY(container);
    CommanderSettings::setValue(QStringLiteral("NotificationLevel"), QStringLiteral("errors"));
    const int notes = int(DolphinViewContainer::recentMessages().size());
    container->showMessage(QStringLiteral("just so you know"), KMessageWidget::Information);
    QCOMPARE(int(DolphinViewContainer::recentMessages().size()), notes);
    container->showMessage(QStringLiteral("it broke"), KMessageWidget::Error);
    QCOMPARE(int(DolphinViewContainer::recentMessages().size()), notes + 1);
    CommanderSettings::remove(QStringLiteral("NotificationLevel"));

    // File names are trimmed in the middle or at the end, and file extensions can be hidden.
    CommanderSettings::setValue(QStringLiteral("FileNameTrimming"), QStringLiteral("middle"));
    QCOMPARE(int(ContentDisplaySettings::elidingMode()), int(ContentDisplaySettings::ElidingMode::Middle));
    CommanderSettings::setValue(QStringLiteral("FileNameTrimming"), QStringLiteral("end"));
    QCOMPARE(int(ContentDisplaySettings::elidingMode()), int(ContentDisplaySettings::ElidingMode::Right));
    CommanderSettings::setValue(QStringLiteral("ShowFileExtension"), false);
    CommanderSettings::remove(QStringLiteral("ShowFileExtension"));

    // The Drives card can carry an alias, and the header's view buttons can be hidden.
    // The Drives card is "Drives", as OneCommander's; the "Root folder alias" names the first column pane: "This PC",
    // another alias, or the name of the machine.
    DrivesCard titled;
    QCOMPARE(titled.title(), QStringLiteral("Drives"));
    QCOMPARE(DrivesCard::columnTitle(), QStringLiteral("This PC"));
    CommanderSettings::setValue(QStringLiteral("ComputerNameCustom"), QStringLiteral("My computer"));
    QCOMPARE(DrivesCard::columnTitle(), QStringLiteral("My computer"));
    CommanderSettings::setValue(QStringLiteral("ComputerNameQuestion"), QStringLiteral("machine"));
    QCOMPARE(DrivesCard::columnTitle(), QSysInfo::machineHostName());
    CommanderSettings::remove(QStringLiteral("ComputerNameQuestion"));
    CommanderSettings::remove(QStringLiteral("ComputerNameCustom"));
    QCOMPARE(titled.title(), QStringLiteral("Drives"));
    auto *header = container->findChild<ViewHeader *>();
    QVERIFY(header);
    QToolButton *detailsButton = nullptr;
    for (QToolButton *button : header->findChildren<QToolButton *>()) {
        if (button->property("viewMode").isValid()) {
            detailsButton = button;
        }
    }
    QVERIFY(detailsButton);
    CommanderSettings::setValue(QStringLiteral("ShowFilesViewToolbar"), false);
    QVERIFY(detailsButton->isHidden());
    CommanderSettings::remove(QStringLiteral("ShowFilesViewToolbar"));
    QVERIFY(!detailsButton->isHidden());

    // "Override all folder icons with:" names the icon of every folder, and not of a file.
    const KFileItem folderItem(QUrl::fromLocalFile(QDir::tempPath()), QStringLiteral("inode/directory"), S_IFDIR);
    const KFileItem fileItem(QUrl::fromLocalFile(QDir::tempPath() + QStringLiteral("/nothing.zzzz")), QString(), KFileItem::Unknown);
    CommanderSettings::setValue(QStringLiteral("FolderIconOverride"), QStringLiteral("folder-red"));
    QCOMPARE(KFileItemModel::customIcon(folderItem), QStringLiteral("folder-red"));
    QVERIFY(KFileItemModel::customIcon(fileItem) != QStringLiteral("folder-red"));
    CommanderSettings::remove(QStringLiteral("FolderIconOverride"));
    QVERIFY(KFileItemModel::customIcon(folderItem) != QStringLiteral("folder-red"));

    // OneCommander's folders are blue: a plain folder gets the blue folder icon of the theme, a file does not.
    KFileItem plainFolder(QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir")), QStringLiteral("inode/directory"), S_IFDIR);
    plainFolder.determineMimeType();
    QVERIFY(plainFolder.iconName() == QStringLiteral("folder") || plainFolder.iconName() == QStringLiteral("inode-directory"));
    QCOMPARE(KFileItemModel::customIcon(plainFolder), QStringLiteral("folder-blue"));
    QVERIFY(KFileItemModel::customIcon(fileItem) != QStringLiteral("folder-blue"));
    CommanderSettings::setValue(QStringLiteral("BlueFolderIcons"), false);
    QVERIFY(KFileItemModel::customIcon(plainFolder).isEmpty());
    CommanderSettings::remove(QStringLiteral("BlueFolderIcons"));

    // "Check and notify when there is text on clipboard".
    CommanderSettings::setValue(QStringLiteral("ClipboardCheckText"), true);
    const int notesBeforeText = int(DolphinViewContainer::recentMessages().size());
    QApplication::clipboard()->setText(QStringLiteral("some text worth a file"));
    QTRY_VERIFY_WITH_TIMEOUT(int(DolphinViewContainer::recentMessages().size()) > notesBeforeText, 3000);
    QVERIFY(DolphinViewContainer::recentMessages().first().contains(QStringLiteral("Ctrl+V")));
    CommanderSettings::remove(QStringLiteral("ClipboardCheckText"));

    // A menu entry and its setting in the window are the same thing.
    QAction *age = window.actionCollection()->action(QStringLiteral("age_stripes"));
    QVERIFY(age);
    const bool ageWas = age->isChecked();
    CommanderSettings::setValue(QStringLiteral("AgeStripes"), !ageWas);
    QCOMPARE(age->isChecked(), !ageWas);
    CommanderSettings::setValue(QStringLiteral("AgeStripes"), ageWas);
    CommanderSettings::setValue(QStringLiteral("FileAge"), QStringLiteral("color"));
    QVERIFY(age->isChecked());
    CommanderSettings::setValue(QStringLiteral("FileAge"), QStringLiteral("none"));
    QVERIFY(!age->isChecked());
    CommanderSettings::remove(QStringLiteral("FileAge"));
    CommanderSettings::setValue(QStringLiteral("AgeStripes"), ageWas);

    // The space bar opens the preview when asked to, and selects otherwise.
    QAction *quickView = window.actionCollection()->action(QStringLiteral("quick_view"));
    QAction *selectionMode = window.actionCollection()->action(QStringLiteral("toggle_selection_mode"));
    CommanderSettings::setValue(QStringLiteral("PreviewShortcut"), true);
    QVERIFY(quickView->shortcuts().contains(QKeySequence(Qt::Key_Space)));
    QVERIFY(!selectionMode->shortcuts().contains(QKeySequence(Qt::Key_Space)));
    CommanderSettings::setValue(QStringLiteral("PreviewShortcut"), false);
    QVERIFY(!quickView->shortcuts().contains(QKeySequence(Qt::Key_Space)));
    QVERIFY(selectionMode->shortcuts().contains(QKeySequence(Qt::Key_Space)));
    CommanderSettings::remove(QStringLiteral("PreviewShortcut"));
}

void DolphinCommanderFeaturesTest::testFilesCanBeTreatedAsHidden()
{
    CommanderSettings::setValue(QStringLiteral("HiddenFilesPrefixList"), QStringLiteral("draft-, old_"));
    CommanderSettings::setValue(QStringLiteral("HiddenFilesList"), QStringLiteral("Thumbs.db"));
    CommanderSettings::setValue(QStringLiteral("HiddenFilesExtList"), QStringLiteral("bak,.log"));
    CommanderSettings::setValue(QStringLiteral("HideTemporary"), true);
    KFileItemModelFilter filter;
    filter.reloadHiddenRules();
    auto file = [](const QString &name) {
        return KFileItem(QUrl::fromLocalFile(QStringLiteral("/tmp/") + name), QString(), KFileItem::Unknown);
    };
    // The rules are for the time hidden files are not shown.
    filter.setHiddenRulesActive(false);
    QVERIFY(filter.matches(file(QStringLiteral("draft-1.txt"))));
    filter.setHiddenRulesActive(true);
    QVERIFY(!filter.matches(file(QStringLiteral("draft-1.txt"))));
    QVERIFY(!filter.matches(file(QStringLiteral("old_notes.txt"))));
    QVERIFY(!filter.matches(file(QStringLiteral("Thumbs.db"))));
    QVERIFY(!filter.matches(file(QStringLiteral("backup.BAK"))));
    QVERIFY(!filter.matches(file(QStringLiteral("run.log"))));
    QVERIFY(!filter.matches(file(QStringLiteral("work.tmp"))));
    QVERIFY(!filter.matches(file(QStringLiteral("~$report.docx"))));
    QVERIFY(filter.matches(file(QStringLiteral("report.docx"))));
    QVERIFY(filter.matches(file(QStringLiteral("thumbs.png"))));
    for (const QString &key :
         {QStringLiteral("HiddenFilesPrefixList"), QStringLiteral("HiddenFilesList"), QStringLiteral("HiddenFilesExtList"), QStringLiteral("HideTemporary")}) {
        CommanderSettings::remove(key);
    }
    filter.reloadHiddenRules();
    QVERIFY(filter.matches(file(QStringLiteral("draft-1.txt"))));
}

namespace
{
// roleText() is protected: this is a way in for the test.
class OpenInformant : public KFileItemListWidgetInformant
{
public:
    using KFileItemListWidgetInformant::roleText;
};
}

void DolphinCommanderFeaturesTest::testDatesAndSizesFollowTheirFormats()
{
    OpenInformant informant;
    // Local time, as the view shows it (the system time zone can be off by seconds from it where there is no /etc/localtime).
    const QDateTime when(QDate(2026, 11, 24), QTime(15, 7));
    SmallHash values;
    values.insert("modificationtime", qint64(when.toSecsSinceEpoch()));
    values.insert("size", qulonglong(5 * 1000 * 1000));

    const bool badges = KItemListWidget::badgesShown();
    const auto restoreBadges = qScopeGuard([badges]() {
        KItemListWidget::setBadgesShown(badges);
    });
    KItemListWidget::setBadgesShown(false);

    // OneCommander's date and time, until other formats are chosen.
    QCOMPARE(informant.roleText("modificationtime", values), QStringLiteral("2026-11-24 15:07"));
    CommanderSettings::setValue(QStringLiteral("TimeFormat"), QStringLiteral("12h"));
    QVERIFY(informant.roleText("modificationtime", values).startsWith(QStringLiteral("2026-11-24 3:07")));
    CommanderSettings::setValue(QStringLiteral("DateFormat"), QStringLiteral("system"));
    CommanderSettings::setValue(QStringLiteral("TimeFormat"), QStringLiteral("system"));
    QVERIFY(!informant.roleText("modificationtime", values).startsWith(QStringLiteral("2026-11-24")));
    CommanderSettings::remove(QStringLiteral("DateFormat"));
    CommanderSettings::remove(QStringLiteral("TimeFormat"));

    // With the badges on, the date keeps room in front of it for the age badge.
    KItemListWidget::setBadgesShown(true);
    QCOMPARE(informant.roleText("modificationtime", values), KStandardItemListWidget::ageBadgeRoom() + QStringLiteral("2026-11-24 15:07"));
    KItemListWidget::setBadgesShown(false);
    // OneCommander's short ages.
    QCOMPARE(KStandardItemListWidget::ageText(5 * 60), QStringLiteral("5'"));
    QCOMPARE(KStandardItemListWidget::ageText(3 * 3600), QStringLiteral("3h"));
    QCOMPARE(KStandardItemListWidget::ageText(43 * 86400), QStringLiteral("43d"));
    QCOMPARE(KStandardItemListWidget::ageText(76 * 86400), QStringLiteral("2M"));
    QCOMPARE(KStandardItemListWidget::ageText(800 * 86400), QStringLiteral("2y"));
    QCOMPARE(KStandardItemListWidget::ageColor(0), QColor::fromHsvF(0, 0.36, 0.965));
    QCOMPARE(KStandardItemListWidget::ageColor(400 * 86400), QColor(228, 217, 249));
    // A folder is [DIR] in the extension column.
    SmallHash folder;
    folder.insert("isDir", true);
    QCOMPARE(informant.roleText("extension", folder), QStringLiteral("[DIR]"));

    // Sizes in megabytes only, with the decimal or the old definition of a megabyte.
    CommanderSettings::setValue(QStringLiteral("SizeFormat"), QStringLiteral("mb"));
    QCOMPARE(informant.roleText("size", values), QLocale().toString(5.0, 'f', 2));
    CommanderSettings::setValue(QStringLiteral("UseOldDefinitionOfMegabyte"), true);
    QCOMPARE(informant.roleText("size", values), QLocale().toString(5000000.0 / (1024 * 1024), 'f', 2));
    CommanderSettings::remove(QStringLiteral("SizeFormat"));
    CommanderSettings::remove(QStringLiteral("UseOldDefinitionOfMegabyte"));
}

void DolphinCommanderFeaturesTest::testANewFolderStartsWithTheChosenViewAndSorting()
{
    // The settings are taken away again whatever happens, and each folder has properties of its own for this test.
    const bool globalProps = GeneralSettings::globalViewProps();
    GeneralSettings::setGlobalViewProps(false);
    const QStringList keys = {QStringLiteral("SortItemsBy"),
                              QStringLiteral("SortDirection"),
                              QStringLiteral("SortKeepFoldersOnTop"),
                              QStringLiteral("FilesViewDefault")};
    const auto cleanUp = qScopeGuard([&]() {
        for (const QString &key : keys) {
            CommanderSettings::remove(key);
        }
        GeneralSettings::setGlobalViewProps(globalProps);
    });
    CommanderSettings::setValue(QStringLiteral("SortItemsBy"), QStringLiteral("size"));
    CommanderSettings::setValue(QStringLiteral("SortDirection"), QStringLiteral("descending"));
    CommanderSettings::setValue(QStringLiteral("SortKeepFoldersOnTop"), false);
    CommanderSettings::setValue(QStringLiteral("FilesViewDefault"), QStringLiteral("compact"));
    {
        TestDir fresh;
        ViewProperties props(QUrl::fromLocalFile(fresh.path()));
        QCOMPARE(props.sortRole(), QByteArray("size"));
        QCOMPARE(int(props.sortOrder()), int(Qt::DescendingOrder));
        QVERIFY(!props.sortFoldersFirst());
        QCOMPARE(int(props.viewMode()), int(DolphinView::CompactView));
    }
    for (const QString &key : keys) {
        CommanderSettings::remove(key);
    }
    TestDir plain;
    ViewProperties unchanged(QUrl::fromLocalFile(plain.path()));
    QCOMPARE(unchanged.sortRole(), QByteArray("text"));
}

void DolphinCommanderFeaturesTest::testAFolderCanInheritItsParentsViewAndShowTheCreationDate()
{
    const bool globalProps = GeneralSettings::globalViewProps();
    GeneralSettings::setGlobalViewProps(false);
    const auto cleanUp = qScopeGuard([globalProps]() {
        CommanderSettings::remove(QStringLiteral("InheritFilesView"));
        CommanderSettings::remove(QStringLiteral("DateShown"));
        GeneralSettings::setGlobalViewProps(globalProps);
    });
    TestDir parent;
    parent.createDir("child");
    {
        ViewProperties props(QUrl::fromLocalFile(parent.path()));
        props.setViewMode(DolphinView::CompactView);
        props.save();
    }
    const QUrl child = QUrl::fromLocalFile(parent.path() + QStringLiteral("/child"));
    CommanderSettings::setValue(QStringLiteral("InheritFilesView"), false);
    QVERIFY(ViewProperties(child).viewMode() != DolphinView::CompactView);
    CommanderSettings::remove(QStringLiteral("InheritFilesView")); // on, as in OneCommander
    QCOMPARE(int(ViewProperties(child).viewMode()), int(DolphinView::CompactView));

    // The details view shows the date modified unless the date created is asked for.
    TestDir fresh;
    QVERIFY(ViewProperties(QUrl::fromLocalFile(fresh.path())).visibleRoles().contains("modificationtime"));
    CommanderSettings::setValue(QStringLiteral("DateShown"), QStringLiteral("created"));
    ViewProperties created(QUrl::fromLocalFile(fresh.path()));
    created.setViewMode(DolphinView::DetailsView);
    QVERIFY(created.visibleRoles().contains("creationtime"));
}

void DolphinCommanderFeaturesTest::testClickingOutsideARenameRenamesOrCancels()
{
    KItemListRoleEditor editor(nullptr);
    editor.setRole("text");
    editor.setPlainText(QStringLiteral("new name"));
    QSignalSpy finished(&editor, &KItemListRoleEditor::roleEditingFinished);
    QSignalSpy canceled(&editor, &KItemListRoleEditor::roleEditingCanceled);

    // By default (OneCommander's "Cancel rename") a click elsewhere cancels the rename.
    QFocusEvent out(QEvent::FocusOut, Qt::MouseFocusReason);
    QApplication::sendEvent(&editor, &out);
    QCOMPARE(finished.count(), 0);
    QCOMPARE(canceled.count(), 1);

    // With the setting "Rename" it finishes instead.
    CommanderSettings::setValue(QStringLiteral("RenameOnLostFocus"), QStringLiteral("rename"));
    QApplication::sendEvent(&editor, &out);
    CommanderSettings::remove(QStringLiteral("RenameOnLostFocus"));
    QCOMPARE(finished.count(), 1);
    QCOMPARE(canceled.count(), 1);
}

void DolphinCommanderFeaturesTest::testADropMovesOrCopiesByTheChosenBehavior()
{
    TestDir dir;
    dir.createFile("a.txt", "x");
    const QList<QUrl> sources = {QUrl::fromLocalFile(dir.path() + QStringLiteral("/a.txt"))};
    const QUrl sameDrive = QUrl::fromLocalFile(QDir::tempPath());
    const QUrl otherDrive = QUrl::fromLocalFile(QStringLiteral("/proc"));
    // Consistent, as the program has always done: always moving.
    QCOMPARE(int(DragAndDropHelper::defaultActionFor(sources, otherDrive)), int(Qt::MoveAction));
    // The Explorer way: moving on the same drive and copying to another.
    CommanderSettings::setValue(QStringLiteral("DragDropBehavior"), QStringLiteral("inconsistent"));
    const auto cleanUp = qScopeGuard([]() {
        CommanderSettings::remove(QStringLiteral("DragDropBehavior"));
    });
    QCOMPARE(int(DragAndDropHelper::defaultActionFor(sources, sameDrive)), int(Qt::MoveAction));
    QCOMPARE(int(DragAndDropHelper::defaultActionFor(sources, otherDrive)), int(Qt::CopyAction));
    QCOMPARE(int(DragAndDropHelper::defaultActionFor(sources, QUrl(QStringLiteral("smb://server/share")))), int(Qt::CopyAction));
}

void DolphinCommanderFeaturesTest::testALongNameIsCutShortAndKeepsItsExtension()
{
    KItemListRoleEditor editor(nullptr);
    editor.setRole("text");
    const QString longName = QString(60, QLatin1Char('a')) + QStringLiteral(".txt");
    editor.setPlainText(longName);
    QSignalSpy finished(&editor, &KItemListRoleEditor::roleEditingFinished);
    CommanderSettings::setValue(QStringLiteral("RenameOnLostFocus"), QStringLiteral("rename"));
    CommanderSettings::setValue(QStringLiteral("LimitFileNameLength"), false);
    auto finish = [&]() {
        QApplication::sendEvent(&editor, new QFocusEvent(QEvent::FocusOut, Qt::MouseFocusReason));
        return finished.takeLast().at(1).value<EditResult>().newName;
    };
    QCOMPARE(finish(), longName); // nothing changes until the limit is asked for
    CommanderSettings::setValue(QStringLiteral("LimitFileNameLength"), true);
    CommanderSettings::setValue(QStringLiteral("MaximumFilenameLength"), 20);
    const auto cleanUp = qScopeGuard([]() {
        CommanderSettings::remove(QStringLiteral("RenameOnLostFocus"));
        CommanderSettings::remove(QStringLiteral("LimitFileNameLength"));
        CommanderSettings::remove(QStringLiteral("MaximumFilenameLength"));
    });
    const QString shortened = finish();
    QCOMPARE(int(shortened.size()), 20);
    QVERIFY(shortened.endsWith(QStringLiteral(".txt")));
    editor.setPlainText(QStringLiteral("short.txt"));
    QCOMPARE(finish(), QStringLiteral("short.txt"));
}

void DolphinCommanderFeaturesTest::testOpeningItemsFollowsTheSetting()
{
    KItemListController *controller = m_container->view()->findChild<KItemListContainer *>()->controller();
    KFileItemModel *model = static_cast<KFileItemModel *>(controller->model());
    const int folder = model->index(QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir")));
    const int file = model->index(QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/file1.txt")));
    QVERIFY(folder >= 0 && file >= 0);
    const auto cleanUp = qScopeGuard([]() {
        CommanderSettings::remove(QStringLiteral("OpeningItems"));
    });

    CommanderSettings::setValue(QStringLiteral("OpeningItems"), QStringLiteral("double"));
    QVERIFY(!controller->singleClickActivationFor(folder));
    QVERIFY(!controller->singleClickActivationFor(file));
    CommanderSettings::setValue(QStringLiteral("OpeningItems"), QStringLiteral("folders"));
    QVERIFY(controller->singleClickActivationFor(folder));
    QVERIFY(!controller->singleClickActivationFor(file));
    CommanderSettings::setValue(QStringLiteral("OpeningItems"), QStringLiteral("all"));
    QVERIFY(controller->singleClickActivationFor(folder));
    QVERIFY(controller->singleClickActivationFor(file));
}

void DolphinCommanderFeaturesTest::testFolderSizesFollowTheSetting()
{
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openDirectories(QList<QUrl>{m_testDir->url()}, false);
    QTRY_VERIFY_WITH_TIMEOUT(window.activeViewContainer(), 5000);
    const auto before = ContentDisplaySettings::directorySizeMode();
    const auto cleanUp = qScopeGuard([before]() {
        CommanderSettings::remove(QStringLiteral("ShowFolderSize"));
        ContentDisplaySettings::setDirectorySizeMode(before);
        ContentDisplaySettings::self()->save();
    });
    CommanderSettings::setValue(QStringLiteral("ShowFolderSize"), true);
    QCOMPARE(int(ContentDisplaySettings::directorySizeMode()), int(ContentDisplaySettings::EnumDirectorySizeMode::ContentSize));
    CommanderSettings::setValue(QStringLiteral("ShowFolderSize"), false);
    QCOMPARE(int(ContentDisplaySettings::directorySizeMode()), int(ContentDisplaySettings::EnumDirectorySizeMode::None));
}

void DolphinCommanderFeaturesTest::testTheHeaderHasAMenuButton()
{
    // OneCommander has no menu bar: the pane's menu button calls the handler the main window sets.
    int calls = 0;
    ViewHeader::setMenuHandler([&calls](QWidget *) {
        ++calls;
    });
    auto *header = m_container->findChild<ViewHeader *>();
    QVERIFY(header);
    QToolButton *menuButton = nullptr;
    const auto buttons = header->findChildren<QToolButton *>();
    for (QToolButton *button : buttons) {
        if (button->toolTip() == QLatin1String("Menu")) {
            menuButton = button;
        }
    }
    QVERIFY(menuButton);
    menuButton->click();
    QCOMPARE(calls, 1);
    ViewHeader::setMenuHandler(nullptr);
}

void DolphinCommanderFeaturesTest::testDetailsIsTheDefaultViewMode()
{
    // A folder without view properties of its own opens in the details view.
    QCOMPARE(m_container->view()->viewMode(), DolphinView::DetailsView);
}

void DolphinCommanderFeaturesTest::testTheMillerColumnsWorkAsOneCommanders()
{
    m_testDir->createDir("empty");
    m_testDir->createFile("subdir/second.txt");
    // Made after the folder was read: read it again, so the listings that share its cache have them.
    m_container->view()->reload();
    QTRY_COMPARE(m_container->view()->itemsCount(), 4);
    m_container->setMillerColumnsShown(true);
    auto *strip = m_container->findChild<ColumnsStrip *>();
    QVERIFY(strip && strip->isVisibleTo(m_container));
    DolphinView *view = m_container->view();
    auto *viewModel = view->findChild<KItemListContainer *>()->controller()->model();

    // The controllers of the columns shown, and the column that lists a folder.
    const auto columnControllers = [strip]() {
        QList<KItemListController *> controllers;
        for (KItemListContainer *container : strip->findChildren<KItemListContainer *>()) {
            if (container->isVisibleTo(strip)) {
                controllers.prepend(container->controller());
            }
        }
        return controllers;
    };
    const auto columnOf = [&](const QUrl &folder) -> KItemListController * {
        for (KItemListController *controller : columnControllers()) {
            auto *model = static_cast<KFileItemModel *>(controller->model());
            if (model && model->directory().matches(folder, QUrl::StripTrailingSlash)) {
                return controller;
            }
        }
        return nullptr;
    };
    const auto pick = [](KItemListController *controller, const QUrl &url) {
        if (!controller) {
            return false;
        }
        const int index = static_cast<KFileItemModel *>(controller->model())->index(url);
        if (index >= 0) {
            Q_EMIT controller->itemActivated(index);
        }
        return index >= 0;
    };

    // Hidden, the columns come back with the button at the end of the header's row; shown, their own toggle hides them.
    auto *showColumns = m_container->findChild<QToolButton *>(QStringLiteral("headerMillerColumns"));
    QVERIFY(showColumns);
    QVERIFY(showColumns->isHidden());
    m_container->setMillerColumnsShown(false);
    QVERIFY(!showColumns->isHidden());
    showColumns->click();
    QVERIFY(strip->isVisibleTo(m_container));
    QVERIFY(showColumns->isHidden());

    // The first column is OneCommander's "This PC", with the drives.
    QTRY_VERIFY([strip]() {
        auto *drives = strip->findChild<DrivesCard *>(QStringLiteral("stripDrives"));
        return drives && !drives->mountPoints().isEmpty();
    }());

    // As OneCommander's column pane, the last column is the shown folder itself, listed with the list's own model.
    QTRY_VERIFY(std::any_of(columnControllers().cbegin(), columnControllers().cend(), [viewModel](KItemListController *controller) {
        return controller->model() == viewModel;
    }));
    QVERIFY(columnOf(KIO::upUrl(m_testDir->url())));

    // A folder clicked in a column opens.
    const QUrl subdir = QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir"));
    QTRY_VERIFY(pick(columnOf(m_testDir->url()), subdir));
    QTRY_COMPARE(view->url().adjusted(QUrl::StripTrailingSlash), subdir);
    QTRY_VERIFY(columnOf(subdir));

    // The column of a folder with nothing in it says so.
    const QUrl empty = QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/empty"));
    QTRY_VERIFY(pick(columnOf(m_testDir->url()), empty));
    QTRY_COMPARE(view->url().adjusted(QUrl::StripTrailingSlash), empty);
    QTRY_VERIFY([strip]() {
        for (QLabel *label : strip->findChildren<QLabel *>(QStringLiteral("columnEmptyLabel"))) {
            if (label->isVisibleTo(strip)) {
                return true;
            }
        }
        return false;
    }());
    QTRY_VERIFY(pick(columnOf(m_testDir->url()), subdir));
    QTRY_COMPARE(view->url().adjusted(QUrl::StripTrailingSlash), subdir);

    // A file clicked in the last column is selected in the list and not opened; the folder stays.
    const QUrl second = QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir/second.txt"));
    QTRY_VERIFY(pick(columnOf(subdir), second));
    QTRY_COMPARE(view->selectedItems().count(), 1);
    QCOMPARE(view->selectedItems().constFirst().url(), second);
    QCOMPARE(view->url().adjusted(QUrl::StripTrailingSlash), subdir);

    // A file clicked in an earlier column: the list goes to its folder and selects it.
    const QUrl file1 = QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/file1.txt"));
    QTRY_VERIFY(pick(columnOf(m_testDir->url()), file1));
    QTRY_COMPARE(view->url().adjusted(QUrl::StripTrailingSlash), m_testDir->url().adjusted(QUrl::StripTrailingSlash));
    QTRY_VERIFY(view->selectedItems().count() == 1 && view->selectedItems().constFirst().url() == file1);
}

void DolphinCommanderFeaturesTest::testTheColumnTitlesTakeThePlaceOfThePathBar()
{
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.resize(1300, 900);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openDirectories({m_testDir->url()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    DolphinViewContainer *container = window.activeViewContainer();
    QTRY_VERIFY(container->urlNavigator());
    QWidget *pathRow = container->urlNavigator()->parentWidget();

    // While the column pane shows, OneCommander has the titles of the columns where the path bar was, with its "≡".
    container->setMillerColumnsShown(true);
    QTRY_VERIFY(!pathRow->isVisible());
    auto *corner = container->findChild<QToolButton *>(QStringLiteral("stripPathMenuButton"));
    QVERIFY(corner && corner->isVisible() && corner->property("pathEditor").value<QObject *>());
    QCOMPARE(corner->mapTo(container, QPoint(0, 0)), container->findChild<ColumnsStrip *>()->pos());

    // Typing a location brings the path bar back for the time it takes.
    container->urlNavigator()->setUrlEditable(true);
    QTRY_VERIFY(pathRow->isVisible());
    container->urlNavigator()->setUrlEditable(false);
    QTRY_VERIFY(!pathRow->isVisible());

    // Without the column pane, the path bar.
    container->setMillerColumnsShown(false);
    QTRY_VERIFY(pathRow->isVisible());
    QVERIFY(!corner->isVisible());
}

void DolphinCommanderFeaturesTest::testMenuPaddingLiveSortAndHistorySettings()
{
    const auto cleanUp = qScopeGuard([]() {
        CommanderSettings::remove(QStringLiteral("ContextMenuItemPadding"));
        CommanderSettings::remove(QStringLiteral("LiveSort"));
        CommanderSettings::remove(QStringLiteral("RemoveDuplicatesFromTabsHistory"));
    });
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    // "Context Menu Item padding" puts room around the entries of every menu.
    CommanderSettings::setValue(QStringLiteral("ContextMenuItemPadding"), 10);
    QTRY_VERIFY(qApp->styleSheet().contains(QStringLiteral("QMenu::item { padding: 11px")));
    CommanderSettings::setValue(QStringLiteral("ContextMenuItemPadding"), 1);
    QTRY_VERIFY(!qApp->styleSheet().contains(QStringLiteral("QMenu::item { padding:")));

    // "Remove duplicates from tab's path history": a folder visited twice is in the "≡" menu once, or twice.
    window.openDirectories({m_testDir->url()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    DolphinViewContainer *container = window.activeViewContainer();
    const QUrl subdir = QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir"));
    for (const QUrl &url : {subdir, m_testDir->url(), subdir, m_testDir->url()}) {
        container->setUrl(url);
        QTRY_COMPARE(container->url().adjusted(QUrl::StripTrailingSlash), url.adjusted(QUrl::StripTrailingSlash));
    }
    auto *pathMenu = container->urlNavigator()->parentWidget()->findChild<QToolButton *>(QStringLiteral("pathMenuButton"));
    QVERIFY(pathMenu);
    auto *pathEditor = qobject_cast<QMenu *>(pathMenu->property("pathEditor").value<QObject *>());
    QVERIFY(pathEditor);
    const auto historyEntries = [pathEditor, &subdir]() {
        Q_EMIT pathEditor->aboutToShow();
        int count = 0;
        for (QFrame *card : pathEditor->findChildren<QFrame *>(QStringLiteral("pathEditorCard"))) {
            if (card->accessibleName() == QLatin1String("Tab's history")) {
                for (QPushButton *row : card->findChildren<QPushButton *>(QStringLiteral("pathEditorFolder"))) {
                    count += row->toolTip() == subdir.toLocalFile() ? 1 : 0;
                }
            }
        }
        return count;
    };
    QCOMPARE(historyEntries(), 2); // OneCommander keeps the duplicates
    CommanderSettings::setValue(QStringLiteral("RemoveDuplicatesFromTabsHistory"), true);
    QCOMPARE(historyEntries(), 1);

    // "After renaming or updating file: Keep file location in the list": a file that grows stays where it is in a
    // list sorted by size, instead of going down to its new place.
    TestDir dir;
    dir.createFile("a.bin", QByteArray(1, 'x'));
    dir.createFile("b.bin", QByteArray(2, 'x'));
    dir.createFile("c.bin", QByteArray(3, 'x'));
    container->setUrl(dir.url());
    QTRY_COMPARE(container->view()->itemsCount(), 3);
    container->view()->setSortRole("size");
    container->view()->setSortOrder(Qt::AscendingOrder);
    auto *model = static_cast<KFileItemModel *>(container->view()->findChild<KItemListContainer *>()->controller()->model());
    const QUrl a = QUrl::fromLocalFile(dir.path() + QStringLiteral("/a.bin"));
    QTRY_COMPARE(model->index(a), 0);
    const auto grow = [](const QUrl &url, int bytes) {
        QFile file(url.toLocalFile());
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Append));
        file.write(QByteArray(bytes, 'x'));
    };
    CommanderSettings::setValue(QStringLiteral("LiveSort"), QStringLiteral("keep"));
    grow(a, 100);
    QTRY_COMPARE_WITH_TIMEOUT(model->data(model->index(a)).value("size").toULongLong(), qulonglong(101), 8000);
    QTest::qWait(300); // UNAVOIDABLE: a resort would come with a timer of 100 ms after the change; nothing signals that none comes
    QCOMPARE(model->index(a), 0);
    // Sorting again (here by setting it to sort) puts it in its place.
    CommanderSettings::setValue(QStringLiteral("LiveSort"), QStringLiteral("sort"));
    grow(a, 10);
    QTRY_COMPARE_WITH_TIMEOUT(model->index(a), 2, 8000);
}

void DolphinCommanderFeaturesTest::testTheColumnPaneExpandsAndAligns()
{
    const auto cleanUp = qScopeGuard([]() {
        for (const char *key : {"ColumnAutoExpandStandardLayout",
                                "ColumnAdvancedDelay",
                                "ColumnAdvancedDuration",
                                "ColumnAlignStandardLayout",
                                "CreateNewColumnsWithoutAnimating",
                                "ColumnAdvancedExpandTriggerWidth"}) {
            CommanderSettings::remove(QString::fromLatin1(key));
        }
    });
    m_testDir->createDir("subdir/deeper/deepest");
    ColumnsStrip strip;
    strip.resize(520, 300);
    strip.show();
    QVERIFY(QTest::qWaitForWindowExposed(&strip));
    const QUrl deepest = QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir/deeper/deepest"));
    strip.setUrl(deepest);
    QTRY_VERIFY(strip.count() >= 3);

    // The columns that have no room are folded into narrow labels at the left.
    const auto foldedLabels = [&strip]() {
        QList<QWidget *> labels;
        for (QWidget *child : strip.findChildren<QWidget *>(Qt::FindDirectChildrenOnly)) {
            if (child->isVisible() && child->width() == 14) {
                labels << child;
            }
        }
        return labels;
    };
    QTRY_VERIFY(!foldedLabels().isEmpty());

    // "Expand Column when cursor enters it": off, nothing happens.
    QWidget *label = foldedLabels().constFirst();
    QEnterEvent enter(QPointF(5, 5), QPointF(5, 5), QPointF(5, 5));
    QCoreApplication::sendEvent(label, &enter);
    QTest::qWait(100); // UNAVOIDABLE: checks that nothing happens after a delay of 0
    QCOMPARE(strip.expandedColumn(), -1);

    // On, the folded column opens after the delay, with at least the trigger width, and folds again when the cursor leaves.
    CommanderSettings::setValue(QStringLiteral("ColumnAutoExpandStandardLayout"), true);
    CommanderSettings::setValue(QStringLiteral("ColumnAdvancedDelay"), 0);
    CommanderSettings::setValue(QStringLiteral("ColumnAdvancedDuration"), 0);
    CommanderSettings::setValue(QStringLiteral("ColumnAdvancedExpandTriggerWidth"), 120);
    const int labelsBefore = int(foldedLabels().size());
    QCoreApplication::sendEvent(label, &enter);
    QTRY_VERIFY(strip.expandedColumn() >= 0);
    QTRY_COMPARE(int(foldedLabels().size()), labelsBefore - 1);
    QEvent leave(QEvent::Leave);
    QCoreApplication::sendEvent(&strip, &leave);
    QTRY_COMPARE(strip.expandedColumn(), -1);
    QTRY_COMPARE(int(foldedLabels().size()), labelsBefore);

    // "Column Pane alignment in Standard Layout": the room the columns leave goes before them, or around them.
    strip.resize(2400, 300);
    strip.setUrl(QUrl::fromLocalFile(m_testDir->path()));
    QTRY_COMPARE(strip.contentsMargins().left(), 0);
    CommanderSettings::setValue(QStringLiteral("ColumnAlignStandardLayout"), QStringLiteral("right"));
    strip.resize(2401, 300);
    QTRY_VERIFY(strip.contentsMargins().left() > 300);
    const int rightMargin = strip.contentsMargins().left();
    CommanderSettings::setValue(QStringLiteral("ColumnAlignStandardLayout"), QStringLiteral("center"));
    strip.resize(2400, 300);
    QTRY_VERIFY(qAbs(strip.contentsMargins().left() - rightMargin / 2) <= 2);

    // New columns grow in over the duration, unless "Create New Columns without animating" (on, as OneCommander's).
    CommanderSettings::setValue(QStringLiteral("CreateNewColumnsWithoutAnimating"), false);
    CommanderSettings::setValue(QStringLiteral("ColumnAlignStandardLayout"), QStringLiteral("left"));
    CommanderSettings::setValue(QStringLiteral("ColumnAdvancedDuration"), 400);
    strip.setUrl(QUrl::fromLocalFile(m_testDir->path()));
    QTRY_COMPARE(strip.url(), QUrl::fromLocalFile(m_testDir->path()));
    QTest::qWait(500); // UNAVOIDABLE: lets an animation of the earlier change end
    const QUrl subdir = QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir"));
    strip.setUrl(subdir);
    const int columns = (strip.count() - 1) / 2;
    QVERIFY(strip.sizes().at(columns + columns - 1) < 150); // still growing
    QTRY_VERIFY(strip.sizes().at(columns + columns - 1) >= 150);
    CommanderSettings::setValue(QStringLiteral("CreateNewColumnsWithoutAnimating"), true);
    strip.setUrl(QUrl::fromLocalFile(m_testDir->path()));
    strip.setUrl(subdir);
    QVERIFY(strip.sizes().at(columns + columns - 1) >= 150); // at once
}

void DolphinCommanderFeaturesTest::testTheColumnsLayoutExpandsAndAligns()
{
    const auto cleanUp = qScopeGuard([]() {
        for (const char *key : {"ColumnAutoExpandColumnsLayout", "ColumnAdvancedDelay", "ColumnAdvancedExpandTriggerWidth", "ColumnAlignColumnsLayout"}) {
            CommanderSettings::remove(QString::fromLatin1(key));
        }
    });
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.resize(3000, 900);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openDirectories({m_testDir->url()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    QMetaObject::invokeMethod(&window, "setCommanderLayout", Qt::DirectConnection, Q_ARG(CommanderLayout, CommanderLayout::Columns));
    DolphinViewContainer *container = window.activeViewContainer();
    QTRY_VERIFY(qobject_cast<DolphinColumnsView *>(container->view()));
    auto *columnsView = qobject_cast<DolphinColumnsView *>(container->view());
    QTRY_VERIFY(columnsView->findChildren<DolphinColumnPane *>().size() >= 2);

    // "Column Pane alignment in Columns Layout": the room the few columns leave goes before them when right aligned.
    auto *splitter = columnsView->findChild<QSplitter *>();
    QVERIFY(splitter);
    // Right, as OneCommander's default: the room the few columns leave goes before them.
    QTRY_VERIFY(splitter->contentsMargins().left() > 0);
    CommanderSettings::setValue(QStringLiteral("ColumnAlignColumnsLayout"), QStringLiteral("left"));
    window.resize(3001, 900);
    QTRY_COMPARE(splitter->contentsMargins().left(), 0);

    // "Expand Column when cursor enters it (Columns layout)": a column narrower than the trigger width widens, and
    // goes back when the cursor leaves the columns.
    CommanderSettings::setValue(QStringLiteral("ColumnAutoExpandColumnsLayout"), true);
    CommanderSettings::setValue(QStringLiteral("ColumnAdvancedDelay"), 0);
    CommanderSettings::setValue(QStringLiteral("ColumnAdvancedExpandTriggerWidth"), 400);
    DolphinColumnPane *first = nullptr;
    QTRY_VERIFY([&]() {
        first = nullptr;
        for (DolphinColumnPane *pane : columnsView->findChildren<DolphinColumnPane *>()) {
            if (pane->isVisibleTo(columnsView) && pane->width() > 0 && !pane->isDetailed() && (!first || pane->x() < first->x())) {
                first = pane;
            }
        }
        return first != nullptr;
    }());
    const int widthBefore = first->width();
    QVERIFY(widthBefore < 400);
    QEnterEvent enter(QPointF(5, 5), QPointF(5, 5), QPointF(5, 5));
    QCoreApplication::sendEvent(first->container()->viewport(), &enter);
    QTRY_VERIFY(columnsView->expandedColumn() >= 0);
    QTRY_VERIFY(first->width() > widthBefore);
    QEvent leave(QEvent::Leave);
    QCoreApplication::sendEvent(columnsView, &leave);
    QTRY_COMPARE(columnsView->expandedColumn(), -1);
    QTRY_COMPARE(first->width(), widthBefore);
}

void DolphinCommanderFeaturesTest::testItemColoringFocusAndFolderThumbnails()
{
    const auto cleanUp = qScopeGuard([]() {
        for (const char *key : {"ItemBackgroundColorSource", "FocusedElementStyle", "FolderThumbnailStyle"}) {
            CommanderSettings::remove(QString::fromLatin1(key));
        }
    });
    // "Item coloring": a color tag tints the row, or not.
    QVERIFY(!KItemListWidget::colorTagBackgroundsShown()); // OneCommander's "None"
    CommanderSettings::setValue(QStringLiteral("ItemBackgroundColorSource"), QStringLiteral("none"));
    QVERIFY(!KItemListWidget::colorTagBackgroundsShown());
    CommanderSettings::setValue(QStringLiteral("ItemBackgroundColorSource"), QStringLiteral("tag"));
    QVERIFY(KItemListWidget::colorTagBackgroundsShown());

    // "Keyboard-focused element display style": "None" draws no frame for the current item.
    QVERIFY(KItemListWidget::focusFramesShown());
    CommanderSettings::setValue(QStringLiteral("FocusedElementStyle"), QStringLiteral("none"));
    QVERIFY(!KItemListWidget::focusFramesShown());
    CommanderSettings::setValue(QStringLiteral("FocusedElementStyle"), QStringLiteral("default"));
    QVERIFY(KItemListWidget::focusFramesShown());

    // "Folder thumbnail style": the folder icon leaves out the previews of folders, "Pictures from the folder" makes them.
    auto *itemView = qobject_cast<KFileItemListView *>(m_container->view()->findChild<KItemListContainer *>()->controller()->view());
    QVERIFY(itemView);
    m_container->view()->readSettings();
    QVERIFY(!itemView->enabledPlugins().contains(QStringLiteral("directorythumbnail")));
    CommanderSettings::setValue(QStringLiteral("FolderThumbnailStyle"), QStringLiteral("content"));
    m_container->view()->readSettings();
    QVERIFY(itemView->enabledPlugins().contains(QStringLiteral("directorythumbnail")));

    // "File name position in Grid view": under the picture, or right of it, in rows.
    const auto cleanGrid = qScopeGuard([]() {
        CommanderSettings::remove(QStringLiteral("GridViewFileNamePosition"));
    });
    m_container->setViewMode(DolphinView::IconsView);
    QTRY_COMPARE(itemView->itemLayout(), KFileItemListView::IconsLayout);
    CommanderSettings::setValue(QStringLiteral("GridViewFileNamePosition"), QStringLiteral("right"));
    m_container->view()->readSettings();
    QCOMPARE(itemView->itemLayout(), KFileItemListView::CompactLayout);
    QVERIFY(itemView->isCompactInRows());
    // Tiles: wider than high, side by side in a row.
    QTRY_VERIFY([itemView]() {
        int tiles = 0;
        for (QGraphicsItem *child : itemView->childItems()) {
            if (auto *widget = qobject_cast<KStandardItemListWidget *>(child->toGraphicsObject())) {
                if (widget->size().width() <= widget->size().height() || widget->pos().y() != 0) {
                    return false;
                }
                ++tiles;
            }
        }
        return tiles >= 2;
    }());
    CommanderSettings::setValue(QStringLiteral("GridViewFileNamePosition"), QStringLiteral("bottom"));
    m_container->view()->readSettings();
    QCOMPARE(itemView->itemLayout(), KFileItemListView::IconsLayout);
    // "Lines of text" and "Show text excerpts for these file types": the details pane shows the start of a text file.
    const auto cleanText = qScopeGuard([]() {
        CommanderSettings::remove(QStringLiteral("MetadataLineCount"));
        CommanderSettings::remove(QStringLiteral("MetadataExcerpts"));
    });
    m_testDir->createFile("readme.md", "# Title\n\nfirst line\nsecond line\n");
    m_testDir->createFile("data.csv", "a,b\n");
    const QString readme = m_testDir->path() + QStringLiteral("/readme.md");
    QCOMPARE(ItemDetailsPane::textExcerpt(readme, 2), QStringLiteral("# Title\nfirst line"));
    QVERIFY(ItemDetailsPane::textExcerpt(m_testDir->path() + QStringLiteral("/data.csv"), 2).isEmpty());
    CommanderSettings::setValue(QStringLiteral("MetadataExcerpts"), QStringLiteral("csv"));
    QCOMPARE(ItemDetailsPane::textExcerpt(m_testDir->path() + QStringLiteral("/data.csv"), 2), QStringLiteral("a,b"));
    ItemDetailsPane pane;
    KFileItem readmeItem(QUrl::fromLocalFile(readme));
    CommanderSettings::setValue(QStringLiteral("MetadataExcerpts"), QStringLiteral("md"));
    CommanderSettings::setValue(QStringLiteral("MetadataLineCount"), 1);
    pane.setContents(KFileItem(m_testDir->url()), 3, {readmeItem});
    QCOMPARE(pane.metadataText(), QStringLiteral("# Title"));
    CommanderSettings::setValue(QStringLiteral("MetadataLineCount"), 0);
    pane.setContents(KFileItem(m_testDir->url()), 3, {readmeItem});
    QVERIFY(pane.metadataText().isEmpty());

    // The compact view itself stays in columns.
    m_container->setViewMode(DolphinView::CompactView);
    QTRY_COMPARE(itemView->itemLayout(), KFileItemListView::CompactLayout);
    QVERIFY(!itemView->isCompactInRows());
}

void DolphinCommanderFeaturesTest::testTheLastOfOneCommandersSettings()
{
    const auto cleanUp = qScopeGuard([]() {
        for (const char *key : {"UseSingleNewItemButton", "ExtensionsExecutable", "UseHighResScrolling", "FolderIconsPack", "HotkeyVizor"}) {
            CommanderSettings::remove(QString::fromLatin1(key));
        }
    });
    // "Show a single New Item button instead of 3 buttons": on as in OneCommander, the "+"; off, New File, Folder and Note.
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openDirectories({m_testDir->url()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    auto *header = window.activeViewContainer()->findChild<ViewHeader *>();
    QVERIFY(header);
    auto *single = header->findChild<QToolButton *>(QStringLiteral("headerNew"));
    auto *newFolder = header->findChild<QToolButton *>(QStringLiteral("headerNewFolder"));
    QVERIFY(single && newFolder);
    QVERIFY(!single->isHidden() && newFolder->isHidden());
    CommanderSettings::setValue(QStringLiteral("UseSingleNewItemButton"), false);
    QVERIFY(single->isHidden() && !newFolder->isHidden());
    QVERIFY(!header->findChild<QToolButton *>(QStringLiteral("headerNewFile"))->isHidden());
    QVERIFY(!header->findChild<QToolButton *>(QStringLiteral("headerNewNote"))->isHidden());

    // "File types (executable)": a file can be dropped onto a program of these types only.
    m_testDir->createFile("tool.sh", "#!/bin/sh\n");
    m_testDir->createFile("tool.bin", "x");
    for (const char *name : {"/tool.sh", "/tool.bin"}) {
        QFile(m_testDir->path() + QString::fromLatin1(name)).setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
    }
    const KFileItem script(QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/tool.sh")));
    const KFileItem binary(QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/tool.bin")));
    QVERIFY(DragAndDropHelper::supportsDropping(script));
    QVERIFY(!DragAndDropHelper::supportsDropping(binary));
    CommanderSettings::setValue(QStringLiteral("ExtensionsExecutable"), QStringLiteral("bin"));
    QVERIFY(!DragAndDropHelper::supportsDropping(script));
    QVERIFY(DragAndDropHelper::supportsDropping(binary));
    CommanderSettings::setValue(QStringLiteral("ExtensionsExecutable"), QString());
    QVERIFY(DragAndDropHelper::supportsDropping(script) && DragAndDropHelper::supportsDropping(binary));

    // "Use high-resolution touchpad scrolling": a touchpad's pixel steps move the list by pixels, or not.
    QVERIFY(KItemListSmoothScroller::highResolutionScrolling());
    CommanderSettings::setValue(QStringLiteral("UseHighResScrolling"), false);
#ifndef Q_OS_MACOS
    QVERIFY(!KItemListSmoothScroller::highResolutionScrolling());
#endif
    CommanderSettings::setValue(QStringLiteral("UseHighResScrolling"), true);

    // "Folder icons pack": the folders' icon from an installed icon theme.
    const QString breezeFolder = KFileItemModel::iconFromPack(QStringLiteral("breeze"), QStringLiteral("folder"));
    if (!breezeFolder.isEmpty()) {
        QVERIFY(breezeFolder.contains(QStringLiteral("/icons/breeze/")));
        KFileItem folder(QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir")), QStringLiteral("inode/directory"), S_IFDIR);
        folder.determineMimeType();
        CommanderSettings::setValue(QStringLiteral("FolderIconsPack"), QStringLiteral("breeze"));
        QVERIFY(KFileItemModel::customIcon(folder).contains(QStringLiteral("/icons/breeze/")));
    }
    QVERIFY(KFileItemModel::iconFromPack(QStringLiteral("no-such-theme"), QStringLiteral("folder")).isEmpty());

    // "Show rename suggestions popup": casings, separators and the date, with the extension kept.
    const QStringList suggestions = KItemListRoleEditor::renameSuggestions(QStringLiteral("my_holiday photo.jpg"), QDate(2026, 12, 2));
    QVERIFY(suggestions.contains(QStringLiteral("My Holiday Photo.jpg")));
    QVERIFY(suggestions.contains(QStringLiteral("MY_HOLIDAY PHOTO.jpg")));
    QVERIFY(suggestions.contains(QStringLiteral("my-holiday-photo.jpg")));
    QVERIFY(suggestions.contains(QStringLiteral("2026-12-02 my_holiday photo.jpg")));
    QVERIFY(!suggestions.contains(QStringLiteral("my_holiday photo.jpg")));

    // "Use global hotkey Ctrl+` to show docked program window".
    QVERIFY(!DolphinMainWindow::dockWindowShortcuts().contains(QKeySequence(Qt::CTRL | Qt::Key_QuoteLeft)));
    CommanderSettings::setValue(QStringLiteral("HotkeyVizor"), true);
    QVERIFY(DolphinMainWindow::dockWindowShortcuts().contains(QKeySequence(Qt::CTRL | Qt::Key_QuoteLeft)));

    // "Register Win+E hotkey": Meta+E, the Windows key's counterpart, brings the window back.
    const auto cleanLinux = qScopeGuard([]() {
        CommanderSettings::remove(QStringLiteral("WinERegister"));
        CommanderSettings::remove(QStringLiteral("UseAcrylicWindow"));
    });
    QVERIFY(!DolphinMainWindow::bringBackShortcuts().contains(QKeySequence(Qt::META | Qt::Key_E)));
    CommanderSettings::setValue(QStringLiteral("WinERegister"), true);
    QVERIFY(DolphinMainWindow::bringBackShortcuts().contains(QKeySequence(Qt::META | Qt::Key_E)));

    // "Use Acrylic window": a window made with it is see-through (the blur behind it is the desktop's).
    QVERIFY(!window.testAttribute(Qt::WA_TranslucentBackground));
    CommanderSettings::setValue(QStringLiteral("UseAcrylicWindow"), true);
    QVERIFY(DolphinMainWindow::isGlassWindow());
    closer.start();
    DolphinMainWindow glass;
    closer.stop();
    QVERIFY(glass.testAttribute(Qt::WA_TranslucentBackground));
}

void DolphinCommanderFeaturesTest::testTheSettingsFoundInOneCommandersWindow()
{
    const auto cleanUp = qScopeGuard([]() {
        for (const char *key :
             {"ScrollbarStyle", "FocusedElementStyle", "GlobalHotkey", "CopyPathFormat", "KeepTabAlias", "UseNewPathEdit", "RecentDestinationsFlyout"}) {
            CommanderSettings::remove(QString::fromLatin1(key));
        }
        JobQueue::clearRecentDestinations();
    });
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openDirectories({m_testDir->url()}, false);
    QTRY_VERIFY(window.activeViewContainer());

    // "Language" opens the desktop's language window for the program.
    QVERIFY(window.actionCollection()->action(KStandardAction::name(KStandardAction::SwitchApplicationLanguage)));

    // "Scrollbar style": the desktop's scrollbars leave out the look's own rules.
    QMetaObject::invokeMethod(&window, "applyColorTheme", Qt::DirectConnection, Q_ARG(QString, QStringLiteral("dark")));
    QVERIFY(qApp->styleSheet().contains(QStringLiteral("QScrollBar")));
    CommanderSettings::setValue(QStringLiteral("ScrollbarStyle"), QStringLiteral("system"));
    QTRY_VERIFY(!qApp->styleSheet().contains(QStringLiteral("QScrollBar")));
    CommanderSettings::setValue(QStringLiteral("ScrollbarStyle"), QStringLiteral("flat"));
    QTRY_VERIFY(qApp->styleSheet().contains(QStringLiteral("QScrollBar")));
    QMetaObject::invokeMethod(&window, "applyColorTheme", Qt::DirectConnection, Q_ARG(QString, QStringLiteral("system")));

    // "Keyboard-focused element display style": a double line, a single one, dots, or none.
    QCOMPARE(KItemListWidget::focusFrameStyleShown(), QStringLiteral("default"));
    CommanderSettings::setValue(QStringLiteral("FocusedElementStyle"), QStringLiteral("dotted"));
    QCOMPARE(KItemListWidget::focusFrameStyleShown(), QStringLiteral("dotted"));
    QVERIFY(KItemListWidget::focusFramesShown());

    // "Global hotkey to open program".
    QVERIFY(DolphinMainWindow::bringBackShortcuts().contains(QKeySequence(Qt::META | Qt::ALT | Qt::Key_E)));
    CommanderSettings::setValue(QStringLiteral("GlobalHotkey"), QStringLiteral("Ctrl+Alt+O"));
    QCOMPARE(DolphinMainWindow::bringBackShortcuts().constFirst(), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_O));

    // "Copy path format".
    const QStringList paths = {QStringLiteral("/tmp/a b.txt")};
    QCOMPARE(DolphinMainWindow::formatCopiedPaths(paths), QStringLiteral("/tmp/a b.txt"));
    CommanderSettings::setValue(QStringLiteral("CopyPathFormat"), QStringLiteral("quoted"));
    QCOMPARE(DolphinMainWindow::formatCopiedPaths(paths), QStringLiteral("\"/tmp/a b.txt\""));
    CommanderSettings::setValue(QStringLiteral("CopyPathFormat"), QStringLiteral("escaped"));
    QCOMPARE(DolphinMainWindow::formatCopiedPaths(paths), QStringLiteral("/tmp/a\\ b.txt"));
    CommanderSettings::setValue(QStringLiteral("CopyPathFormat"), QStringLiteral("url"));
    QCOMPARE(DolphinMainWindow::formatCopiedPaths(paths), QStringLiteral("file:///tmp/a b.txt"));

    // "Keep tab alias on folder change": on, the alias stays; off, it goes with the folder.
    auto *tabs = window.findChild<DolphinTabWidget *>(QStringLiteral("tabWidget"));
    QVERIFY(tabs && tabs->currentTabPage());
    tabs->currentTabPage()->setCustomLabel(QStringLiteral("Work"));
    DolphinViewContainer *container = tabs->currentTabPage()->activeViewContainer();
    const QUrl subdir = QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir"));
    container->setUrl(subdir);
    QTRY_COMPARE(container->url().adjusted(QUrl::StripTrailingSlash), subdir);
    QCOMPARE(tabs->currentTabPage()->customLabel(), QStringLiteral("Work"));
    CommanderSettings::setValue(QStringLiteral("KeepTabAlias"), false);
    container->setUrl(m_testDir->url());
    QTRY_VERIFY(tabs->currentTabPage()->customLabel().isEmpty());

    // "Use new Path Edit dropdown": off, the "≡" makes the path editable.
    container->setMillerColumnsShown(false);
    QTRY_VERIFY(container->urlNavigator());
    auto *pathMenu = container->urlNavigator()->parentWidget()->findChild<QToolButton *>(QStringLiteral("pathMenuButton"));
    QVERIFY(pathMenu);
    CommanderSettings::setValue(QStringLiteral("UseNewPathEdit"), false);
    pathMenu->click();
    QTRY_VERIFY(container->urlNavigator()->isUrlEditable());
    container->urlNavigator()->setUrlEditable(false);

    // "Recent destinations": Clear forgets them, and the flyout shows them while files are dragged.
    JobQueue::rememberDestination(m_testDir->path());
    QVERIFY(!JobQueue::recentDestinations().isEmpty());
    JobQueue::clearRecentDestinations();
    QVERIFY(JobQueue::recentDestinations().isEmpty());
    JobQueue::rememberDestination(m_testDir->path());
    const auto flyoutShown = []() {
        for (QWidget *top : QApplication::topLevelWidgets()) {
            if (top->objectName() == QLatin1String("recentDestinationsFlyout") && top->isVisible()) {
                return true;
            }
        }
        return false;
    };
    const auto hook = KItemListController::dragHook();
    QVERIFY(hook);
    hook(true); // what a drag of items calls when it starts
    QTRY_VERIFY(flyoutShown());
    hook(false);
    QTRY_VERIFY(!flyoutShown());
    CommanderSettings::setValue(QStringLiteral("RecentDestinationsFlyout"), false);
    hook(true);
    QVERIFY(!flyoutShown());
    hook(false);
}

void DolphinCommanderFeaturesTest::testDraggingIsOneCommanders()
{
    // OneCommander's label on what is dragged: red for a move, green for a copy.
    QPixmap items(40, 40);
    items.fill(Qt::gray);
    const auto hasColor = [](const QPixmap &pixmap, const QColor &color) {
        const QImage image = pixmap.toImage();
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                if (image.pixelColor(x, y) == color) {
                    return true;
                }
            }
        }
        return false;
    };
    const QPixmap moving = KItemListController::dragLabelPixmap(items, Qt::MoveAction);
    const QPixmap copying = KItemListController::dragLabelPixmap(items, Qt::CopyAction);
    QVERIFY(moving.height() > items.height());
    // The one takes the place of the other when Ctrl changes during the drag, so they are the same size.
    QCOMPARE(moving.size(), copying.size());
    QVERIFY(hasColor(moving, QColor(207, 34, 46)) && !hasColor(moving, QColor(46, 160, 67)));
    QVERIFY(hasColor(copying, QColor(46, 160, 67)) && !hasColor(copying, QColor(207, 34, 46)));

    // A file dropped on a folder of the sidebar goes into it (moved, as a plain drag moves in OneCommander).
    TestDir dir;
    dir.createDir("target");
    dir.createFile("dragged.txt");
    const QUrl target = QUrl::fromLocalFile(dir.path() + QStringLiteral("/target"));
    const QUrl dragged = QUrl::fromLocalFile(dir.path() + QStringLiteral("/dragged.txt"));
    FolderCard card;
    card.setUrls({target});
    card.resize(card.sizeHint());
    card.show();
    QVERIFY(QTest::qWaitForWindowExposed(&card));
    QMimeData data;
    data.setUrls({dragged});
    const QPointF onTheFolder(40, card.height() - 12);
    QDragEnterEvent enter(onTheFolder.toPoint(), Qt::MoveAction | Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&card, &enter);
    QVERIFY(enter.isAccepted());
    QDragMoveEvent move(onTheFolder.toPoint(), Qt::MoveAction | Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&card, &move);
    QVERIFY(move.isAccepted());
    QDropEvent drop(onTheFolder, Qt::MoveAction | Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&card, &drop);
    QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(dir.path() + QStringLiteral("/target/dragged.txt")), 10000);
    QVERIFY(!QFile::exists(dragged.toLocalFile()));

    // The line under the mouse is lit up, as in OneCommander's sidebar, until the mouse leaves.
    const auto hover = [&card](const QPointF &pos) {
        QMouseEvent event(QEvent::MouseMove, pos, card.mapToGlobal(pos), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&card, &event);
    };
    QCOMPARE(card.hoveredIndex(), -1);
    hover(onTheFolder);
    QCOMPARE(card.hoveredIndex(), 0);
    hover(QPointF(40, 4));
    QCOMPARE(card.hoveredIndex(), -1);
    hover(onTheFolder);
    QCOMPARE(card.hoveredIndex(), 0);
    QEvent leave(QEvent::Leave);
    QCoreApplication::sendEvent(&card, &leave);
    QCOMPARE(card.hoveredIndex(), -1);

    // A file dropped on a folder in the column pane goes into that folder too.
    dir.createDir("other");
    dir.createFile("second.txt");
    ColumnsStrip strip;
    strip.resize(900, 300);
    strip.show();
    QVERIFY(QTest::qWaitForWindowExposed(&strip));
    strip.setUrl(dir.url());
    KItemListController *column = nullptr;
    const QUrl other = QUrl::fromLocalFile(dir.path() + QStringLiteral("/other"));
    QTRY_VERIFY([&]() {
        for (KItemListContainer *container : strip.findChildren<KItemListContainer *>()) {
            auto *model = static_cast<KFileItemModel *>(container->controller()->model());
            if (model && model->directory().matches(dir.url(), QUrl::StripTrailingSlash) && model->index(other) >= 0) {
                column = container->controller();
                return true;
            }
        }
        return false;
    }());
    QMimeData second;
    second.setUrls({QUrl::fromLocalFile(dir.path() + QStringLiteral("/second.txt"))});
    QGraphicsSceneDragDropEvent sceneDrop(QEvent::GraphicsSceneDrop);
    sceneDrop.setMimeData(&second);
    sceneDrop.setPossibleActions(Qt::MoveAction | Qt::CopyAction);
    sceneDrop.setDropAction(Qt::MoveAction);
    Q_EMIT column->itemDropEvent(static_cast<KFileItemModel *>(column->model())->index(other), &sceneDrop);
    QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(dir.path() + QStringLiteral("/other/second.txt")), 10000);
}

void DolphinCommanderFeaturesTest::testTheHeaderSwitchesToColumnsAndBack()
{
    // The header's buttons are OneCommander's file views. From the columns view (another view) the header
    // has to ask the container for the mode and then follow the view that replaced the one it had.
    auto *header = m_container->findChild<ViewHeader *>();
    QVERIFY(header);
    auto *defaultView = header->findChild<QToolButton *>(QStringLiteral("headerFileView-default"));
    auto *thumbs = header->findChild<QToolButton *>(QStringLiteral("headerFileView-thumbs-details"));
    auto *adaptive = header->findChild<QToolButton *>(QStringLiteral("headerFileView-adaptive"));
    auto *grid = header->findChild<QToolButton *>(QStringLiteral("headerFileView-thumbnail-grid"));
    QVERIFY(defaultView && thumbs && adaptive && grid);
    QCOMPARE(defaultView->toolTip(), QStringLiteral("Default"));
    QCOMPARE(thumbs->toolTip(), QStringLiteral("Thumbs+Details"));
    QCOMPARE(adaptive->toolTip(), QStringLiteral("Adaptive"));
    QCOMPARE(grid->toolTip(), QStringLiteral("ThumbnailGrid"));

    m_container->setViewMode(DolphinView::ColumnsView);
    QVERIFY(qobject_cast<DolphinColumnsView *>(m_container->view()));
    waitForViewReady(m_container);
    QTRY_VERIFY(!defaultView->isChecked() && !thumbs->isChecked() && !adaptive->isChecked() && !grid->isChecked());

    defaultView->click();
    QVERIFY(!qobject_cast<DolphinColumnsView *>(m_container->view()));
    QCOMPARE(m_container->view()->viewMode(), DolphinView::DetailsView);
    QVERIFY(!m_container->view()->previewsShown());
    QVERIFY(defaultView->isChecked());

    thumbs->click();
    QCOMPARE(m_container->view()->viewMode(), DolphinView::DetailsView);
    QVERIFY(m_container->view()->previewsShown());
    QVERIFY(thumbs->isChecked() && !defaultView->isChecked());
    adaptive->click();
    QVERIFY(adaptive->isChecked() && !thumbs->isChecked());
    grid->click();
    QCOMPARE(m_container->view()->viewMode(), DolphinView::IconsView);
    QVERIFY(grid->isChecked());
    defaultView->click();
    QVERIFY(defaultView->isChecked());

    // A switch that does not come from the header shows in it too.
    m_container->setViewMode(DolphinView::ColumnsView);
    QVERIFY(qobject_cast<DolphinColumnsView *>(m_container->view()));
    QTRY_VERIFY(!defaultView->isChecked());
    m_container->setViewMode(DolphinView::DetailsView);
}

void DolphinCommanderFeaturesTest::testTheMillerColumnsFollowASwappedView()
{
    m_container->setViewMode(DolphinView::ColumnsView);
    QVERIFY(qobject_cast<DolphinColumnsView *>(m_container->view()));
    m_container->setViewMode(DolphinView::DetailsView);
    waitForViewReady(m_container);

    auto *strip = m_container->findChild<ColumnsStrip *>();
    QVERIFY(strip);
    const QUrl subdir = QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir"));
    Q_EMIT strip->urlRequested(subdir);
    QTRY_COMPARE_WITH_TIMEOUT(m_container->view()->url().adjusted(QUrl::StripTrailingSlash), subdir, 5000);
    QTRY_COMPARE_WITH_TIMEOUT(strip->url().adjusted(QUrl::StripTrailingSlash), subdir, 5000);
}

void DolphinCommanderFeaturesTest::testTypingFiltersAndEscapeClosesTheFilter_data()
{
    QTest::addColumn<DolphinView::Mode>("mode");
    QTest::newRow("details") << DolphinView::DetailsView;
    QTest::newRow("columns") << DolphinView::ColumnsView;
}

void DolphinCommanderFeaturesTest::testTypingFiltersAndEscapeClosesTheFilter()
{
    QFETCH(DolphinView::Mode, mode);
    m_container->setViewMode(mode);
    waitForViewReady(m_container);
    QVERIFY(!m_container->isFilterBarVisible());

    m_container->activateWindow();
    m_container->view()->setFocus();
    QTRY_VERIFY(QApplication::focusWidget());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_F);
    QTRY_VERIFY_WITH_TIMEOUT(m_container->isFilterBarVisible(), 2000);
    QCOMPARE(m_container->view()->nameFilter(), QStringLiteral("f"));

    m_container->view()->setFocus();
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Escape);
    QTRY_VERIFY_WITH_TIMEOUT(!m_container->isFilterBarVisible(), 2000);
}

void DolphinCommanderFeaturesTest::testATabMovesToTheOtherSide()
{
    // The two sides of the window, each with its own tabs.
    QWidget window;
    auto *layout = new QHBoxLayout(&window);
    auto *leftNavigators = new DolphinNavigatorsWidgetAction(&window);
    auto *rightNavigators = new DolphinNavigatorsWidgetAction(&window);
    auto *left = new DolphinTabWidget(leftNavigators, &window);
    auto *right = new DolphinTabWidget(rightNavigators, &window);
    layout->addWidget(left);
    layout->addWidget(right);
    window.resize(1200, 600);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    const QUrl subdir = QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir"));
    left->openNewActivatedTab(m_testDir->url());
    left->openNewActivatedTab(subdir);
    right->openNewActivatedTab(m_testDir->url());
    QCOMPARE(left->count(), 2);
    QCOMPARE(right->count(), 1);
    DolphinTabPage *moved = left->tabPageAt(1);

    QVERIFY(QMetaObject::invokeMethod(left,
                                      "moveTabToOtherSide",
                                      Q_ARG(int, 1),
                                      Q_ARG(DolphinTabBar *, static_cast<DolphinTabBar *>(right->tabBar())),
                                      Q_ARG(int, -1)));

    QCOMPARE(left->count(), 1);
    QCOMPARE(right->count(), 2);
    // The page itself moves, with its folder, and is the current tab of the side it went to.
    QCOMPARE(right->tabPageAt(1), moved);
    QCOMPARE(right->currentIndex(), 1);
    QCOMPARE(moved->activeViewContainer()->url().adjusted(QUrl::StripTrailingSlash), subdir);

    // A change of folder in the moved tab is now reported by the side it is on.
    QSignalSpy leftUrlChanged(left, &DolphinTabWidget::urlChanged);
    QSignalSpy rightUrlChanged(right, &DolphinTabWidget::urlChanged);
    moved->activeViewContainer()->setUrl(m_testDir->url());
    QTRY_VERIFY_WITH_TIMEOUT(rightUrlChanged.count() > 0, 5000);
    QCOMPARE(leftUrlChanged.count(), 0);
}

void DolphinCommanderFeaturesTest::testRenamePatterns_data()
{
    QTest::addColumn<QString>("pattern");
    QTest::addColumn<QString>("name");
    QTest::addColumn<int>("counter");
    QTest::addColumn<QString>("expected");

    QTest::newRow("whole name") << "[F]" << "photo.final.jpg" << 1 << "photo.final.jpg";
    QTest::newRow("name and extension") << "[N]-x.[E]" << "photo.final.jpg" << 1 << "photo.final-x.jpg";
    QTest::newRow("no extension") << "[N]|[E]|" << "README" << 1 << "README||";
    QTest::newRow("dotfile has no extension") << "[N]" << ".bashrc" << 1 << ".bashrc";
    QTest::newRow("counter") << "pic[C].[E]" << "a.png" << 7 << "pic7.png";
    QTest::newRow("padded counter") << "pic[C3].[E]" << "a.png" << 7 << "pic007.png";
    QTest::newRow("date") << "[d]_[t]" << "a" << 1 << "2026-11-21_154500";
    QTest::newRow("unknown tokens stay") << "[X][" << "a" << 1 << "[X][";
}

void DolphinCommanderFeaturesTest::testRenamePatterns()
{
    QFETCH(QString, pattern);
    QFETCH(QString, name);
    QFETCH(int, counter);
    QFETCH(QString, expected);
    const QDateTime modified(QDate(2026, 11, 21), QTime(15, 45, 0));
    QCOMPARE(CommanderTools::expandRenamePattern(pattern, name, counter, modified), expected);
}

void DolphinCommanderFeaturesTest::testChecksums()
{
    TestDir dir;
    dir.createFile("f", "abc");
    const QString path = dir.path() + QStringLiteral("/f");
    QCOMPARE(CommanderTools::hashFile(path, QCryptographicHash::Md5), QStringLiteral("900150983cd24fb0d6963f7d28e17f72"));
    QCOMPARE(CommanderTools::hashFile(path, QCryptographicHash::Sha256), QStringLiteral("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
    QCOMPARE(CommanderTools::hashFile(dir.path() + QStringLiteral("/missing"), QCryptographicHash::Md5), QString());
    QVERIFY(CommanderTools::checksumsMatch(QStringLiteral("  900150983CD24FB0D6963F7D28E17F72\n"), QStringLiteral("900150983cd24fb0d6963f7d28e17f72")));
    QVERIFY(!CommanderTools::checksumsMatch(QString(), QString()));
    QVERIFY(!CommanderTools::checksumsMatch(QStringLiteral("aa"), QStringLiteral("ab")));
}

void DolphinCommanderFeaturesTest::testTheMainWindowHasTheOneCommanderActions()
{
    // A shortcut that two actions share makes KXmlGuiWindow ask the user about it at startup, which would hang here: close that dialog.
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    KActionCollection *actions = window.actionCollection();

    // Every favorite group has a card under the places, and a new group gets one.
    auto *favoritesPanel = window.findChild<FavoritesPanel *>(QStringLiteral("favoritesPanel"));
    auto *groupCards = window.findChild<QWidget *>(QStringLiteral("commanderGroupCards"));
    QVERIFY(favoritesPanel);
    QVERIFY(groupCards);
    const int cardsBefore = int(groupCards->findChildren<FolderCard *>().size());
    favoritesPanel->addGroup(QStringLiteral("Test group for cards"));
    QCOMPARE(int(groupCards->findChildren<FolderCard *>().size()), cardsBefore + 1);
    favoritesPanel->removeGroup(QStringLiteral("Test group for cards"));
    QCOMPARE(int(groupCards->findChildren<FolderCard *>().size()), cardsBefore);

    // The Drives card goes away with "Drives in Sidebar" and comes back with it.
    auto *card = window.findChild<DrivesCard *>();
    QVERIFY(card);
    QAction *drivesAction = actions->action(QStringLiteral("show_drives_card"));
    QVERIFY(drivesAction);
    const bool drivesWereOn = drivesAction->isChecked();
    drivesAction->setChecked(false);
    QVERIFY(card->isHidden());
    drivesAction->setChecked(true);
    QVERIFY(!card->isHidden());
    drivesAction->setChecked(drivesWereOn);

    QMultiHash<QKeySequence, QString> owners;
    for (QAction *action : actions->actions()) {
        for (const QKeySequence &key : action->shortcuts()) {
            owners.insert(key, action->objectName());
        }
    }
    QStringList ambiguous;
    for (const QKeySequence &key : owners.uniqueKeys()) {
        // Dolphin's own Del for "delete_shortcut" and "movetotrash" is not ours.
        if (owners.count(key) > 1 && key != QKeySequence(Qt::Key_Delete)) {
            ambiguous << key.toString() + QLatin1Char('=') + owners.values(key).join(QLatin1Char('+'));
        }
    }
    QVERIFY2(ambiguous.isEmpty(), qPrintable(ambiguous.join(QLatin1String("; "))));
    const QStringList names = {"select_by_pattern",
                               "deselect_by_pattern",
                               "mirror_to_other_side",
                               "swap_sides",
                               "sync_to_other_side",
                               "find_duplicates",
                               "color_label",
                               "new_note",
                               "new_todo",
                               "toggle_todo_done",
                               "scripts_menu",
                               "folder_sizes",
                               "convert_images",
                               "open_with_dialog",
                               "recent_notifications",
                               "age_stripes",
                               "commander_layouts",
                               "file_views",
                               "toggle_columns_view",
                               "folders_sorted_by_name",
                               "center_window",
                               "reload_theme",
                               "names_only",
                               "bring_window_back",
                               "keep_running_when_closed",
                               "hide_columns_when_narrow",
                               "item_scrolling",
                               "color_theme",
                               "show_notifications_panel",
                               "queue_jobs",
                               "paste_clipboard_as_file",
                               "new_tab_from_clipboard",
                               "run_with_arguments",
                               "open_link_target",
                               "browse_phone",
                               "scan_network",
                               "monitor_folder",
                               "copy_to_recent",
                               "move_to_recent",
                               "show_drives_card",
                               "paste_as_hard_links",
                               "regenerate_thumbnails",
                               "run_as_different_user",
                               "lock_column_resizing",
                               "show_details_pane",
                               "colored_badges",
                               "compact_rows",
                               "new_file_from_template",
                               "save_as_template",
                               "copy_path_as",
                               "copy_selected_path",
                               "paste_as_links",
                               "new_folder_dialog",
                               "close_other_tabs",
                               "dock_window",
                               "thin_scrollbars",
                               "auto_thumbs_details",
                               "make_default_file_manager",
                               "cycle_layout",
                               "add_to_favorites",
                               "show_favorites_panel",
                               "open_terminal_as_administrator",
                               "restart_as_administrator"};
    for (const QString &name : names) {
        QVERIFY2(actions->action(name), qPrintable(name));
    }
    const QList<QPair<QString, QKeySequence>> keys = {{"copy_to_inactive_split_view", QKeySequence(Qt::ALT | Qt::Key_C)},
                                                      {"move_to_inactive_split_view", QKeySequence(Qt::ALT | Qt::Key_M)},
                                                      {"show_places_panel", QKeySequence(Qt::ALT | Qt::Key_S)},
                                                      {"duplicate", QKeySequence(Qt::CTRL | Qt::Key_D)},
                                                      {"new_folder_dialog", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_N)},
                                                      {"focus_inactive_split_view", QKeySequence(Qt::ALT | Qt::Key_F)},
                                                      {"replace_location", QKeySequence(Qt::ALT | Qt::Key_D)},
                                                      {"lock_column_resizing", QKeySequence(Qt::Key_F8)},
                                                      {"open_terminal_as_administrator", QKeySequence(Qt::CTRL | Qt::Key_F10)},
                                                      {"restart_as_administrator", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F12)}};
    for (const auto &[name, key] : keys) {
        QAction *action = actions->action(name);
        QVERIFY2(action, qPrintable(name));
        QVERIFY2(action->shortcuts().contains(key), qPrintable(name + QStringLiteral(" lacks ") + key.toString()));
    }
}

void DolphinCommanderFeaturesTest::testADriveSaysHowFullItIs()
{
    const QString text = PlacesPanel::usageText(QStringLiteral("/"));
    QVERIFY(!text.isEmpty());
    QVERIFY2(text.contains(QRegularExpression(QStringLiteral("^\\d+% "))), qPrintable(text));
}

void DolphinCommanderFeaturesTest::testTheMainToolbarHasOneCommandersButtons()
{
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    // OneCommander's row of buttons in the lower left, in its order and with its tooltips.
    auto *bar = window.findChild<QWidget *>(QStringLiteral("commanderMainToolbar"));
    QVERIFY(bar);
    const auto buttons = bar->findChildren<QToolButton *>();
    QStringList tips;
    for (QToolButton *button : buttons) {
        if (!button->isHidden()) { // the Scripts button is shown only when asked for
            tips << button->toolTip();
        }
    }
    QCOMPARE(tips,
             QStringList({QStringLiteral("Program settings"),
                          QStringLiteral("About/Help"),
                          QStringLiteral("Window layout"),
                          QStringLiteral("Search files starting from currently opened folder"),
                          QStringLiteral("File Automator"),
                          QStringLiteral("Open new or saved window")}));
}

void DolphinCommanderFeaturesTest::testNewFilesComeFromTemplates()
{
    const QString templates = CommanderTools::templatesFolder();
    const QString mine = templates + QStringLiteral("/letter-test-template.txt");
    QFile::remove(mine);
    TestDir dir;
    dir.createFile("draft.txt", "Dear Sir");

    // A file becomes a template, under a free name when that name is taken.
    const QString saved = CommanderTools::saveAsTemplate(dir.path() + QStringLiteral("/draft.txt"));
    QVERIFY(!saved.isEmpty());
    QVERIFY(CommanderTools::templateNames().contains(QStringLiteral("draft.txt")));
    const QString second = CommanderTools::saveAsTemplate(dir.path() + QStringLiteral("/draft.txt"));
    QVERIFY(!second.isEmpty() && second != saved);

    // A new file is a copy of the template, and an existing name is not overwritten.
    const QString made = CommanderTools::createFromTemplate(saved, dir.path(), QStringLiteral("letter.txt"));
    QCOMPARE(made, dir.path() + QStringLiteral("/letter.txt"));
    QFile file(made);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), QByteArray("Dear Sir"));
    QVERIFY(CommanderTools::createFromTemplate(saved, dir.path(), QStringLiteral("letter.txt")).isEmpty());
    QVERIFY(CommanderTools::createFromTemplate(saved, dir.path(), QString()).isEmpty());

    // The window lists the templates and names the file after the one that is chosen.
    NewFromTemplateDialog dialog(nullptr);
    auto *list = dialog.findChild<QListWidget *>(QStringLiteral("templateList"));
    QVERIFY(list);
    bool found = false;
    for (int i = 0; i < list->count(); ++i) {
        if (list->item(i)->text() == QLatin1String("draft.txt")) {
            list->setCurrentRow(i);
            found = true;
        }
    }
    QVERIFY(found);
    QCOMPARE(dialog.fileName(), QStringLiteral("draft.txt"));
    QCOMPARE(dialog.selectedTemplate(), saved);

    QFile::remove(saved);
    QFile::remove(second);
}

void DolphinCommanderFeaturesTest::testTheSmallStatusBarKeepsClearOfThePreview()
{
    // Dolphin keeps the small status bar left of the scroll bar of the last column. The preview of
    // the selected file is to the right of the columns, so the bar has to keep clear of it as well.
    const bool showedPreview = ColumnsModeSettings::self()->showPreview();
    const auto statusBarMode = GeneralSettings::showStatusBar();
    ColumnsModeSettings::self()->setShowPreview(true);
    GeneralSettings::setShowStatusBar(GeneralSettings::EnumShowStatusBar::Small);

    TestDir dir;
    dir.createFile(QStringLiteral("notes.txt"), "Some notes");
    DolphinViewContainer container(dir.url(), nullptr);
    container.resize(900, 500);
    container.show();
    QVERIFY(QTest::qWaitForWindowExposed(&container));
    container.setViewMode(DolphinView::ColumnsView);
    QTRY_COMPARE(container.view()->itemsCount(), 1);

    auto *preview = container.findChild<FilePreviewWidget *>();
    QVERIFY(preview);
    // As a click on the file does.
    // The view keeps a list of its own that the columns replace; the column is the one shown.
    KItemListContainer *column = nullptr;
    for (KItemListContainer *list : container.view()->findChildren<KItemListContainer *>()) {
        if (list->isVisible()) {
            column = list;
        }
    }
    QVERIFY(column);
    KItemListSelectionManager *selection = column->controller()->selectionManager();
    selection->setCurrentItem(0);
    selection->clearSelection();
    selection->setSelected(0, 1, KItemListSelectionManager::Select);
    QTRY_VERIFY(preview->isVisible());

    auto *statusBar = container.findChild<DolphinStatusBar *>();
    QVERIFY(statusBar);
    QTRY_VERIFY(statusBar->isVisible());
    const int previewLeft = preview->mapTo(&container, QPoint(0, 0)).x();
    QTRY_VERIFY2(statusBar->geometry().right() < previewLeft,
                 qPrintable(QStringLiteral("status bar ends at %1, preview starts at %2").arg(statusBar->geometry().right()).arg(previewLeft)));

    ColumnsModeSettings::self()->setShowPreview(showedPreview);
    GeneralSettings::setShowStatusBar(statusBarMode);
}

void DolphinCommanderFeaturesTest::testThePreviewScalesSmoothlyOrPixelated()
{
    FilePreviewWidget widget;
    QVERIFY(widget.smoothScaling()); // smooth is the default, as in OneCommander
    widget.setSmoothScaling(false);
    QVERIFY(!widget.smoothScaling());
}

void DolphinCommanderFeaturesTest::testThePreviewGuessesHowToShowAPicture()
{
    using Mode = FilePreviewWidget::ImageMode;
    const QSize room(800, 600);
    QCOMPARE(FilePreviewWidget::bestModeFor(QSize(64, 64), room), Mode::ActualSize); // an icon fits: its own size
    QCOMPARE(FilePreviewWidget::bestModeFor(QSize(4000, 3000), room), Mode::Fit); // a photo
    QCOMPARE(FilePreviewWidget::bestModeFor(QSize(8000, 1000), room), Mode::FillWidth); // a panorama
    QCOMPARE(FilePreviewWidget::bestModeFor(QSize(900, 6000), room), Mode::FillWidth); // a long screenshot
    QCOMPARE(FilePreviewWidget::bestModeFor(QSize(), room), Mode::Fit);

    // The window of the quick view takes the guess and its buttons show it.
    TestDir dir;
    QImage small(32, 32, QImage::Format_RGB32);
    small.fill(Qt::red);
    QVERIFY(small.save(dir.path() + QStringLiteral("/icon.png")));
    QuickViewDialog quick(nullptr);
    quick.show(KFileItem(QUrl::fromLocalFile(dir.path() + QStringLiteral("/icon.png"))));
    auto *modes = quick.findChild<QWidget *>(QStringLiteral("imageModes"));
    QVERIFY(modes);
    const auto buttons = modes->findChildren<QPushButton *>();
    QCOMPARE(buttons.size(), 3);
    QTRY_VERIFY_WITH_TIMEOUT(buttons.at(2)->isChecked(), 3000); // Actual Size
    QVERIFY(quick.findChild<QCheckBox *>(QStringLiteral("autoplay")));
}

void DolphinCommanderFeaturesTest::testFilesDroppedOnAFavoriteAreMovedIntoIt()
{
    KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("CommanderFavorites")).deleteGroup();
    TestDir dir;
    dir.createDir("target");
    dir.createFile("moved.txt", "m");
    dir.createFile("copied.txt", "c");
    FavoritesPanel panel;
    panel.resize(300, 300);
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    panel.addFavorite(QUrl::fromLocalFile(dir.path() + QStringLiteral("/target")), QStringLiteral("Work"));
    QTreeWidgetItem *favorite = panel.topLevelItem(0)->child(0);
    const QPoint where = panel.visualItemRect(favorite).center();

    const auto drop = [&](const QString &file, Qt::KeyboardModifiers modifiers, Qt::DropAction action) {
        QMimeData mime;
        mime.setUrls({QUrl::fromLocalFile(dir.path() + QLatin1Char('/') + file)});
        QDragEnterEvent enter(where, action, &mime, Qt::LeftButton, modifiers);
        QApplication::sendEvent(panel.viewport(), &enter);
        QDragMoveEvent move(where, action, &mime, Qt::LeftButton, modifiers);
        QApplication::sendEvent(panel.viewport(), &move);
        QDropEvent event(where, action, &mime, Qt::LeftButton, modifiers);
        QApplication::sendEvent(panel.viewport(), &event);
    };
    drop(QStringLiteral("moved.txt"), Qt::NoModifier, Qt::MoveAction);
    QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(dir.path() + QStringLiteral("/target/moved.txt")), 5000);
    QVERIFY(!QFile::exists(dir.path() + QStringLiteral("/moved.txt")));
    drop(QStringLiteral("copied.txt"), Qt::ControlModifier, Qt::CopyAction);
    QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(dir.path() + QStringLiteral("/target/copied.txt")), 5000);
    QVERIFY(QFile::exists(dir.path() + QStringLiteral("/copied.txt")));
    // No new favorite was made by the drops.
    QCOMPARE(panel.favorites(QStringLiteral("Work")).size(), 1);
    KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("CommanderFavorites")).deleteGroup();
}

void DolphinCommanderFeaturesTest::testTheFavoritesPanelKeepsAHistoryAndAliases()
{
    KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("CommanderFavorites")).deleteGroup();
    KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("CommanderFavoriteAliases")).deleteGroup();
    const QUrl a = QUrl::fromLocalFile(QStringLiteral("/tmp/a"));
    const QUrl b = QUrl::fromLocalFile(QStringLiteral("/tmp/b"));
    {
        FavoritesPanel panel;
        panel.addHistory(a);
        panel.addHistory(b);
        panel.addHistory(a); // an old one goes to the top, once
        QCOMPARE(panel.history(), QList<QUrl>({a, b}));
        QVERIFY(panel.groups().isEmpty()); // the history is not a group of favorites
        for (int i = 0; i < 30; ++i) {
            panel.addHistory(QUrl::fromLocalFile(QStringLiteral("/tmp/many%1").arg(i)));
        }
        QCOMPARE(panel.history().size(), 8);
        QCOMPARE(panel.history().first(), QUrl::fromLocalFile(QStringLiteral("/tmp/many29")));

        panel.addFavorite(a, QStringLiteral("Work"));
        panel.setAlias(a, QStringLiteral("Alpha"));
        QCOMPARE(panel.aliasOf(a), QStringLiteral("Alpha"));
        QCOMPARE(panel.topLevelItem(0)->child(0)->text(0), QStringLiteral("Alpha"));
    }
    {
        // What was kept comes back, and a group made later goes in front of the history.
        FavoritesPanel panel;
        QCOMPARE(panel.history().size(), 8);
        QCOMPARE(panel.topLevelItem(0)->child(0)->text(0), QStringLiteral("Alpha"));
        panel.addGroup(QStringLiteral("Home"));
        QCOMPARE(panel.groups(), QStringList({QStringLiteral("Work"), QStringLiteral("Home")}));
        panel.setAlias(a, QString());
        QCOMPARE(panel.topLevelItem(0)->child(0)->text(0), QStringLiteral("a"));
        panel.clearHistory();
        QVERIFY(panel.history().isEmpty());
    }
    KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("CommanderFavorites")).deleteGroup();
    KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("CommanderFavoriteAliases")).deleteGroup();
}

void DolphinCommanderFeaturesTest::testAFolderOfPicturesIsShownWithThumbnails()
{
    QVERIFY(!DolphinViewContainer::areMostlyPictures({QStringLiteral("a.jpg"), QStringLiteral("b.png")}));
    QVERIFY(DolphinViewContainer::areMostlyPictures(
        {QStringLiteral("a.jpg"), QStringLiteral("b.png"), QStringLiteral("c.txt"), QStringLiteral("d.JPG"), QStringLiteral("e.webp")}));
    QVERIFY(!DolphinViewContainer::areMostlyPictures({QStringLiteral("a.jpg"), QStringLiteral("b.txt"), QStringLiteral("c.txt"), QStringLiteral("d.odt")}));

    // A folder of pictures that has no style of its own gets larger rows with previews, and without the setting nothing changes.
    TestDir pictures;
    QImage image(8, 8, QImage::Format_RGB32);
    image.fill(Qt::blue);
    for (const char *name : {"1.png", "2.png", "3.png", "4.png"}) {
        QVERIFY(image.save(pictures.path() + QLatin1Char('/') + QLatin1String(name)));
    }
    DolphinViewContainer::setAutoThumbsDetails(false);
    int plainZoom = 0;
    {
        DolphinViewContainer plain(pictures.url(), nullptr);
        plain.show();
        waitForViewReady(&plain);
        QTest::qWait(500); // UNAVOIDABLE: the folder is read and the view reacts after that; no signal is left to wait for
        plainZoom = plain.view()->zoomLevel();
    }
    QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/view_properties")).removeRecursively();
    DolphinViewContainer::setAutoThumbsDetails(true);
    DolphinViewContainer container(pictures.url(), nullptr);
    container.show();
    waitForViewReady(&container);
    QTRY_VERIFY_WITH_TIMEOUT(container.view()->zoomLevel() > plainZoom, 5000);
    QVERIFY(container.view()->previewsShown());
    DolphinViewContainer::setAutoThumbsDetails(false);
}

void DolphinCommanderFeaturesTest::testTheWindowDocksIntoTheLowerHalfOfTheScreen()
{
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.resize(500, 300);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QScreen *screen = QGuiApplication::primaryScreen();
    QVERIFY(screen);
    const QRect area = screen->availableGeometry();
    QMetaObject::invokeMethod(&window, "dockToBottomHalf", Qt::DirectConnection);
    // As wide as the screen, in its lower half.
    QTRY_VERIFY2(qAbs(window.frameGeometry().width() - area.width()) <= 2, qPrintable(QString::number(window.frameGeometry().width())));
    QVERIFY2(qAbs(window.frameGeometry().top() - (area.top() + area.height() / 2)) <= 2, qPrintable(QString::number(window.frameGeometry().top())));
    QVERIFY2(qAbs(window.frameGeometry().height() - area.height() / 2) <= 2, qPrintable(QString::number(window.frameGeometry().height())));
}

void DolphinCommanderFeaturesTest::testStaleTabsAreThoseNotShownForADay()
{
    DolphinTabBar bar(nullptr);
    for (int i = 0; i < 4; ++i) {
        bar.addTab(QStringLiteral("tab %1").arg(i));
    }
    const QDateTime now = QDateTime::currentDateTime();
    bar.setCurrentIndex(3);
    // Nothing is stale at the start; a tab not shown for two days is, unless it is the current one.
    QVERIFY(bar.staleTabs(now).isEmpty());
    bar.setLastShown(0, now.addDays(-2));
    bar.setLastShown(1, now.addSecs(-3600));
    bar.setLastShown(3, now.addDays(-5));
    QCOMPARE(bar.staleTabs(now), QList<int>({0}));
    bar.setCurrentIndex(0);
    QCOMPARE(bar.staleTabs(now), QList<int>({3}));
}

void DolphinCommanderFeaturesTest::testAWebAddressBecomesALinkFile()
{
    QVERIFY(CommanderTools::webLinkIn(QStringLiteral("not a link")).isEmpty());
    QVERIFY(CommanderTools::webLinkIn(QStringLiteral("/home/me/file")).isEmpty());
    QVERIFY(CommanderTools::webLinkIn(QStringLiteral("two words https://a.org")).isEmpty());
    const QUrl web = CommanderTools::webLinkIn(QStringLiteral("  https://www.example.org/a/b?c=1  "));
    QCOMPARE(web, QUrl(QStringLiteral("https://www.example.org/a/b?c=1")));

    TestDir dir;
    const QString path = CommanderTools::saveLinkAsFile(web, dir.path());
    QCOMPARE(path, dir.path() + QStringLiteral("/www.example.org.desktop"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray content = file.readAll();
    QVERIFY(content.contains("Type=Link"));
    QVERIFY(content.contains("URL=https://www.example.org/a/b?c=1"));
    // A second link to the same site gets a name of its own.
    QVERIFY(CommanderTools::saveLinkAsFile(web, dir.path()) != path);
}

void DolphinCommanderFeaturesTest::testPathsAreCopiedInTheChosenFormat()
{
    const QString path = QStringLiteral("/home/me/My Files/a&b.txt");
    QCOMPARE(CommanderTools::formattedPath(path, CommanderTools::PathFormat::Plain), path);
    QCOMPARE(CommanderTools::formattedPath(path, CommanderTools::PathFormat::Quoted), QStringLiteral("\"/home/me/My Files/a&b.txt\""));
    QCOMPARE(CommanderTools::formattedPath(path, CommanderTools::PathFormat::ShellEscaped), QStringLiteral("/home/me/My\\ Files/a\\&b.txt"));
    QCOMPARE(CommanderTools::formattedPath(path, CommanderTools::PathFormat::FileUrl), QStringLiteral("file:///home/me/My%20Files/a&b.txt"));
}

void DolphinCommanderFeaturesTest::testTheNewFolderWindowHasThreeWays()
{
    {
        NewFolderDialog dialog(true, nullptr);
        dialog.show();
        dialog.setFolderName(QStringLiteral("Photos"));
        QTest::keyClick(&dialog, Qt::Key_Return, Qt::ControlModifier);
        QCOMPARE(dialog.result(), NewFolderDialog::Result::CreateAndOpen);
        QCOMPARE(dialog.folderName(), QStringLiteral("Photos"));
    }
    {
        NewFolderDialog dialog(true, nullptr);
        dialog.show();
        dialog.setFolderName(QStringLiteral("Archive"));
        QTest::keyClick(&dialog, Qt::Key_Return, Qt::ShiftModifier);
        QCOMPARE(dialog.result(), NewFolderDialog::Result::CreateAndMoveSelected);
    }
    {
        // With nothing selected there is nothing to move: Shift+Enter makes the folder only.
        NewFolderDialog dialog(false, nullptr);
        dialog.show();
        dialog.setFolderName(QStringLiteral("Empty"));
        QTest::keyClick(&dialog, Qt::Key_Return, Qt::ShiftModifier);
        QCOMPARE(dialog.result(), NewFolderDialog::Result::Create);
    }
}

void DolphinCommanderFeaturesTest::testPastingTextMakesAFile()
{
    int calls = 0;
    DolphinView::setPasteNonFilesHandler([&calls]() {
        ++calls;
    });
    QApplication::clipboard()->setText(QStringLiteral("some text"));
    m_container->view()->paste();
    QCOMPARE(calls, 1);

    // Files on the clipboard are pasted as before.
    auto *mime = new QMimeData;
    mime->setUrls({QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/file1.txt"))});
    QApplication::clipboard()->setMimeData(mime);
    m_container->view()->paste();
    QCOMPARE(calls, 1);
    DolphinView::setPasteNonFilesHandler(nullptr);
}

void DolphinCommanderFeaturesTest::testRenamingSeveralFilesOpensTheBatchRename()
{
    int calls = 0;
    DolphinView::setMultiRenameHandler([&calls]() {
        ++calls;
    });
    m_container->view()->selectItems(QRegularExpression(QStringLiteral("^file")), true);
    QTRY_COMPARE_WITH_TIMEOUT(m_container->view()->selectedItemsCount(), 2, 3000);
    m_container->view()->renameSelectedItems();
    QCOMPARE(calls, 1);
    DolphinView::setMultiRenameHandler(nullptr);
}

void DolphinCommanderFeaturesTest::testTheFileAutomatorNamesFilesAsOneCommanders()
{
    using namespace FileAutomator;
    const QDateTime modified(QDate(2026, 3, 4), QTime(5, 6, 7));
    const auto rule = [](RuleType type, const QString &pattern, const QString &replacement = QString(), bool caseSensitive = false) {
        Rule r;
        r.type = type;
        r.pattern = pattern;
        r.replacement = replacement;
        r.caseSensitive = caseSensitive;
        return r;
    };
    Job job;
    // "~" is the name so far, "*" the original one, and a run of "#" the number, as wide as the run.
    job.rules = {rule(RuleType::Simple, QStringLiteral("~ (##)"))};
    QCOMPARE(newName(QStringLiteral("photo.jpg"), false, job, 0, modified), QStringLiteral("photo (01).jpg"));
    QCOMPARE(newName(QStringLiteral("photo.jpg"), false, job, 11, modified), QStringLiteral("photo (12).jpg"));
    job.options.numberStart = 0;
    QCOMPARE(newName(QStringLiteral("photo.jpg"), false, job, 0, modified), QStringLiteral("photo (00).jpg"));
    job.options.numbering = false;
    QCOMPARE(newName(QStringLiteral("photo.jpg"), false, job, 0, modified), QStringLiteral("photo (##).jpg"));
    job.options = Options();

    // The rules build on each other: OneCommander's "Add date and time".
    job.rules = {rule(RuleType::Simple, QStringLiteral("$Y-$M-$D")),
                 rule(RuleType::Simple, QStringLiteral("~ $H.$m")),
                 rule(RuleType::Simple, QStringLiteral("~ *"))};
    QCOMPARE(newName(QStringLiteral("notes.txt"), false, job, 0, modified), QStringLiteral("2026-03-04 05.06 notes.txt"));
    // A rule that is off does nothing.
    job.rules[1].enabled = false;
    QCOMPARE(newName(QStringLiteral("notes.txt"), false, job, 0, modified), QStringLiteral("2026-03-04 notes.txt"));

    // Replace, with or without letter case; a regular expression, with its groups as $1.
    job.rules = {rule(RuleType::Replace, QStringLiteral("img_"), QStringLiteral("Trip "))};
    QCOMPARE(newName(QStringLiteral("IMG_0042.JPG"), false, job, 0, modified), QStringLiteral("Trip 0042.JPG"));
    job.rules.first().caseSensitive = true;
    QCOMPARE(newName(QStringLiteral("IMG_0042.JPG"), false, job, 0, modified), QStringLiteral("IMG_0042.JPG"));
    job.rules = {rule(RuleType::RegexReplace, QStringLiteral("(\\w+)-(\\w+)"), QStringLiteral("$2 $1"))};
    QCOMPARE(newName(QStringLiteral("world-hello.md"), false, job, 0, modified), QStringLiteral("hello world.md"));

    // The tags of the file, as the MP3 preset uses them, with a one-digit track number made two.
    const QList<Preset> all = presets();
    const auto mp3 = std::find_if(all.cbegin(), all.cend(), [](const Preset &p) {
        return p.name == QLatin1String("Fix MP3 song name");
    });
    QVERIFY(mp3 != all.cend());
    const QHash<QString, QString> tags = {{QStringLiteral("Track"), QStringLiteral("3")},
                                          {QStringLiteral("Artist"), QStringLiteral("Band")},
                                          {QStringLiteral("Song"), QStringLiteral("Tune")}};
    QCOMPARE(newName(QStringLiteral("track03.mp3"), false, mp3->job, 0, modified, tags), QStringLiteral("03 - Band - Tune.mp3"));
    const auto brackets = std::find_if(all.cbegin(), all.cend(), [](const Preset &p) {
        return p.name == QLatin1String("Remove everything in brackets");
    });
    QVERIFY(brackets != all.cend());
    QCOMPARE(newName(QStringLiteral("song (live) [2020] {x}.mp3"), false, brackets->job, 0, modified), QStringLiteral("song.mp3"));

    // The final options: the extension, invalid characters, letter case.
    job.rules = {rule(RuleType::Simple, QStringLiteral("~: draft?"))};
    QCOMPARE(newName(QStringLiteral("a.txt"), false, job, 0, modified), QStringLiteral("a_ draft_.txt"));
    job.options.invalidReplacement = QStringLiteral("-");
    job.options.forcedExtension = QStringLiteral(".md");
    job.options.nameCase = LetterCase::Upper;
    job.options.extensionCase = LetterCase::Upper;
    QCOMPARE(newName(QStringLiteral("a.txt"), false, job, 0, modified), QStringLiteral("A- DRAFT-.MD"));
    // A folder has no extension, and keeps its dots.
    job.options = Options();
    job.rules = {rule(RuleType::Simple, QStringLiteral("~ old"))};
    QCOMPARE(newName(QStringLiteral("v1.2"), true, job, 0, modified), QStringLiteral("v1.2 old"));

    // The destination folder: the folder of the file unless a rule names one.
    QCOMPARE(destinationFolder(QStringLiteral("/x/y"), QStringLiteral("a.txt"), job, 0, modified), QStringLiteral("/x/y"));
    job.options.destination = QStringLiteral("$Y/$M");
    QCOMPARE(destinationFolder(QStringLiteral("/x/y"), QStringLiteral("a.txt"), job, 0, modified), QStringLiteral("/x/y/2026/03"));
    job.options.destination = QStringLiteral("/sorted/~");
    QCOMPARE(destinationFolder(QStringLiteral("/x/y"), QStringLiteral("a.txt"), job, 0, modified), QStringLiteral("/sorted/a"));

    // A job keeps everything through JSON, as a saved preset does.
    job.rules << rule(RuleType::RegexReplace, QStringLiteral("x"), QStringLiteral("y"), true);
    job.options.nameCase = LetterCase::Lower;
    job.operation = QStringLiteral("convert:png");
    const Job back = fromJson(toJson(job));
    QCOMPARE(toJson(back), toJson(job));
}

void DolphinCommanderFeaturesTest::testTheFileAutomatorWindowIsOneCommanders()
{
    TestDir dir;
    dir.createFile("b.txt", "x");
    dir.createFile("a.txt", "x");
    const KFileItemList items = {KFileItem(QUrl::fromLocalFile(dir.path() + QStringLiteral("/a.txt"))),
                                 KFileItem(QUrl::fromLocalFile(dir.path() + QStringLiteral("/b.txt")))};
    FileAutomatorDialog dialog(items, nullptr);
    // OneCommander's nine presets, starting on Simple rename.
    auto *presetList = dialog.findChild<QListWidget *>(QStringLiteral("automatorPresets"));
    QVERIFY(presetList);
    QStringList names;
    for (int i = 0; i < presetList->count(); ++i) {
        names << presetList->item(i)->text();
    }
    for (const char *name : {"Add date and time",
                             "Add text after name",
                             "Convert to mp4",
                             "Extract audio track from a video",
                             "Fix MP3 song name",
                             "Remove everything in brackets",
                             "Replace IMG_ with custom album name",
                             "Simple rename",
                             "Update number sequence"}) {
        QVERIFY2(names.contains(QString::fromLatin1(name)), name);
    }
    QCOMPARE(presetList->currentItem()->text(), QStringLiteral("Simple rename"));
    // Every preset shows without a scroll bar of its own; the left side scrolls as a whole, and the wheel over a box
    // that is not being edited scrolls it rather than changing the box.
    dialog.show();
    QVERIFY(QTest::qWaitForWindowExposed(&dialog));
    QCOMPARE(presetList->verticalScrollBar()->maximum(), 0);
    QVERIFY(presetList->visualItemRect(presetList->item(presetList->count() - 1)).bottom() <= presetList->viewport()->height());
    auto *operation = dialog.findChild<QComboBox *>(QStringLiteral("automatorOperation"));
    const int before = operation->currentIndex();
    QWheelEvent wheel(QPointF(5, 5), operation->mapToGlobal(QPointF(5, 5)), QPoint(), QPoint(0, -120), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
    QCoreApplication::sendEvent(operation, &wheel);
    QCOMPARE(operation->currentIndex(), before);
    QCOMPARE(dialog.newNames(), QStringList({QStringLiteral("a (01).txt"), QStringLiteral("b (02).txt")}));
    auto *table = dialog.findChild<QTableWidget *>(QStringLiteral("automatorFiles"));
    QVERIFY(table);
    QCOMPARE(table->rowCount(), 2);
    QCOMPARE(table->item(1, 3)->text(), QStringLiteral("b (02).txt"));

    // A rule added and filled in changes the preview at once.
    dialog.findChild<QPushButton *>(QStringLiteral("automatorAddRule"))->click();
    QWidget *lastRule = dialog.findChildren<QWidget *>(QStringLiteral("automatorRule")).last();
    auto *pattern = lastRule->findChildren<QLineEdit *>().first();
    pattern->setText(QStringLiteral("~ done"));
    QCOMPARE(table->item(0, 3)->text(), QStringLiteral("a (01) done.txt"));

    // Two files that would get one name stop the processing.
    FileAutomator::Job same;
    same.rules = {FileAutomator::Rule()};
    same.rules.first().pattern = QStringLiteral("same");
    same.options.numbering = false;
    dialog.setJob(same);
    QVERIFY(!dialog.findChild<QPushButton *>(QStringLiteral("automatorProcess"))->isEnabled());
    same.rules.first().pattern = QStringLiteral("same #");
    same.options.numbering = true;
    dialog.setJob(same);
    QVERIFY(dialog.findChild<QPushButton *>(QStringLiteral("automatorProcess"))->isEnabled());

    // A preset saved under a name of its own comes back.
    FileAutomator::savePreset(QStringLiteral("Mine"), same);
    bool found = false;
    for (const FileAutomator::Preset &preset : FileAutomator::presets()) {
        if (preset.name == QLatin1String("Mine")) {
            found = true;
            QVERIFY(!preset.builtIn);
            QCOMPARE(preset.job.rules.first().pattern, QStringLiteral("same #"));
        }
    }
    QVERIFY(found);
    KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("Commander")).deleteEntry("AutomatorPresets");
}

void DolphinCommanderFeaturesTest::testTheFileAutomatorRenamesAndMoves()
{
    TestDir dir;
    dir.createFile("IMG_1.jpg", "x");
    dir.createFile("IMG_2.jpg", "y");
    const KFileItemList items = {KFileItem(QUrl::fromLocalFile(dir.path() + QStringLiteral("/IMG_1.jpg"))),
                                 KFileItem(QUrl::fromLocalFile(dir.path() + QStringLiteral("/IMG_2.jpg")))};
    FileAutomatorDialog dialog(items, nullptr);
    FileAutomator::Job job;
    job.rules = {FileAutomator::Rule()};
    job.rules.first().type = FileAutomator::RuleType::Replace;
    job.rules.first().pattern = QStringLiteral("IMG_");
    job.rules.first().replacement = QStringLiteral("Beach ");
    job.options.destination = QStringLiteral("sorted");
    dialog.setJob(job);
    QSignalSpy processed(&dialog, &FileAutomatorDialog::processed);
    dialog.process();
    QVERIFY(processed.wait(10000));
    QCOMPARE(processed.first().first().toInt(), 0);
    QVERIFY(QFile::exists(dir.path() + QStringLiteral("/sorted/Beach 1.jpg")));
    QVERIFY(QFile::exists(dir.path() + QStringLiteral("/sorted/Beach 2.jpg")));
    QVERIFY(!QFile::exists(dir.path() + QStringLiteral("/IMG_1.jpg")));
}

void DolphinCommanderFeaturesTest::testColumnTitlesOpenTheirFolders()
{
    ColumnsStrip strip;
    strip.resize(520, 300);
    strip.show();
    QVERIFY(QTest::qWaitForWindowExposed(&strip));
    const QUrl deepest = QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir/deeper/deepest"));
    strip.setUrl(deepest);
    QTRY_VERIFY(strip.count() >= 3);

    // The last name makes room for the button over the right corner, and only it.
    strip.setTrailingSpace(30);
    QList<QLabel *> titles;
    for (QLabel *label : strip.findChildren<QLabel *>()) {
        if (label->isVisible() && label->toolTip().startsWith(m_testDir->path())) {
            titles << label;
        }
    }
    QVERIFY(titles.size() >= 2);
    std::sort(titles.begin(), titles.end(), [](QLabel *a, QLabel *b) {
        return a->mapToGlobal(QPoint()).x() < b->mapToGlobal(QPoint()).x();
    });
    QCOMPARE(titles.last()->contentsMargins().right(), 34);
    QCOMPARE(titles.first()->contentsMargins().right(), 4);

    // A click on a name opens that column's folder, as in OneCommander.
    QSignalSpy clicked(&strip, &ColumnsStrip::titleClicked);
    QTest::mouseClick(titles.first(), Qt::LeftButton);
    QCOMPARE(clicked.count(), 1);
    QCOMPARE(clicked.first().first().toUrl().toLocalFile(), titles.first()->toolTip());
    const QUrl folder = QUrl::fromLocalFile(titles.first()->toolTip());
    m_container->setMillerColumnsShown(true);
    m_container->setUrl(deepest);
    QTRY_COMPARE(m_container->url().adjusted(QUrl::StripTrailingSlash), deepest.adjusted(QUrl::StripTrailingSlash));
    auto *containerStrip = m_container->findChild<ColumnsStrip *>();
    QVERIFY(containerStrip);
    Q_EMIT containerStrip->titleClicked(folder);
    QTRY_COMPARE(m_container->url().adjusted(QUrl::StripTrailingSlash), folder.adjusted(QUrl::StripTrailingSlash));
}

void DolphinCommanderFeaturesTest::testThePathEditorIsOneCommanders()
{
    // OneCommander's path editor: the path to type over or copy, then cards of folders: the parent folders, the tab's
    // history, the groups of favorites and the history.
    DolphinMainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const QUrl deepest = QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir/deeper/deepest"));
    window.openDirectories({deepest}, false);
    QTRY_VERIFY(window.activeViewContainer() && window.activeViewContainer()->urlNavigator());
    DolphinViewContainer *container = window.activeViewContainer();
    QTRY_COMPARE(container->url().adjusted(QUrl::StripTrailingSlash), deepest.adjusted(QUrl::StripTrailingSlash));
    auto *button = container->urlNavigator()->property("pathMenuButton").value<QObject *>();
    auto *pathMenu = qobject_cast<QToolButton *>(button);
    QVERIFY(pathMenu);
    auto *pathEditor = qobject_cast<QMenu *>(pathMenu->property("pathEditor").value<QObject *>());
    QVERIFY(pathEditor);
    Q_EMIT pathEditor->aboutToShow();
    auto *edit = pathEditor->findChild<QLineEdit *>(QStringLiteral("pathMenuEdit"));
    QVERIFY(edit);
    QCOMPARE(edit->text(), deepest.toLocalFile());
    QVERIFY(edit->isClearButtonEnabled());
    QVERIFY(pathEditor->findChild<QToolButton *>(QStringLiteral("pathEditorCopy")));
    QStringList cards;
    for (QFrame *card : pathEditor->findChildren<QFrame *>(QStringLiteral("pathEditorCard"))) {
        cards << card->accessibleName();
    }
    QCOMPARE(cards.first(), QStringLiteral("Parent folders"));
    QVERIFY(cards.contains(QStringLiteral("Tab's history")));
    // A folder of a card opens it.
    QPushButton *deeper = nullptr;
    for (QPushButton *row : pathEditor->findChildren<QPushButton *>(QStringLiteral("pathEditorFolder"))) {
        if (QDir::cleanPath(row->toolTip()) == m_testDir->path() + QStringLiteral("/subdir/deeper")) {
            deeper = row;
            break;
        }
    }
    QVERIFY(deeper);
    deeper->click();
    QTRY_COMPARE(container->url().adjusted(QUrl::StripTrailingSlash).toLocalFile(), m_testDir->path() + QStringLiteral("/subdir/deeper"));
}

void DolphinCommanderFeaturesTest::testLinksAreMadeFromTheClipboard()
{
    TestDir dir;
    dir.createFile("a.txt", "x");
    dir.createDir("sub");
    const QString target = dir.path() + QStringLiteral("/sub");
    const QStringList first =
        CommanderTools::pasteAsLinks({QUrl::fromLocalFile(dir.path() + QStringLiteral("/a.txt")), QUrl::fromLocalFile(QStringLiteral("/does/not/exist"))},
                                     target);
    QCOMPARE(first, QStringList({target + QStringLiteral("/a.txt")}));
    QVERIFY(QFileInfo(first.first()).isSymLink());
    QCOMPARE(QFileInfo(first.first()).symLinkTarget(), dir.path() + QStringLiteral("/a.txt"));
    // The same file again gets a name of its own.
    const QStringList second = CommanderTools::pasteAsLinks({QUrl::fromLocalFile(dir.path() + QStringLiteral("/a.txt"))}, target);
    QCOMPARE(second.size(), 1);
    QVERIFY(second.first() != first.first());
    QVERIFY(QFileInfo(second.first()).isSymLink());

    // A hard link is a second name for the same file; a folder cannot have one.
    dir.createDir("hard");
    const QString hardFolder = dir.path() + QStringLiteral("/hard");
    const QStringList hard =
        CommanderTools::pasteAsLinks({QUrl::fromLocalFile(dir.path() + QStringLiteral("/a.txt")), QUrl::fromLocalFile(target)}, hardFolder, true);
    QCOMPARE(hard, QStringList({hardFolder + QStringLiteral("/a.txt")}));
    QVERIFY(!QFileInfo(hard.first()).isSymLink());
    QFile original(dir.path() + QStringLiteral("/a.txt"));
    QVERIFY(original.open(QIODevice::Append));
    original.write("more");
    original.close();
    QFile linked(hard.first());
    QVERIFY(linked.open(QIODevice::ReadOnly));
    QCOMPARE(linked.readAll(), QByteArray("xmore")); // the same data
}

void DolphinCommanderFeaturesTest::testAFileTellsItsMetadata()
{
    TestDir dir;
    QImage image(8, 6, QImage::Format_RGB32);
    image.fill(Qt::green);
    const QString path = dir.path() + QStringLiteral("/p.png");
    QVERIFY(image.save(path));
    const QStringList summary = ItemDetailsPane::metadataSummary(path);
    if (summary.isEmpty()) {
        QSKIP("No metadata extractor for pictures is installed here.");
    }
    const QString joined = summary.join(QLatin1Char('|'));
    QVERIFY2(joined.contains(QStringLiteral("8")) && joined.contains(QStringLiteral("6")), qPrintable(joined));
    QVERIFY(ItemDetailsPane::metadataSummary(dir.path() + QStringLiteral("/missing")).isEmpty());
}

void DolphinCommanderFeaturesTest::testAWorkspaceRemembersTheLayoutAndPosition()
{
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.resize(700, 450);
    window.move(30, 40);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("Workspaces")).deleteGroup(QStringLiteral("layout-test"));
    QMetaObject::invokeMethod(&window, "setCommanderLayout", Qt::DirectConnection, Q_ARG(CommanderLayout, CommanderLayout::Columns));
    const QRect before = window.geometry();
    QMetaObject::invokeMethod(&window, "saveWorkspace", Qt::DirectConnection, Q_ARG(QString, QStringLiteral("layout-test")));
    const KConfigGroup saved = KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("Workspaces")).group(QStringLiteral("layout-test"));
    QCOMPARE(saved.readEntry("Layout", -1), int(CommanderLayout::Columns));
    QCOMPARE(saved.readEntry("Geometry", QRect()), before);

    // Another layout and place, then the workspace: the layout is back.
    QMetaObject::invokeMethod(&window, "setCommanderLayout", Qt::DirectConnection, Q_ARG(CommanderLayout, CommanderLayout::Classic));
    window.resize(500, 300);
    QMetaObject::invokeMethod(&window, "openWorkspace", Qt::DirectConnection, Q_ARG(QString, QStringLiteral("layout-test")));
    QTRY_COMPARE_WITH_TIMEOUT(window.size(), before.size(), 3000);
    KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("Workspaces")).deleteGroup(QStringLiteral("layout-test"));
}

void DolphinCommanderFeaturesTest::testEveryLayoutIsOneCommanders()
{
    TestDir dir;
    dir.createDir("inner");
    dir.createFile("file.txt");
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    auto window = std::make_unique<DolphinMainWindow>();
    closer.stop();
    window->resize(1300, 900);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window.get()));
    window->openDirectories({dir.url().toString()}, false);
    QTRY_VERIFY(window->activeViewContainer());
    QTRY_COMPARE(window->activeViewContainer()->view()->itemsCount(), 2);

    auto *splitter = window->findChild<SidesSplitter *>();
    QVERIFY(splitter);
    const QList<DolphinTabWidget *> sides = window->findChildren<DolphinTabWidget *>();
    QCOMPARE(sides.size(), 2);
    KActionCollection *actions = window->actionCollection();
    // Without Baloo there is no information panel; the layouts then only differ in the sides and the views.
    QAction *infoPanel = actions->action(QStringLiteral("show_information_panel"));
    // Where a side is in the window: the two sides can sit in different parents.
    const auto placeOf = [&](DolphinTabWidget *side) {
        return QRect(side->mapTo(window.get(), QPoint(0, 0)), side->size());
    };
    const auto nextToEachOther = [&]() {
        const QRect a = placeOf(sides.at(0)), b = placeOf(sides.at(1));
        return a.width() > 100 && b.width() > 100 && (a.right() < b.left() || b.right() < a.left()) && a.top() == b.top();
    };
    const auto aboveEachOther = [&]() {
        const QRect a = placeOf(sides.at(0)), b = placeOf(sides.at(1));
        return a.height() > 100 && b.height() > 100 && (a.bottom() < b.top() || b.bottom() < a.top()) && a.left() == b.left();
    };
    const auto inColumns = [&](DolphinTabWidget *side) {
        return qobject_cast<DolphinColumnsView *>(side->currentTabPage()->activeViewContainer()->view()) != nullptr;
    };

    // The Layout menu has OneCommander's three layouts in its order, the current one checked.
    auto *layoutMenu = qobject_cast<KActionMenu *>(actions->action(QStringLiteral("commander_layouts")));
    QVERIFY(layoutMenu);
    const QList<QAction *> entries = layoutMenu->menu()->actions();
    QCOMPARE(entries.size(), 3);
    QVERIFY(entries.at(0)->text().contains(QStringLiteral("Classic")));
    QVERIFY(entries.at(1)->text().contains(QStringLiteral("Standard")));
    QVERIFY(entries.at(2)->text().contains(QStringLiteral("Columns")));
    QVERIFY(entries.at(1)->isChecked());

    const auto checkLayout = [&](int entry) {
        for (int i = 0; i < 3; ++i) {
            QCOMPARE(entries.at(i)->isChecked(), i == entry);
        }
        // Classic and Columns show the details right of each list; Standard puts the pane back under the list, hidden.
        for (DolphinTabWidget *side : sides) {
            DolphinViewContainer *container = side->currentTabPage()->activeViewContainer();
            QCOMPARE(container->isDetailsPaneBeside(), entry != 1);
            QCOMPARE(container->isDetailsPaneShown(), entry != 1);
        }
        switch (entry) {
        case 0: // Classic: one side with a list, and the details
            QVERIFY(!splitter->isStacked());
            QTRY_VERIFY(splitter->isSideHidden(0) != splitter->isSideHidden(1));
            // The side that stays is the active one.
            QTRY_VERIFY(window->activeViewContainer()->width() > 300);
            QVERIFY(!inColumns(sides.at(0)) && !inColumns(sides.at(1)));
            QVERIFY(!infoPanel || infoPanel->isChecked());
            break;
        case 1: // Standard: two sides next to each other with lists
            QVERIFY(!splitter->isStacked());
            for (DolphinTabWidget *side : sides) {
                DolphinViewContainer *container = side->currentTabPage()->activeViewContainer();
                auto *header = container->findChild<ViewHeader *>();
                QTRY_VERIFY(header && header->parentWidget() == container && header->isVisibleTo(container));
            }
            QVERIFY(!splitter->isSideHidden(0) && !splitter->isSideHidden(1));
            QTRY_VERIFY(nextToEachOther());
            QVERIFY(!inColumns(sides.at(0)) && !inColumns(sides.at(1)));
            QVERIFY(!infoPanel || !infoPanel->isChecked());
            break;
        case 2: // Columns: two sides above each other in Miller columns, and the details
            QVERIFY(splitter->isStacked());
            QVERIFY(!splitter->isSideHidden(0) && !splitter->isSideHidden(1));
            QTRY_VERIFY(aboveEachOther());
            QTRY_VERIFY(inColumns(sides.at(0)) && inColumns(sides.at(1)));
            QVERIFY(!infoPanel || infoPanel->isChecked());
            {
                // The columns go from the root down to the folder, which stays the view's folder; the strip of
                // parent folders above the list is not needed.
                DolphinViewContainer *container = window->activeViewContainer();
                const QString folder = container->url().adjusted(QUrl::StripTrailingSlash).toLocalFile();
                QVERIFY(folder.startsWith(dir.path()));
                // The columns of the parents show once their widths are known.
                const auto shownColumns = [container]() {
                    QStringList folders;
                    for (DolphinColumnPane *pane : container->view()->findChildren<DolphinColumnPane *>()) {
                        if (pane->isVisibleTo(container) && pane->width() > 0) {
                            folders << pane->dirUrl().adjusted(QUrl::StripTrailingSlash).toLocalFile();
                        }
                    }
                    return folders;
                };
                QTRY_VERIFY(shownColumns().contains(QStringLiteral("/")));
                QTRY_VERIFY(shownColumns().contains(folder));
                QVERIFY(!container->findChild<ColumnsStrip *>()->isVisibleTo(container));
                // As OneCommander's: "This PC" first, a title over every column, the last column a details list, and
                // the titles where the path bar was.
                QVERIFY(container->view()->findChild<DrivesCard *>());
                QTRY_VERIFY([container]() {
                    const auto panes = container->view()->findChildren<DolphinColumnPane *>();
                    for (DolphinColumnPane *pane : panes) {
                        auto *title = pane->findChild<QLabel *>(QStringLiteral("columnTitle"));
                        if (pane->isVisibleTo(container) && (!title || !title->isVisibleTo(pane))) {
                            return false;
                        }
                    }
                    return !panes.isEmpty();
                }());
                QTRY_VERIFY([container]() {
                    for (DolphinColumnPane *pane : container->view()->findChildren<DolphinColumnPane *>()) {
                        if (pane->isDetailed()) {
                            return pane->dirUrl().matches(container->url(), QUrl::StripTrailingSlash);
                        }
                    }
                    return false;
                }());
                QTRY_VERIFY(!container->urlNavigator()->parentWidget()->isVisible());
                // The header of the list is over the last column only.
                QTRY_VERIFY([container]() {
                    auto *header = container->findChild<ViewHeader *>();
                    const auto panes = container->view()->findChildren<DolphinColumnPane *>();
                    for (DolphinColumnPane *pane : panes) {
                        if (pane->isDetailed()) {
                            return header && header->parentWidget() == pane && header->isVisibleTo(container);
                        }
                    }
                    return false;
                }());
            }
            break;
        }
    };

    // From every layout to every other one, through the menu.
    for (int from = 0; from < 3; ++from) {
        for (int to = 0; to < 3; ++to) {
            if (from == to) {
                continue;
            }
            entries.at(from)->trigger();
            checkLayout(from);
            entries.at(to)->trigger();
            checkLayout(to);
        }
    }

    // The layouts only show the folder in Miller columns; its own view mode stays as it was.
    QVERIFY(ViewProperties(dir.url()).viewMode() != DolphinView::ColumnsView);

    // In the stacked sides the divider's arrows hide the top or the bottom side, and show both again.
    entries.at(2)->trigger();
    splitter->moveDivider(-1);
    QVERIFY(splitter->isSideHidden(0) && !splitter->isSideHidden(1));
    splitter->moveDivider(1);
    QVERIFY(!splitter->isSideHidden(0) && !splitter->isSideHidden(1));
    splitter->moveDivider(1);
    QVERIFY(!splitter->isSideHidden(0) && splitter->isSideHidden(1));
    entries.at(1)->trigger();
    checkLayout(1);

    // A tab opened in the Columns layout is in Miller columns with the details beside, and back in a list after.
    entries.at(2)->trigger();
    actions->action(QStringLiteral("new_tab"))->trigger();
    QTRY_VERIFY(inColumns(sides.at(0)) || inColumns(sides.at(1)));
    QVERIFY(window->activeViewContainer()->isDetailsPaneBeside());
    QVERIFY(window->activeViewContainer()->isDetailsPaneShown());
    // A folder saved with another view mode opens in the Columns layout in Miller columns too, and the
    // layout leaves that saved mode as it was.
    const QUrl inner = QUrl::fromLocalFile(dir.path() + QStringLiteral("/inner"));
    ViewProperties(inner).setViewMode(DolphinView::IconsView);
    window->activeViewContainer()->setUrl(inner);
    QTRY_COMPARE(window->activeViewContainer()->url().adjusted(QUrl::StripTrailingSlash), inner);
    QTRY_VERIFY(qobject_cast<DolphinColumnsView *>(window->activeViewContainer()->view()));
    QCOMPARE(ViewProperties(inner).viewMode(), DolphinView::IconsView);
    entries.at(1)->trigger();
    checkLayout(1);
    QVERIFY(!qobject_cast<DolphinColumnsView *>(window->activeViewContainer()->view()));

    // Change Layout goes through them in the menu's order.
    QAction *cycle = actions->action(QStringLiteral("cycle_layout"));
    cycle->trigger();
    checkLayout(2);
    cycle->trigger();
    checkLayout(0);
    cycle->trigger();
    checkLayout(1);

    // The Layout button in the lower left corner opens the three layouts to choose from.
    auto *layoutButton = window->findChild<QToolButton *>(QStringLiteral("cycle_layout"));
    QVERIFY(layoutButton);
    layoutButton->click();
    QTRY_VERIFY(layoutMenu->menu()->isVisible());
    layoutMenu->menu()->hide();
    checkLayout(1);

    // The next window opens in the layout this one had.
    entries.at(2)->trigger();
    checkLayout(2);
    window.reset();
    DolphinMainWindow second;
    second.resize(1300, 900);
    second.show();
    QVERIFY(QTest::qWaitForWindowExposed(&second));
    auto *secondSplitter = second.findChild<SidesSplitter *>();
    QTRY_VERIFY(secondSplitter->isStacked());
    auto *secondMenu = qobject_cast<KActionMenu *>(second.actionCollection()->action(QStringLiteral("commander_layouts")));
    QTRY_VERIFY(secondMenu->menu()->actions().at(2)->isChecked());
    secondMenu->menu()->actions().at(1)->trigger();
    QVERIFY(!secondSplitter->isStacked());
}

void DolphinCommanderFeaturesTest::testTheDetailsPaneHasItsButtons()
{
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openDirectories({m_testDir->url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    auto *pane = window.activeViewContainer()->detailsPane();
    QVERIFY(pane);
    // Each button triggers the action of the window with the same name.
    for (const QString &name : {QStringLiteral("edit_cut"), QStringLiteral("edit_copy"), QStringLiteral("renamefile"), QStringLiteral("movetotrash")}) {
        auto *button = pane->findChild<QToolButton *>(name);
        QVERIFY2(button, qPrintable(name));
        QAction *action = window.actionCollection()->action(name);
        QVERIFY2(action, qPrintable(name));
        QSignalSpy spy(action, &QAction::triggered);
        const bool wasEnabled = action->isEnabled();
        action->setEnabled(true);
        button->click();
        QCOMPARE(spy.count(), 1);
        action->setEnabled(wasEnabled);
    }
}

void DolphinCommanderFeaturesTest::testTheRichFileViewShowsPreviewsInTallRows()
{
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openDirectories({m_testDir->url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    DolphinView *view = window.activeViewContainer()->view();
    view->setPreviewsShown(false);
    view->setZoomLevel(ZoomLevelInfo::minimumLevel());
    QMetaObject::invokeMethod(&window, "applyFileView", Qt::DirectConnection, Q_ARG(QString, QStringLiteral("rich")));
    QVERIFY(view->previewsShown());
    QVERIFY(view->zoomLevel() > ZoomLevelInfo::minimumLevel());
}

void DolphinCommanderFeaturesTest::testUserIconsReplaceTheIconsOfAKind()
{
    const QString iconDir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/dolphincommander/icons");
    QDir(iconDir).removeRecursively();
    const KFileItem text(QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/file1.txt")));
    const KFileItem folder(QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir")));
    QVERIFY(KFileItemModel::customIcon(text).isEmpty());

    QVERIFY(QDir().mkpath(iconDir));
    QImage picture(16, 16, QImage::Format_ARGB32);
    picture.fill(Qt::red);
    QVERIFY(picture.save(iconDir + QStringLiteral("/txt.png")));
    QVERIFY(picture.save(iconDir + QStringLiteral("/Subdir.png")));
    // A kind of file gets the picture of its suffix, and a folder the one of its name, whatever the case.
    QTRY_COMPARE(KFileItemModel::customIcon(text), iconDir + QStringLiteral("/txt.png"));
    QCOMPARE(KFileItemModel::customIcon(folder), iconDir + QStringLiteral("/Subdir.png"));
    const KFileItem other(QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir/inner.md")));
    QVERIFY(KFileItemModel::customIcon(other).isEmpty());

    // The list draws them: the red pictures show up as red pixels.
    const auto red = [](const QImage &image) {
        int found = 0;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                const QColor c = image.pixelColor(x, y);
                found += (c.red() > 200 && c.green() < 60 && c.blue() < 60) ? 1 : 0;
            }
        }
        return found;
    };
    m_container->resize(700, 500);
    m_container->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_container));
    m_container->view()->reload();
    QTest::qWait(1500); // UNAVOIDABLE: the rows are painted after the roles arrive; no signal says that a grab shows them
    const int withPictures = red(m_container->grab().toImage());
    QDir(iconDir).removeRecursively();
    m_container->view()->reload();
    QTest::qWait(1500); // UNAVOIDABLE: the rows are painted after the roles arrive; no signal says that a grab shows them
    const int without = red(m_container->grab().toImage());
    QVERIFY2(withPictures > without + 100, qPrintable(QStringLiteral("red pixels %1 with the pictures, %2 without").arg(withPictures).arg(without)));
}

void DolphinCommanderFeaturesTest::testFavoritesAreKeptInGroups()
{
    KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("CommanderFavorites")).deleteGroup();
    const QUrl music = QUrl::fromLocalFile(QStringLiteral("/tmp/music"));
    const QUrl work = QUrl::fromLocalFile(QStringLiteral("/tmp/work"));
    {
        FavoritesPanel panel;
        QVERIFY(panel.groups().isEmpty());
        panel.addFavorite(music, QStringLiteral("Home"));
        panel.addFavorite(music, QStringLiteral("Home")); // twice is once
        panel.addFavorite(work, QStringLiteral("Jobs"));
        QCOMPARE(panel.groups(), QStringList({QStringLiteral("Home"), QStringLiteral("Jobs")}));
        QCOMPARE(panel.favorites(QStringLiteral("Home")), QList<QUrl>{music});
        QSignalSpy opened(&panel, &FavoritesPanel::urlActivated);
        QTreeWidgetItem *item = panel.topLevelItem(1)->child(0);
        const QRect rect = panel.visualItemRect(item);
        QTest::mouseClick(panel.viewport(), Qt::LeftButton, Qt::NoModifier, rect.center());
        QCOMPARE(opened.count(), 1);
        QCOMPARE(opened.first().first().toUrl(), work);
    }
    {
        // A new panel has what the old one kept.
        FavoritesPanel panel;
        QCOMPARE(panel.groups(), QStringList({QStringLiteral("Home"), QStringLiteral("Jobs")}));
        panel.renameGroup(QStringLiteral("Jobs"), QStringLiteral("Work"));
        panel.removeFavorite(music, QStringLiteral("Home"));
        panel.removeGroup(QStringLiteral("Home"));
    }
    FavoritesPanel panel;
    QCOMPARE(panel.groups(), QStringList({QStringLiteral("Work")}));
    QCOMPARE(panel.favorites(QStringLiteral("Work")), QList<QUrl>{work});
    KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("CommanderFavorites")).deleteGroup();
}

void DolphinCommanderFeaturesTest::testTheNordThemeHasItsColors()
{
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    QMetaObject::invokeMethod(&window,
                              "applyColorTheme",
                              Qt::DirectConnection,
                              Q_ARG(QString, QStringLiteral("system"))); // an earlier test may have left a theme on
    const QColor before = QApplication::palette().color(QPalette::Base);
    QMetaObject::invokeMethod(&window, "applyColorTheme", Qt::DirectConnection, Q_ARG(QString, QStringLiteral("nord")));
    QCOMPARE(QApplication::palette().color(QPalette::Base), QColor(46, 52, 64));
    QCOMPARE(QApplication::palette().color(QPalette::Highlight), QColor(94, 129, 172));
    QMetaObject::invokeMethod(&window, "applyColorTheme", Qt::DirectConnection, Q_ARG(QString, QStringLiteral("system")));
    QCOMPARE(QApplication::palette().color(QPalette::Base), before);
}

void DolphinCommanderFeaturesTest::testTheDatesAreDrawnOnBadges()
{
    // Pinkish pixels: what a red badge at about a third of its strength makes over the background.
    const auto reddish = [](const QImage &image) {
        int found = 0;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                const QColor c = image.pixelColor(x, y);
                found += (c.red() > c.green() + 25 && c.red() > c.blue() + 25) ? 1 : 0;
            }
        }
        return found;
    };
    m_container->setViewMode(DolphinView::DetailsView);
    waitForViewReady(m_container);
    m_container->resize(900, 500);
    m_container->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_container));

    KItemListWidget::setBadgesShown(false);
    m_container->view()->reload();
    QTest::qWait(1500); // UNAVOIDABLE: the rows are painted after the roles arrive; no signal says that a grab shows them
    const int plain = reddish(m_container->grab().toImage());
    KItemListWidget::setBadgesShown(true);
    m_container->view()->reload();
    QTest::qWait(1500); // UNAVOIDABLE: the rows are painted after the roles arrive; no signal says that a grab shows them
    const int badged = reddish(m_container->grab().toImage());
    KItemListWidget::setBadgesShown(false);
    QVERIFY2(badged > plain + 100, qPrintable(QStringLiteral("reddish pixels %1 without badges, %2 with").arg(plain).arg(badged)));
}

void DolphinCommanderFeaturesTest::testTheDetailsPaneDescribesTheSelectedFile()
{
    ItemDetailsPane *pane = m_container->detailsPane();
    QVERIFY(pane);
    // OneCommander starts without it; Alt+P shows it.
    QVERIFY(!m_container->isDetailsPaneShown());
    m_container->setDetailsPaneShown(true);
    QVERIFY(m_container->isDetailsPaneShown());

    // With nothing selected it counts the items of the folder.
    QTRY_COMPARE_WITH_TIMEOUT(pane->summaryText(), QStringLiteral("3 items"), 5000);

    // One selected file is described by name, and the counts mention the selection.
    m_container->view()->selectItems(QRegularExpression(QStringLiteral("^file1\\.txt$")), true);
    QTRY_COMPARE_WITH_TIMEOUT(pane->valueOf(QStringLiteral("Name")), QStringLiteral("file1.txt"), 5000);
    QVERIFY2(pane->summaryText().contains(QStringLiteral("1 selected")), qPrintable(pane->summaryText()));
    QVERIFY(!pane->valueOf(QStringLiteral("Modified")).isEmpty());
    QCOMPARE(pane->valueOf(QStringLiteral("Age")), QStringLiteral("0 d"));

    m_container->setDetailsPaneShown(false);
    QVERIFY(!m_container->isDetailsPaneShown());
    m_container->setDetailsPaneShown(true);

    // The age as OneCommander shows it: days, then months, then years.
    const QDateTime now(QDate(2026, 11, 23), QTime(12, 0));
    QCOMPARE(ItemDetailsPane::ageText(now.addDays(-7), now), QStringLiteral("7 d"));
    QCOMPARE(ItemDetailsPane::ageText(now.addDays(-270), now), QStringLiteral("9 M"));
    QCOMPARE(ItemDetailsPane::ageText(now.addDays(-800), now), QStringLiteral("2 y"));
}

void DolphinCommanderFeaturesTest::testAFolderCanBeMonitoredForChanges()
{
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openDirectories(QList<QUrl>{m_testDir->url()}, false);
    QTRY_VERIFY_WITH_TIMEOUT(window.activeViewContainer(), 5000);
    QAction *monitor = window.actionCollection()->action(QStringLiteral("monitor_folder"));
    QVERIFY(monitor);
    monitor->setChecked(true);
    QFile file(m_testDir->path() + QStringLiteral("/monitored.txt"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("x");
    file.close();
    QTRY_VERIFY_WITH_TIMEOUT(window.property("monitoredChanges").toInt() > 0, 8000);
    monitor->setChecked(false);
    QCOMPARE(window.property("monitoredChanges").toInt(), 0);
}

void DolphinCommanderFeaturesTest::testTheLinuxEquivalentsOfWindowsSettings()
{
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    const QString data = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    const QString bin = QFileInfo(data).dir().filePath(QStringLiteral("bin/"));
    const auto cleanUp = qScopeGuard([]() {
        for (const char *key : {"AddToEnvironmentPath", "CreatePSAlias", "RegistryAddOpenInOC", "UseSystemAccentColor"}) {
            CommanderSettings::remove(QString::fromLatin1(key));
        }
    });

    // Command line names are links in ~/.local/bin.
    CommanderSettings::setValue(QStringLiteral("AddToEnvironmentPath"), true);
    CommanderSettings::setValue(QStringLiteral("CreatePSAlias"), true);
    QVERIFY(QFileInfo(bin + QStringLiteral("dolphincommander")).isSymLink());
    QVERIFY(QFileInfo(bin + QStringLiteral("oc")).isSymLink());
    CommanderSettings::setValue(QStringLiteral("AddToEnvironmentPath"), false);
    CommanderSettings::setValue(QStringLiteral("CreatePSAlias"), false);
    QVERIFY(!QFileInfo(bin + QStringLiteral("dolphincommander")).isSymLink());
    QVERIFY(!QFileInfo(bin + QStringLiteral("oc")).isSymLink());

    // "Open in dolphinCommander" is a service menu entry for folders.
    const QString entry = data + QStringLiteral("/kio/servicemenus/dolphincommander-open.desktop");
    CommanderSettings::setValue(QStringLiteral("RegistryAddOpenInOC"), true);
    QVERIFY(QFile::exists(entry));
    QFile desktop(entry);
    QVERIFY(desktop.open(QIODevice::ReadOnly));
    QVERIFY(desktop.readAll().contains("inode/directory"));
    desktop.close();
    CommanderSettings::setValue(QStringLiteral("RegistryAddOpenInOC"), false);
    QVERIFY(!QFile::exists(entry));

    // The system accent color is the highlight of the desktop.
    QMetaObject::invokeMethod(&window, "applyColorTheme", Qt::DirectConnection, Q_ARG(QString, QStringLiteral("system")));
    const QColor desktopHighlight = QApplication::palette().color(QPalette::Highlight);
    QMetaObject::invokeMethod(&window, "applyColorTheme", Qt::DirectConnection, Q_ARG(QString, QStringLiteral("dark")));
    QVERIFY(QApplication::palette().color(QPalette::Highlight) != desktopHighlight);
    CommanderSettings::setValue(QStringLiteral("UseSystemAccentColor"), true);
    QCOMPARE(QApplication::palette().color(QPalette::Highlight), desktopHighlight);
    QMetaObject::invokeMethod(&window, "applyColorTheme", Qt::DirectConnection, Q_ARG(QString, QStringLiteral("system")));
}

void DolphinCommanderFeaturesTest::testTheRightClickMenusHaveOneCommandersEntries()
{
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    // OneCommander has no menu bar, so the window starts without one.
    QTRY_VERIFY_WITH_TIMEOUT(window.menuBar()->isHidden(), 3000);
    window.openDirectories(QList<QUrl>{m_testDir->url()}, false);
    QTRY_VERIFY_WITH_TIMEOUT(window.activeViewContainer(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(window.activeViewContainer()->view()->itemsCount() >= 3, 5000);

    KActionCollection *actions = window.actionCollection();
    const auto has = [](QMenu &menu, QAction *action) {
        return action && menu.actions().contains(action);
    };
    KFileItemActions fileItemActions;
    const KFileItem file(QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/file1.txt")));
    {
        DolphinContextMenu menu(&window, file, KFileItemList{file}, m_testDir->url(), &fileItemActions);
        // OneCommander's row of tag colors: none, then seven colors.
        auto *swatches = menu.findChild<QWidgetAction *>(QStringLiteral("color_swatches"));
        QVERIFY(swatches && menu.actions().contains(swatches));
        const QList<QAbstractButton *> circles = swatches->defaultWidget()->findChildren<QAbstractButton *>();
        QCOMPARE(circles.size(), 8);
        QCOMPARE(circles.first()->objectName(), QStringLiteral("none"));
        QCOMPARE(circles.last()->objectName(), QStringLiteral("gray"));
        QCOMPARE(menu.actions().first(), swatches);
        QVERIFY(has(menu, actions->action(QStringLiteral("new_folder_from_selection"))));
        QVERIFY(has(menu, actions->action(QStringLiteral("save_as_template")))); // Create file template
        QVERIFY(has(menu, actions->action(QStringLiteral("compress_zip"))));
        QVERIFY(has(menu, actions->action(QStringLiteral("create_link")))); // Create shortcut or link
        QVERIFY(has(menu, actions->action(QStringLiteral("copy_selected_path")))); // Copy as path
        QVERIFY(menu.findChild<QAction *>(QStringLiteral("open_item")));
        QCOMPARE(menu.actions().at(1)->objectName(), QStringLiteral("rename_top"));
        QVERIFY(!menu.findChild<QMenu *>(QStringLiteral("open_in_menu"))); // Only for folders.
        // Copy and move to the opposite pane come right after Cut and Copy.
        const int copyIndex = menu.actions().indexOf(actions->action(KStandardAction::name(KStandardAction::Copy)));
        QCOMPARE(menu.actions().indexOf(actions->action(QStringLiteral("copy_to_inactive_split_view"))), copyIndex + 1);
        QVERIFY(has(menu, actions->action(QStringLiteral("copy_to_inactive_split_view")))); // Copy to the opposite pane
        QVERIFY(has(menu, actions->action(QStringLiteral("move_to_inactive_split_view"))));
        QVERIFY(has(menu, actions->action(QStringLiteral("copy_to_recent")))); // Copy/Move to recent destination
        QVERIFY(has(menu, actions->action(QStringLiteral("move_to_recent"))));
        QVERIFY(has(menu, actions->action(QStringLiteral("regenerate_thumbnails"))));
        const QString shots = qEnvironmentVariable("COMMANDER_SHOTS");
        if (!shots.isEmpty()) {
            menu.show();
            QVERIFY(menu.grab().save(shots + QStringLiteral("/context-item.png")));
            menu.hide();
        }
    }
    {
        const KFileItem folder(QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir")));
        DolphinContextMenu menu(&window, folder, KFileItemList{folder}, m_testDir->url(), &fileItemActions);
        auto *openIn = menu.findChild<QMenu *>(QStringLiteral("open_in_menu"));
        QVERIFY(openIn);
        QCOMPARE(openIn->actions().size(), 3); // New tab, new tab on the other side, new window.
        QVERIFY(!has(menu, actions->action(QStringLiteral("save_as_template"))));
        const QString shots = qEnvironmentVariable("COMMANDER_SHOTS");
        if (!shots.isEmpty()) {
            menu.show();
            QVERIFY(menu.grab().save(shots + QStringLiteral("/context-dir.png")));
            menu.hide();
        }
    }
    {
        DolphinContextMenu menu(&window, KFileItem(), KFileItemList(), m_testDir->url(), &fileItemActions);
        QVERIFY(has(menu, actions->action(QStringLiteral("copy_selected_path")))); // Copy as path
        // "New…" with a folder, a file and a note first, as in OneCommander.
        auto *newMenu = menu.findChild<QMenu *>(QStringLiteral("new_menu"));
        QVERIFY(newMenu);
        QCOMPARE(menu.actions().first(), newMenu->menuAction());
        QCOMPARE(newMenu->actions().at(0), actions->action(QStringLiteral("new_folder_dialog")));
        QCOMPARE(newMenu->actions().at(1), actions->action(QStringLiteral("new_file_from_template")));
        QCOMPARE(newMenu->actions().at(2), actions->action(QStringLiteral("new_note")));
        auto *shell = menu.findChild<QMenu *>(QStringLiteral("command_shell_menu"));
        QVERIFY(shell && shell->actions().contains(actions->action(QStringLiteral("open_terminal_here"))));
        const QString shots = qEnvironmentVariable("COMMANDER_SHOTS");
        if (!shots.isEmpty()) {
            menu.show();
            QVERIFY(menu.grab().save(shots + QStringLiteral("/context-folder.png")));
            menu.hide();
        }
    }
}

void DolphinCommanderFeaturesTest::testCreateLinkMakesALinkNextToTheItem()
{
    TestDir dir;
    dir.createFile("thing.txt", "x");
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openDirectories({dir.url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    DolphinView *view = window.activeViewContainer()->view();
    QTRY_COMPARE(view->itemsCount(), 1);
    view->selectAll();
    QTRY_COMPARE(view->selectedItemsCount(), 1);

    // "Create shortcut or link" makes a symbolic link beside the item.
    QAction *createLink = window.actionCollection()->action(QStringLiteral("create_link"));
    createLink->trigger();
    const QFileInfo link(dir.path() + QStringLiteral("/thing.txt - Link"));
    QVERIFY(link.isSymLink());
    QCOMPARE(link.symLinkTarget(), QFileInfo(dir.path() + QStringLiteral("/thing.txt")).absoluteFilePath());
}

void DolphinCommanderFeaturesTest::testTheSidebarAndHeaderAreOneCommanders()
{
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openDirectories({m_testDir->url()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    QTRY_VERIFY_WITH_TIMEOUT(window.activeViewContainer()->view()->itemsCount() >= 3, 5000);

    // KDE's list of places is hidden, as OneCommander has none, and comes back from the View menu.
    auto *places = window.findChild<PlacesPanel *>();
    QVERIFY(places);
    QAction *placesList = window.actionCollection()->action(QStringLiteral("show_places_list"));
    QVERIFY(placesList);
    placesList->setChecked(false);
    QVERIFY(places->isHidden());
    placesList->setChecked(true);
    QVERIFY(!places->isHidden());
    placesList->setChecked(false);

    // The cards have OneCommander's names, and there is the program's name above them and a "New group" button.
    QVERIFY(window.findChild<QWidget *>(QStringLiteral("commanderAppStrip")));
    QVERIFY(window.findChild<FolderCard *>(QStringLiteral("commanderHistoryCard")));
    QVERIFY(window.findChild<QPushButton *>(QStringLiteral("commanderNewGroupButton")));
    auto *drives = window.findChild<DrivesCard *>();
    QVERIFY(drives);
    // Every disk the desktop mounted for the user (under /run/media) is a drive, as the root is.
    qInfo() << "drives listed:" << drives->mountPoints();
    for (const QStorageInfo &volume : QStorageInfo::mountedVolumes()) {
        if (volume.isValid() && volume.isReady() && volume.bytesTotal() > 0 && volume.rootPath().startsWith(QLatin1String("/run/media/"))) {
            QVERIFY2(drives->mountPoints().contains(volume.rootPath()), qPrintable(volume.rootPath()));
        }
    }
    // "Drive pane title display": the name, the mount point (OneCommander's drive letter), or both.
    QVERIFY(drives->names().contains(QStringLiteral("Root")));
    CommanderSettings::setValue(QStringLiteral("DrivePaneTitle"), QStringLiteral("mount"));
    QVERIFY(drives->names().contains(QStringLiteral("/")));
    CommanderSettings::setValue(QStringLiteral("DrivePaneTitle"), QStringLiteral("name-mount"));
    QVERIFY(drives->names().contains(QStringLiteral("Root (/)")));
    CommanderSettings::remove(QStringLiteral("DrivePaneTitle"));

    // A group can be moved among the others.
    auto *favorites = window.findChild<FavoritesPanel *>(QStringLiteral("favoritesPanel"));
    QVERIFY(favorites);
    favorites->addGroup(QStringLiteral("Zeta test group"));
    favorites->addGroup(QStringLiteral("Alpha test group"));
    favorites->moveGroup(QStringLiteral("Alpha test group"), 0);
    QCOMPARE(favorites->groups().first(), QStringLiteral("Alpha test group"));
    favorites->moveGroup(QStringLiteral("Alpha test group"), 1000);
    QCOMPARE(favorites->groups().last(), QStringLiteral("Alpha test group"));
    favorites->removeGroup(QStringLiteral("Zeta test group"));
    favorites->removeGroup(QStringLiteral("Alpha test group"));

    // A card shows the trash as "Trash", and an alias in place of a folder's name.
    FolderCard card;
    card.setUrls({QUrl(QStringLiteral("trash:/")), QUrl::fromLocalFile(QStringLiteral("/tmp"))});
    card.setNames({QString(), QStringLiteral("Scratch")});
    card.setMenuShown(true);
    card.resize(232, card.sizeHint().height());
    QSignalSpy menuSpy(&card, &FolderCard::menuRequested);
    QContextMenuEvent outside(QContextMenuEvent::Mouse, QPoint(10, 10), card.mapToGlobal(QPoint(10, 10)));
    QApplication::sendEvent(&card, &outside);
    QCOMPARE(menuSpy.count(), 1);

    // The buttons next to the folder name, and the size of what is shown.
    QWidget *pane = window.activeViewContainer();
    for (const char *name : {"headerSort", "headerFileViews", "headerNew", "headerClipboard", "headerScripts"}) {
        auto *button = pane->findChild<QToolButton *>(QString::fromLatin1(name));
        QVERIFY2(button && button->menu(), name);
        Q_EMIT button->menu()->aboutToShow();
        QVERIFY2(!button->menu()->actions().isEmpty() || QByteArray(name) == "headerScripts", name);
    }
    auto *sizes = pane->findChild<QLabel *>(QStringLiteral("selectionSize"));
    QVERIFY(sizes);
    QVERIFY(!sizes->text().isEmpty());

    // OneCommander's checkboxes at the end of the rows are on, and can be turned off.
    QAction *checkboxes = window.actionCollection()->action(QStringLiteral("row_checkboxes"));
    QVERIFY(checkboxes);
    const bool checkboxesWereOn = checkboxes->isChecked();
    checkboxes->setChecked(true);
    QVERIFY(KItemListWidget::checkboxesShown());
    checkboxes->setChecked(false);
    QVERIFY(!KItemListWidget::checkboxesShown());
    checkboxes->setChecked(checkboxesWereOn);

    // The "≡" at the left of the path bar lists the parent folders.
    auto *pathMenu = window.findChild<QToolButton *>(QStringLiteral("pathMenuButton"));
    QVERIFY(pathMenu);
    auto *pathEditor = qobject_cast<QMenu *>(pathMenu->property("pathEditor").value<QObject *>());
    QVERIFY(pathEditor);
    Q_EMIT pathEditor->aboutToShow();
    QVERIFY(pathEditor->findChild<QLineEdit *>(QStringLiteral("pathMenuEdit")));
    QVERIFY(!pathEditor->findChildren<QPushButton *>(QStringLiteral("pathEditorFolder")).isEmpty());
}

void DolphinCommanderFeaturesTest::testDotFilesCanBeLeftShown()
{
    const auto cleanUp = qScopeGuard([]() {
        CommanderSettings::remove(QStringLiteral("TreatDotFilesAsHidden"));
    });
    m_testDir->createFile(".dotfile");
    KFileItemModel *model = static_cast<KFileItemModel *>(m_container->view()->findChild<KItemListContainer *>()->controller()->model());
    const QUrl dot = QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/.dotfile"));
    m_container->view()->reload();
    QTRY_VERIFY_WITH_TIMEOUT(model->count() >= 3, 5000);
    QVERIFY(model->index(dot) < 0);
    CommanderSettings::setValue(QStringLiteral("TreatDotFilesAsHidden"), false);
    QTRY_VERIFY_WITH_TIMEOUT(model->index(dot) >= 0, 5000);
    CommanderSettings::setValue(QStringLiteral("TreatDotFilesAsHidden"), true);
    QTRY_VERIFY_WITH_TIMEOUT(model->index(dot) < 0, 5000);
}

void DolphinCommanderFeaturesTest::testExcludedWatcherKeywordsSilenceChanges()
{
    const auto cleanUp = qScopeGuard([]() {
        CommanderSettings::remove(QStringLiteral("ExcludedWatcherKeywords"));
    });
    m_testDir->createFile("skipme.log");
    m_testDir->createFile("noticed.log");
    KFileItemModel *model = static_cast<KFileItemModel *>(m_container->view()->findChild<KItemListContainer *>()->controller()->model());
    m_container->view()->reload();
    const QUrl skipped = QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/skipme.log"));
    const QUrl noticed = QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/noticed.log"));
    QTRY_VERIFY_WITH_TIMEOUT(model->index(skipped) >= 0 && model->index(noticed) >= 0, 5000);
    const auto sizeOf = [&](const QUrl &url) {
        return model->data(model->index(url)).value("size").toULongLong();
    };
    const qulonglong skippedBefore = sizeOf(skipped);
    const qulonglong noticedBefore = sizeOf(noticed);
    CommanderSettings::setValue(QStringLiteral("ExcludedWatcherKeywords"), QStringLiteral("skipme"));
    for (const QUrl &url : {skipped, noticed}) {
        QFile file(url.toLocalFile());
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Append));
        file.write(QByteArray(100, 'x'));
    }
    QTRY_COMPARE_WITH_TIMEOUT(sizeOf(noticed), noticedBefore + 100, 8000);
    QCOMPARE(sizeOf(skipped), skippedBefore); // its change was not reported
}

void DolphinCommanderFeaturesTest::testTheHeaderCanToggleFoldersAboveFiles()
{
    const auto cleanUp = qScopeGuard([]() {
        CommanderSettings::remove(QStringLiteral("ShowKeepFoldersOnTopToggle"));
    });
    auto *header = m_container->findChild<ViewHeader *>();
    QVERIFY(header);
    QToolButton *toggle = nullptr;
    for (QToolButton *button : header->findChildren<QToolButton *>()) {
        if (button->toolTip() == QLatin1String("Keep folders above files (On/Off)")) {
            toggle = button;
        }
    }
    QVERIFY(toggle);
    QVERIFY(!toggle->isHidden()); // shown, as in OneCommander's own configuration
    CommanderSettings::setValue(QStringLiteral("ShowKeepFoldersOnTopToggle"), false);
    QVERIFY(toggle->isHidden());
    CommanderSettings::setValue(QStringLiteral("ShowKeepFoldersOnTopToggle"), true);
    QVERIFY(!toggle->isHidden());
    const bool before = m_container->view()->sortFoldersFirst();
    toggle->click();
    QCOMPARE(m_container->view()->sortFoldersFirst(), !before);
}

void DolphinCommanderFeaturesTest::testTheColumnsKeepTheWidthsOfTheSettings()
{
    const auto cleanUp = qScopeGuard([]() {
        CommanderSettings::remove(QStringLiteral("ColumnWidthCurrentColumnsLayout"));
        CommanderSettings::remove(QStringLiteral("ColumnWidthOther"));
        CommanderSettings::remove(QStringLiteral("ColumnParentWidth"));
    });
    CommanderSettings::setValue(QStringLiteral("ColumnWidthCurrentColumnsLayout"), 300);
    CommanderSettings::setValue(QStringLiteral("ColumnWidthOther"), 120);
    ColumnsStrip strip;
    strip.resize(1800, 300);
    strip.show();
    QVERIFY(QTest::qWaitForWindowExposed(&strip));
    strip.setUrl(QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir")));
    QTRY_VERIFY(strip.count() >= 3);
    // The sizes are the labels, then the columns, then what is left over.
    const int columns = (strip.count() - 1) / 2;
    // New columns grow in over OneCommander's "Expand duration"; the widths are the final ones after it.
    QTRY_COMPARE(strip.sizes().at(columns + columns - 1), 300);
    QCOMPARE(strip.sizes().at(columns + columns - 2), 120);
    CommanderSettings::setValue(QStringLiteral("ColumnWidthOther"), 300);
    CommanderSettings::setValue(QStringLiteral("ColumnParentWidth"), 200);
    strip.setUrl(QUrl::fromLocalFile(m_testDir->path()));
    strip.setUrl(QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir")));
    QTRY_COMPARE(strip.sizes().at(columns + columns - 2), 200); // the parent has a width of its own
    // "Current (rightmost) column pane width in Standard layout": the column of the shown folder, in the pane over the list.
    CommanderSettings::setValue(QStringLiteral("ColumnWidthCurrentStandardLayout"), 420);
    strip.setUrl(QUrl::fromLocalFile(m_testDir->path()));
    strip.setUrl(QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir")));
    QTRY_COMPARE(strip.sizes().at(columns + columns - 1), 420);
    CommanderSettings::remove(QStringLiteral("ColumnWidthCurrentStandardLayout"));
}

void DolphinCommanderFeaturesTest::testLockedColumnDividersCannotBeDragged()
{
    // About the dividers: the widths go to their places at once.
    CommanderSettings::setValue(QStringLiteral("ColumnAdvancedDuration"), 0);
    const auto noAnimation = qScopeGuard([]() {
        CommanderSettings::remove(QStringLiteral("ColumnAdvancedDuration"));
    });
    ColumnsStrip strip;
    strip.resize(900, 300);
    strip.show();
    QVERIFY(QTest::qWaitForWindowExposed(&strip));
    strip.setUrl(QUrl::fromLocalFile(m_testDir->path() + QStringLiteral("/subdir")));
    QTRY_VERIFY(strip.count() >= 3);

    // Drags the divider next to the last column and says whether any column changed its width.
    const auto dragsADivider = [&strip]() {
        QSplitterHandle *handle = nullptr;
        for (int i = strip.count() - 1; i >= 1 && !handle; --i) {
            QSplitterHandle *candidate = strip.handle(i);
            if (candidate && candidate->isVisible() && candidate->width() > 0) {
                handle = candidate;
            }
        }
        if (!handle) {
            return false;
        }
        const QList<int> before = strip.sizes();
        const QPoint start = handle->rect().center();
        QTest::mousePress(handle, Qt::LeftButton, Qt::NoModifier, start);
        QTest::mouseMove(handle, start + QPoint(-40, 0));
        QTest::mouseRelease(handle, Qt::LeftButton, Qt::NoModifier, start + QPoint(-40, 0));
        return strip.sizes() != before;
    };

    ColumnsStrip::setResizingLocked(false);
    QVERIFY(dragsADivider());
    ColumnsStrip::setResizingLocked(true);
    const bool movedWhileLocked = dragsADivider();
    ColumnsStrip::setResizingLocked(false);
    QVERIFY(!movedWhileLocked);
}

void DolphinCommanderFeaturesTest::testClipboardAsFile()
{
    TestDir dir;
    QMimeData text;
    text.setText(QStringLiteral("hello"));
    const QString txt = CommanderTools::saveClipboardAsFile(&text, dir.path());
    QVERIFY(txt.endsWith(QStringLiteral(".txt")));
    QFile file(txt);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), QByteArray("hello"));

    QImage image(2, 2, QImage::Format_RGB32);
    image.fill(Qt::blue);
    QMimeData picture;
    picture.setImageData(image);
    QVERIFY(CommanderTools::saveClipboardAsFile(&picture, dir.path()).endsWith(QStringLiteral(".png")));

    QMimeData nothing;
    QVERIFY(CommanderTools::saveClipboardAsFile(&nothing, dir.path()).isEmpty());
}

void DolphinCommanderFeaturesTest::testJobsRunOneAfterAnother()
{
    TestDir dir;
    const QByteArray big(8 * 1024 * 1024, 'x');
    dir.createFile("a", big);
    dir.createFile("b", big);
    QDir().mkpath(dir.path() + QStringLiteral("/out1"));
    QDir().mkpath(dir.path() + QStringLiteral("/out2"));
    JobQueue::setEnabled(true);

    auto *first =
        KIO::copy(QUrl::fromLocalFile(dir.path() + QStringLiteral("/a")), QUrl::fromLocalFile(dir.path() + QStringLiteral("/out1")), KIO::HideProgressInfo);
    JobQueue::add(first);
    auto *second =
        KIO::copy(QUrl::fromLocalFile(dir.path() + QStringLiteral("/b")), QUrl::fromLocalFile(dir.path() + QStringLiteral("/out2")), KIO::HideProgressInfo);
    JobQueue::add(second);
    QCOMPARE(JobQueue::count(), 2);
    // The folders the copies went to are remembered, newest first, for "Copy/Move to Recent Destination".
    QCOMPARE(JobQueue::recentDestinations().value(0), dir.path() + QStringLiteral("/out2"));
    QCOMPARE(JobQueue::recentDestinations().value(1), dir.path() + QStringLiteral("/out1"));

    bool secondStartedBeforeFirstEnded = false;
    bool firstEnded = false;
    connect(first, &KJob::finished, this, [&]() {
        firstEnded = true;
    });
    connect(second, &KIO::CopyJob::copying, this, [&]() {
        secondStartedBeforeFirstEnded = secondStartedBeforeFirstEnded || !firstEnded;
    });
    QSignalSpy firstDone(first, &KJob::finished);
    QSignalSpy secondDone(second, &KJob::finished);
    QTRY_COMPARE_WITH_TIMEOUT(secondDone.count(), 1, 20000);
    QCOMPARE(firstDone.count(), 1);
    QVERIFY(!secondStartedBeforeFirstEnded);
    QVERIFY(QFile::exists(dir.path() + QStringLiteral("/out1/a")));
    QVERIFY(QFile::exists(dir.path() + QStringLiteral("/out2/b")));
    QCOMPARE(JobQueue::count(), 0);
}

void DolphinCommanderFeaturesTest::testColorLabelsAndAgeStripesArePainted()
{
    CommanderSettings::setValue(QStringLiteral("ItemBackgroundColorSource"), QStringLiteral("tag"));
    const auto restoreColoring = qScopeGuard([]() {
        CommanderSettings::remove(QStringLiteral("ItemBackgroundColorSource"));
    });
    const KFileItemList items = m_container->view()->items();
    QVERIFY(!items.isEmpty());
    const QString path = items.first().localPath();
    {
        KFileMetaData::UserMetaData probe(path);
        probe.setTags({QStringLiteral("blue")});
        if (probe.tags().isEmpty()) {
            QSKIP("The file system keeps no extended attributes here.");
        }
        probe.setTags({});
    }
    const auto count = [](const QImage &image, bool blue) {
        int found = 0;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                const QColor c = image.pixelColor(x, y);
                if (blue) {
                    found += (c.blue() > c.red() + 25 && c.blue() > c.green() + 5) ? 1 : 0;
                } else {
                    // The stripe of something changed today is red and saturated.
                    found += (c.red() > 200 && c.green() < 90 && c.blue() < 90) ? 1 : 0;
                }
            }
        }
        return found;
    };
    m_container->resize(700, 500);
    m_container->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_container));

    KItemListWidget::setAgeStripesShown(false);
    m_container->view()->reload();
    QTest::qWait(1000); // UNAVOIDABLE: the rows are painted after the roles arrive; no signal says that a grab shows them
    const QImage plain = m_container->grab().toImage();

    KItemListWidget::setAgeStripesShown(true);
    KFileMetaData::UserMetaData(path).setTags({QStringLiteral("blue")});
    m_container->view()->reload();
    QTest::qWait(1500); // UNAVOIDABLE: the rows are painted after the roles arrive; no signal says that a grab shows them
    const QImage painted = m_container->grab().toImage();
    KItemListWidget::setAgeStripesShown(false);

    QVERIFY2(count(painted, true) > count(plain, true) + 200,
             qPrintable(QStringLiteral("blue pixels %1 before, %2 after").arg(count(plain, true)).arg(count(painted, true))));
    QVERIFY2(count(painted, false) > count(plain, false) + 10,
             qPrintable(QStringLiteral("red pixels %1 before, %2 after").arg(count(plain, false)).arg(count(painted, false))));
}

void DolphinCommanderFeaturesTest::testAFolderImageIsPaintedBehindTheItems()
{
    const auto green = [](const QImage &image) {
        int found = 0;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                const QColor c = image.pixelColor(x, y);
                found += (c.green() > c.red() + 15 && c.green() > c.blue() + 15) ? 1 : 0;
            }
        }
        return found;
    };
    m_container->resize(700, 500);
    m_container->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_container));
    QTest::qWait(800); // UNAVOIDABLE: the rows are painted after the roles arrive; no signal says that a grab shows them
    const int before = green(m_container->grab().toImage());

    QImage cover(200, 200, QImage::Format_RGB32);
    cover.fill(QColor(0, 200, 0));
    QVERIFY(cover.save(m_testDir->path() + QStringLiteral("/cover.png")));
    m_container->view()->reload();
    QTest::qWait(1500); // UNAVOIDABLE: the rows are painted after the roles arrive; no signal says that a grab shows them
    const int after = green(m_container->grab().toImage());
    QVERIFY2(after > before + 2000, qPrintable(QStringLiteral("green pixels %1 before, %2 after").arg(before).arg(after)));
}

void DolphinCommanderFeaturesTest::testTheTwoSidesCanBeSwapped()
{
    TestDir a;
    TestDir b;
    a.createFile("a1");
    b.createFile("b1");
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    KActionCollection *actions = window.actionCollection();

    window.openDirectories({a.url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    actions->action(QStringLiteral("focus_inactive_split_view"))->trigger();
    window.openDirectories({b.url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    QTest::qWait(300); // UNAVOIDABLE: the item list lays out its rows after the first paint; no signal says it is done
    actions->action(QStringLiteral("focus_inactive_split_view"))->trigger();
    QTest::qWait(300); // UNAVOIDABLE: the item list lays out its rows after the first paint; no signal says it is done
    // A path is all that matters: the view may report it with or without the file scheme.
    const auto plain = [](const QUrl &url) {
        return url.adjusted(QUrl::StripTrailingSlash).path();
    };
    const QString here = plain(window.activeViewContainer()->url());
    QVERIFY2(here == plain(a.url()) || here == plain(b.url()), qPrintable(here));
    const QString there = here == plain(a.url()) ? plain(b.url()) : plain(a.url());

    // Which side is active can change when a folder is opened on the other one, so the sides are followed by their containers.
    DolphinViewContainer *thisSide = window.activeViewContainer();
    actions->action(QStringLiteral("swap_sides"))->trigger();
    QTRY_COMPARE(plain(thisSide->url()), there);
}

void DolphinCommanderFeaturesTest::testAFolderCanBeMirroredToTheOtherSide()
{
    TestDir a;
    TestDir b;
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    KActionCollection *actions = window.actionCollection();

    window.openDirectories({a.url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    DolphinViewContainer *first = window.activeViewContainer();
    actions->action(QStringLiteral("focus_inactive_split_view"))->trigger();
    window.openDirectories({b.url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer() && window.activeViewContainer() != first);
    DolphinViewContainer *second = window.activeViewContainer();
    QTRY_COMPARE(second->url().adjusted(QUrl::StripTrailingSlash).path(), b.url().adjusted(QUrl::StripTrailingSlash).path());

    // The active side is the second one: its folder is to appear on the first.
    actions->action(QStringLiteral("mirror_to_other_side"))->trigger();
    QTRY_COMPARE(first->url().adjusted(QUrl::StripTrailingSlash).path(), b.url().adjusted(QUrl::StripTrailingSlash).path());
    QCOMPARE(second->url().adjusted(QUrl::StripTrailingSlash).path(), b.url().adjusted(QUrl::StripTrailingSlash).path());
}

void DolphinCommanderFeaturesTest::testTheOtherSideCanBeUpdated()
{
    TestDir source;
    TestDir target;
    source.createFile("new.txt", "fresh");
    source.createFile("both.txt", "newer");
    target.createFile("both.txt", "older", QDateTime::currentDateTime().addDays(-3));
    target.createFile("only-there.txt", "stays");
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    KActionCollection *actions = window.actionCollection();

    window.openDirectories({target.url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    DolphinViewContainer *targetSide = window.activeViewContainer();
    actions->action(QStringLiteral("focus_inactive_split_view"))->trigger();
    window.openDirectories({source.url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer() && window.activeViewContainer() != targetSide);
    QTRY_VERIFY(window.activeViewContainer()->view()->itemsCount() == 2);
    QTRY_VERIFY(targetSide->view()->itemsCount() == 2);

    actions->action(QStringLiteral("sync_to_other_side"))->trigger();
    QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(target.path() + QStringLiteral("/new.txt")), 10000);
    QTRY_VERIFY_WITH_TIMEOUT(QFile(target.path() + QStringLiteral("/both.txt")).size() == 5, 10000);
    QVERIFY(QFile::exists(target.path() + QStringLiteral("/only-there.txt")));
}

void DolphinCommanderFeaturesTest::testNotesAndColorLabelsAreMadeFromTheMenus()
{
    TestDir dir;
    dir.createFile("thing.txt", "x");
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    KActionCollection *actions = window.actionCollection();
    window.openDirectories({dir.url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    QTRY_COMPARE(window.activeViewContainer()->view()->itemsCount(), 1);

    // New Note makes a dated .txt file in the folder.
    actions->action(QStringLiteral("new_note"))->trigger();
    const QStringList notes = QDir(dir.path()).entryList({QStringLiteral("* note.txt")});
    QCOMPARE(notes.size(), 1);

    // A color label from the menu ends up as a tag of the selected file.
    QTRY_COMPARE(window.activeViewContainer()->view()->itemsCount(), 2);
    // The new note is the selected item now: it is the one to label.
    QTRY_COMPARE(window.activeViewContainer()->view()->selectedItemsCount(), 1);
    const QString labeled = window.activeViewContainer()->view()->selectedItems().first().localPath();
    QVERIFY(labeled.endsWith(QStringLiteral(" note.txt")));
    auto *labels = qobject_cast<KActionMenu *>(actions->action(QStringLiteral("color_label")));
    QVERIFY(labels);
    labels->menu()->actions().first()->trigger();
    const QStringList tags = KFileMetaData::UserMetaData(labeled).tags();
    if (tags.isEmpty()) {
        QSKIP("The file system keeps no extended attributes here.");
    }
    QCOMPARE(tags, QStringList{QStringLiteral("red")});
    // The selection is still there for the next label.
    QTRY_COMPARE(window.activeViewContainer()->view()->selectedItemsCount(), 1);
    // And "No Color Label" takes it off again.
    labels->menu()->actions().last()->trigger();
    QVERIFY(KFileMetaData::UserMetaData(labeled).tags().isEmpty());
}

void DolphinCommanderFeaturesTest::testToDosFileViewsAndLayoutsWork()
{
    TestDir dir;
    dir.createFile("buy milk.2do", "milk");
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    KActionCollection *actions = window.actionCollection();
    window.openDirectories({dir.url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    DolphinView *view = window.activeViewContainer()->view();
    QTRY_COMPARE(view->itemsCount(), 1);

    // A to-do is marked done with the extension .2dx, and open again with .2do.
    view->selectAll();
    QTRY_COMPARE(view->selectedItemsCount(), 1);
    actions->action(QStringLiteral("toggle_todo_done"))->trigger();
    QVERIFY(QFile::exists(dir.path() + QStringLiteral("/buy milk.2dx")));
    QVERIFY(!QFile::exists(dir.path() + QStringLiteral("/buy milk.2do")));

    // The named file views set the view mode and the previews.
    auto *fileViews = qobject_cast<KActionMenu *>(actions->action(QStringLiteral("file_views")));
    QVERIFY(fileViews);
    const auto applyView = [&](const QString &name) {
        for (QAction *action : fileViews->menu()->actions()) {
            if (action->text() == name) {
                action->trigger();
                return true;
            }
        }
        return false;
    };
    QVERIFY(applyView(QStringLiteral("Name Only")));
    QTRY_COMPARE(window.activeViewContainer()->view()->viewMode(), DolphinView::CompactView);
    QVERIFY(applyView(QStringLiteral("Thumbnail Grid")));
    QTRY_COMPARE(window.activeViewContainer()->view()->viewMode(), DolphinView::IconsView);
    QVERIFY(window.activeViewContainer()->view()->previewsShown());
    QVERIFY(applyView(QStringLiteral("Thumbs+Details")));
    QTRY_COMPARE(window.activeViewContainer()->view()->viewMode(), DolphinView::DetailsView);
    QVERIFY(window.activeViewContainer()->view()->previewsShown());
    QVERIFY(applyView(QStringLiteral("Detailed")));
    QVERIFY(window.activeViewContainer()->view()->visibleRoles().contains("creationtime"));
    QVERIFY(applyView(QStringLiteral("Default")));
    QTRY_COMPARE(window.activeViewContainer()->view()->viewMode(), DolphinView::DetailsView);
    QVERIFY(!window.activeViewContainer()->view()->previewsShown());

    // The layouts: Classic shows the information panel, Standard hides it, Columns switches to the columns view.
    auto *layouts = qobject_cast<KActionMenu *>(actions->action(QStringLiteral("commander_layouts")));
    QVERIFY(layouts);
    // Without Baloo there is no information panel: the layouts then only differ in the sides and the columns.
    QAction *infoPanel = actions->action(QStringLiteral("show_information_panel"));
    const QList<QAction *> layoutActions = layouts->menu()->actions();
    QCOMPARE(layoutActions.size(), 3);
    layoutActions.at(0)->trigger(); // Classic
    QVERIFY(!infoPanel || infoPanel->isChecked());
    layoutActions.at(1)->trigger(); // Standard
    QVERIFY(!infoPanel || !infoPanel->isChecked());
    layoutActions.at(2)->trigger(); // Columns
    QTRY_VERIFY(qobject_cast<DolphinColumnsView *>(window.activeViewContainer()->view()));
}

void DolphinCommanderFeaturesTest::testThePasteAndQueueActionsWork()
{
    TestDir dir;
    dir.createFile("keep");
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    KActionCollection *actions = window.actionCollection();
    window.openDirectories({dir.url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    QTRY_COMPARE(window.activeViewContainer()->view()->itemsCount(), 1);

    // Paste Clipboard as File makes a dated .txt of the text that was copied.
    QApplication::clipboard()->setText(QStringLiteral("remember this"));
    actions->action(QStringLiteral("paste_clipboard_as_file"))->trigger();
    const QStringList made = QDir(dir.path()).entryList({QStringLiteral("*.txt")});
    QCOMPARE(made.size(), 1);
    QFile file(dir.path() + QLatin1Char('/') + made.first());
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), QByteArray("remember this"));

    // The queue switch turns JobQueue on and off.
    QAction *queue = actions->action(QStringLiteral("queue_jobs"));
    QVERIFY(queue->isCheckable());
    queue->setChecked(false);
    QVERIFY(!JobQueue::isEnabled());
    queue->setChecked(true);
    QVERIFY(JobQueue::isEnabled());

    // New Tab from Clipboard Path opens a tab for the folder on the clipboard.
    QTemporaryDir other;
    QVERIFY(other.isValid());
    const int tabsBefore = window.findChildren<DolphinTabWidget *>().first()->count() + window.findChildren<DolphinTabWidget *>().last()->count();
    QApplication::clipboard()->setText(other.path());
    actions->action(QStringLiteral("new_tab_from_clipboard"))->trigger();
    const int tabsAfter = window.findChildren<DolphinTabWidget *>().first()->count() + window.findChildren<DolphinTabWidget *>().last()->count();
    QCOMPARE(tabsAfter, tabsBefore + 1);
}

void DolphinCommanderFeaturesTest::testSelectingByPatternAndTheColumnsToggle()
{
    TestDir dir;
    dir.createFiles({QStringLiteral("a.jpg"), QStringLiteral("b.jpg"), QStringLiteral("c.png")});
    QString pattern;
    QTimer answerer;
    answerer.setInterval(100);
    connect(&answerer, &QTimer::timeout, this, [&]() {
        // The pattern dialog gets its answer; any other dialog is closed.
        if (auto *input = qobject_cast<QInputDialog *>(QApplication::activeModalWidget())) {
            input->setTextValue(pattern);
            input->accept();
        } else if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    answerer.start();
    DolphinMainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    KActionCollection *actions = window.actionCollection();
    window.openDirectories({dir.url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    QTRY_COMPARE(window.activeViewContainer()->view()->itemsCount(), 3);

    pattern = QStringLiteral("*.jpg");
    actions->action(QStringLiteral("select_by_pattern"))->trigger();
    QTRY_COMPARE(window.activeViewContainer()->view()->selectedItemsCount(), 2);
    pattern = QStringLiteral("a*");
    actions->action(QStringLiteral("deselect_by_pattern"))->trigger();
    QTRY_COMPARE(window.activeViewContainer()->view()->selectedItemsCount(), 1);
    QCOMPARE(window.activeViewContainer()->view()->selectedItems().first().name(), QStringLiteral("b.jpg"));

    // The toggle goes to the Miller columns and back to the details.
    QCOMPARE(window.activeViewContainer()->view()->viewMode(), DolphinView::DetailsView);
    actions->action(QStringLiteral("toggle_columns_view"))->trigger();
    QTRY_VERIFY(qobject_cast<DolphinColumnsView *>(window.activeViewContainer()->view()));
    actions->action(QStringLiteral("toggle_columns_view"))->trigger();
    QTRY_VERIFY(!qobject_cast<DolphinColumnsView *>(window.activeViewContainer()->view()));
    QCOMPARE(window.activeViewContainer()->view()->viewMode(), DolphinView::DetailsView);
    answerer.stop();
}

void DolphinCommanderFeaturesTest::testTheDialogsOfTheToolsShowTheirResults()
{
    TestDir dir;
    dir.createFile("same1.txt", "twin");
    dir.createFile("same2.txt", "twin");
    dir.createFile("folder/inside.bin", "12345678");
    QImage image(3, 3, QImage::Format_RGB32);
    image.fill(Qt::green);
    QVERIFY(image.save(dir.path() + QStringLiteral("/pic.png")));

    QTimer answerer;
    answerer.setInterval(100);
    connect(&answerer, &QTimer::timeout, this, [&]() {
        if (auto *input = qobject_cast<QInputDialog *>(QApplication::activeModalWidget())) {
            input->setTextValue(QStringLiteral("jpg"));
            input->accept();
        } else if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    answerer.start();
    DolphinMainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    KActionCollection *actions = window.actionCollection();
    window.openDirectories({dir.url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    DolphinView *view = window.activeViewContainer()->view();
    QTRY_COMPARE(view->itemsCount(), 4);

    // Folder Sizes: the dialog lists the folder with its size, worked out in the background.
    actions->action(QStringLiteral("folder_sizes"))->trigger();
    FolderSizesDialog *sizes = nullptr;
    QTRY_VERIFY((sizes = [&]() -> FolderSizesDialog * {
        for (QWidget *top : QApplication::topLevelWidgets()) {
            if (auto *found = qobject_cast<FolderSizesDialog *>(top)) {
                return found;
            }
        }
        return nullptr;
    }()));
    auto *table = sizes->findChild<QTableWidget *>();
    QVERIFY(table);
    QTRY_VERIFY(table->rowCount() == 1 && table->item(0, 1) && table->item(0, 1)->data(Qt::UserRole).toLongLong() == 8);
    QCOMPARE(table->item(0, 0)->text(), QStringLiteral("folder"));
    sizes->close();

    // Find Duplicate Files: the dialog lists the two copies as one group.
    actions->action(QStringLiteral("find_duplicates"))->trigger();
    DuplicateFinderDialog *finder = nullptr;
    QTRY_VERIFY((finder = [&]() -> DuplicateFinderDialog * {
        for (QWidget *top : QApplication::topLevelWidgets()) {
            if (auto *found = qobject_cast<DuplicateFinderDialog *>(top)) {
                return found;
            }
        }
        return nullptr;
    }()));
    auto *tree = finder->findChild<QTreeWidget *>();
    QVERIFY(tree);
    QTRY_COMPARE(tree->topLevelItemCount(), 1);
    QCOMPARE(tree->topLevelItem(0)->childCount(), 2);
    finder->close();

    // Convert Images: the selected picture is saved again as a .jpg.
    view->selectAll();
    QTRY_COMPARE(view->selectedItemsCount(), 4);
    actions->action(QStringLiteral("convert_images"))->trigger();
    QTRY_VERIFY(QFile::exists(dir.path() + QStringLiteral("/pic.jpg")));
    answerer.stop();
}

void DolphinCommanderFeaturesTest::testFoldersCanAlwaysBeSortedByName()
{
    TestDir dir;
    const QDateTime now = QDateTime::currentDateTime();
    dir.createDir(QStringLiteral("alpha"), now.addDays(-10));
    dir.createDir(QStringLiteral("zulu"), now.addDays(-5));
    dir.createDir(QStringLiteral("mike"), now.addDays(-1));
    DolphinViewContainer container(dir.url(), nullptr);
    container.show();
    QTRY_COMPARE(container.view()->itemsCount(), 3);
    const auto names = [&]() {
        QStringList result;
        for (const KFileItem &item : container.view()->items()) {
            result << item.name();
        }
        return result;
    };
    container.view()->setSortRole("modificationtime");
    container.view()->setSortOrder(Qt::DescendingOrder);
    QTRY_COMPARE(names(), (QStringList{QStringLiteral("mike"), QStringLiteral("zulu"), QStringLiteral("alpha")}));

    KFileItemModel::setFoldersAlwaysSortedByName(true);
    container.view()->setSortOrder(Qt::AscendingOrder);
    container.view()->setSortOrder(Qt::DescendingOrder);
    QTRY_COMPARE(names(), (QStringList{QStringLiteral("alpha"), QStringLiteral("mike"), QStringLiteral("zulu")}));
    KFileItemModel::setFoldersAlwaysSortedByName(false);
}

void DolphinCommanderFeaturesTest::testTheNotificationsPanelListsTheMessages()
{
    TestDir dir;
    dir.createFile("x");
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openDirectories({dir.url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    auto *list = window.findChild<QListWidget *>(QStringLiteral("notificationsList"));
    QVERIFY(list);
    QAction *panel = window.actionCollection()->action(QStringLiteral("show_notifications_panel"));
    QVERIFY(panel);
    // The window remembers whether the panel was open the last time (an earlier run of the tests may have left it open).
    if (list->isVisible()) {
        panel->trigger();
    }
    QVERIFY(!list->isVisible());
    panel->trigger();
    QTRY_VERIFY(list->isVisible());

    const int before = list->count();
    window.activeViewContainer()->showMessage(QStringLiteral("a message for the panel"), KMessageWidget::Information);
    QCOMPARE(list->count(), before + 1);
    QVERIFY(list->item(0)->text().endsWith(QStringLiteral("a message for the panel")));
}

void DolphinCommanderFeaturesTest::testAToDoIsCheckedOffByClickingItsCheckbox()
{
    TestDir dir;
    dir.createFile("walk the dog.2do", "dog");
    DolphinViewContainer container(dir.url(), nullptr);
    container.resize(700, 400);
    container.show();
    QVERIFY(QTest::qWaitForWindowExposed(&container));
    QTRY_COMPARE(container.view()->itemsCount(), 1);
    QTest::qWait(500); // UNAVOIDABLE: a grab shows what was painted; no signal says the checkbox was painted

    auto *list = container.view()->findChild<KItemListContainer *>();
    QVERIFY(list);
    auto *graphicsView = list->findChild<QGraphicsView *>();
    QVERIFY(graphicsView);
    const QRectF row = list->controller()->view()->itemRect(0);
    const QPointF box = KItemListWidget::todoCheckboxRect(row).center();
    // A click beside the checkbox does nothing.
    QTest::mouseClick(graphicsView->viewport(), Qt::LeftButton, Qt::NoModifier, graphicsView->mapFromScene(QPointF(row.left() + 30, row.center().y())));
    QVERIFY(QFile::exists(dir.path() + QStringLiteral("/walk the dog.2do")));
    // A checkbox is painted there: the pixels differ from the row of a file that is not a to-do, and from the checked one after the click.
    const QRect boxRect = graphicsView->mapFromScene(KItemListWidget::todoCheckboxRect(row)).boundingRect();
    const QImage open = graphicsView->viewport()->grab(boxRect).toImage();
    QTest::mouseClick(graphicsView->viewport(), Qt::LeftButton, Qt::NoModifier, graphicsView->mapFromScene(box));
    QTRY_VERIFY(QFile::exists(dir.path() + QStringLiteral("/walk the dog.2dx")));
    QVERIFY(!QFile::exists(dir.path() + QStringLiteral("/walk the dog.2do")));
    QTest::qWait(1000); // UNAVOIDABLE: a grab shows what was painted; no signal says the checkbox was painted
    const QImage done = graphicsView->viewport()->grab(boxRect).toImage();
    QVERIFY(open != done);
    // Neither is blank: both show a drawn box.
    const auto colors = [](const QImage &image) {
        QSet<QRgb> found;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                found.insert(image.pixel(x, y));
            }
        }
        return found.size();
    };
    QVERIFY2(colors(open) > 2 && colors(done) > 2, qPrintable(QStringLiteral("colors %1 and %2").arg(colors(open)).arg(colors(done))));
}

void DolphinCommanderFeaturesTest::testTheColorThemesRecolorTheProgram()
{
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    auto *themes = qobject_cast<KActionMenu *>(window.actionCollection()->action(QStringLiteral("color_theme")));
    QVERIFY(themes);
    const QList<QAction *> choices = themes->menu()->actions();
    QCOMPARE(choices.size(), 10); // the four themes, a separator, "Text and Icons…", saving and loading, "Style Sheet…" and "Custom Colors…"
    const QColor before = QApplication::palette().color(QPalette::Base);

    choices.at(2)->trigger(); // Dark
    QVERIFY(QApplication::palette().color(QPalette::Base).lightnessF() < 0.3);
    choices.at(1)->trigger(); // Light
    QVERIFY(QApplication::palette().color(QPalette::Base).lightnessF() > 0.9);
    choices.at(0)->trigger(); // Follow the desktop
    QCOMPARE(QApplication::palette().color(QPalette::Base), before);
    QCOMPARE(KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("Commander")).readEntry("ColorTheme"), QStringLiteral("system"));
}

void DolphinCommanderFeaturesTest::testItemScrollingStepsByRows()
{
    TestDir dir;
    for (int i = 0; i < 60; ++i) {
        dir.createFile(QStringLiteral("file %1").arg(i, 2, 10, QLatin1Char('0')));
    }
    DolphinViewContainer container(dir.url(), nullptr);
    container.resize(500, 300);
    container.show();
    QVERIFY(QTest::qWaitForWindowExposed(&container));
    QTRY_COMPARE(container.view()->itemsCount(), 60);
    auto *list = container.view()->findChild<KItemListContainer *>();
    QVERIFY(list);
    KItemListView *view = list->controller()->view();
    const qreal ofText = view->scrollSingleStep();
    KItemListView::setItemScrolling(true);
    const qreal ofRow = view->scrollSingleStep();
    KItemListView::setItemScrolling(false);
    QCOMPARE(ofRow, view->itemSize().height());
    QVERIFY(ofRow != ofText);
}

void DolphinCommanderFeaturesTest::testASavedFileViewKeepsTheColumnWidths()
{
    TestDir dir;
    dir.createFile("x");
    QTimer answerer;
    answerer.setInterval(100);
    connect(&answerer, &QTimer::timeout, this, [&]() {
        if (auto *input = qobject_cast<QInputDialog *>(QApplication::activeModalWidget())) {
            input->setTextValue(QStringLiteral("wide names"));
            input->accept();
        } else if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    answerer.start();
    DolphinMainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    KActionCollection *actions = window.actionCollection();
    window.openDirectories({dir.url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    QTRY_COMPARE(window.activeViewContainer()->view()->itemsCount(), 1);
    // Reading the settings again brings back what is stored: it has to be stored.
    GeneralSettings::setGlobalViewProps(false);
    GeneralSettings::self()->save();

    const int columns = window.activeViewContainer()->view()->visibleRoles().count();
    QVERIFY(columns >= 2);
    QList<int> wide;
    for (int i = 0; i < columns; ++i) {
        wide << 420 - i * 60;
    }
    {
        ViewProperties props(dir.url());
        props.setViewMode(DolphinView::DetailsView);
        props.setHeaderColumnWidths(wide);
        props.save();
    }
    QCOMPARE(ViewProperties(dir.url()).headerColumnWidths(), wide);
    actions->action(QStringLiteral("save_file_view"))->trigger();

    // Another set of widths is replaced by the saved view.
    {
        ViewProperties props(dir.url());
        props.setHeaderColumnWidths(QList<int>(columns, 100));
        props.save();
    }
    auto *fileViews = qobject_cast<KActionMenu *>(actions->action(QStringLiteral("file_views")));
    QVERIFY(fileViews);
    Q_EMIT fileViews->menu()->aboutToShow();
    QAction *saved = nullptr;
    for (QAction *action : fileViews->menu()->actions()) {
        if (action->text() == QStringLiteral("wide names")) {
            saved = action;
        }
    }
    QVERIFY(saved);
    saved->trigger();
    GeneralSettings::setGlobalViewProps(false);
    QCOMPARE(ViewProperties(dir.url()).headerColumnWidths(), wide);
    answerer.stop();
}

void DolphinCommanderFeaturesTest::testACustomThemeUsesTheColorsThatWereChosen()
{
    // Four colors are asked for in turn: the dialogs are answered with these.
    const QList<QColor> answers{QColor(10, 20, 30), QColor(200, 210, 220), QColor(1, 2, 3), QColor(250, 0, 0)};
    int answered = 0;
    QTimer answerer;
    answerer.setInterval(100);
    connect(&answerer, &QTimer::timeout, this, [&]() {
        if (auto *dialog = qobject_cast<QColorDialog *>(QApplication::activeModalWidget())) {
            dialog->setCurrentColor(answers.at(qMin(answered, 3)));
            ++answered;
            dialog->accept();
        } else if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    answerer.start();
    DolphinMainWindow window;
    auto *themes = qobject_cast<KActionMenu *>(window.actionCollection()->action(QStringLiteral("color_theme")));
    QVERIFY(themes);
    const QColor before = QApplication::palette().color(QPalette::Base);
    QAction *custom = themes->menu()->actions().last();
    QCOMPARE(custom->text(), QStringLiteral("Custom Colors…"));
    custom->trigger();
    QCOMPARE(answered, 4);
    QCOMPARE(QApplication::palette().color(QPalette::Window), answers.at(0));
    QCOMPARE(QApplication::palette().color(QPalette::Base), answers.at(1));
    QCOMPARE(QApplication::palette().color(QPalette::Text), answers.at(2));
    QCOMPARE(QApplication::palette().color(QPalette::Highlight), answers.at(3));
    QCOMPARE(KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("Commander")).readEntry("ColorTheme"), QStringLiteral("custom"));
    // Back to the desktop's colors for the tests that follow.
    themes->menu()->actions().first()->trigger();
    QCOMPARE(QApplication::palette().color(QPalette::Base), before);
    answerer.stop();
}

void DolphinCommanderFeaturesTest::testTheFileViewDesignerEditsAndAppliesAView()
{
    // The dialog on its own: the shown columns come first and moving and ticking change what it answers.
    // It is gone before the one of the menu is looked for among the windows of the program.
    {
        FileViewDesignerDialog standalone({"text", "size", "modificationtime"}, {300, 80, 150}, nullptr);
        QCOMPARE(standalone.roles(), (QList<QByteArray>{"text", "size", "modificationtime"}));
        QCOMPARE(standalone.widths(), (QList<int>{300, 80, 150}));
        auto *table = standalone.findChild<QTableWidget *>();
        QVERIFY(table);
        QVERIFY(table->rowCount() > 3);
        // The name stays first: it cannot be moved, nor can a column go above it.
        table->setCurrentCell(0, 1);
        const auto click = [&](QDialog &dialog, const QString &text) {
            for (QPushButton *button : dialog.findChildren<QPushButton *>()) {
                if (button->text() == text) {
                    button->click();
                }
            }
        };
        click(standalone, QStringLiteral("Move Down"));
        QCOMPARE(standalone.roles(), (QList<QByteArray>{"text", "size", "modificationtime"}));
        table->setCurrentCell(1, 1);
        click(standalone, QStringLiteral("Move Up"));
        QCOMPARE(standalone.roles(), (QList<QByteArray>{"text", "size", "modificationtime"}));
        table->setCurrentCell(1, 1);
        click(standalone, QStringLiteral("Move Down"));
        QCOMPARE(standalone.roles(), (QList<QByteArray>{"text", "modificationtime", "size"}));
        QCOMPARE(standalone.widths(), (QList<int>{300, 150, 80})); // the widths go with their columns
        table->item(2, 0)->setCheckState(Qt::Unchecked);
        QCOMPARE(standalone.roles(), (QList<QByteArray>{"text", "modificationtime"}));
        for (QCheckBox *box : standalone.findChildren<QCheckBox *>()) {
            box->setChecked(true);
        }
        QVERIFY(standalone.widths().isEmpty());
    }

    // From the menu: the designer's answer is applied to the view and can be kept under a name.
    TestDir dir;
    dir.createFile("x");
    // The folder has its own view properties, with the usual columns, whatever other runs left behind.
    GeneralSettings::setGlobalViewProps(false);
    GeneralSettings::self()->save();
    {
        ViewProperties props(dir.url());
        props.setViewMode(DolphinView::DetailsView);
        props.setVisibleRoles({"text", "size", "modificationtime"});
        props.save();
    }
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openDirectories({dir.url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    QTRY_COMPARE(window.activeViewContainer()->view()->itemsCount(), 1);
    GeneralSettings::setGlobalViewProps(false);
    GeneralSettings::self()->save();
    window.activeViewContainer()->view()->setVisibleRoles({"text", "size", "modificationtime"});
    QTRY_COMPARE(window.activeViewContainer()->view()->visibleRoles(), (QList<QByteArray>{"text", "size", "modificationtime"}));

    window.actionCollection()->action(QStringLiteral("design_file_view"))->trigger();
    FileViewDesignerDialog *designer = nullptr;
    QTRY_VERIFY((designer = [&]() -> FileViewDesignerDialog * {
        for (QWidget *top : QApplication::topLevelWidgets()) {
            if (auto *found = qobject_cast<FileViewDesignerDialog *>(top)) {
                return found;
            }
        }
        return nullptr;
    }()));
    auto *rows = designer->findChild<QTableWidget *>();
    QVERIFY(rows);
    // Swap the two columns after the name and drop the last: the rows start with the columns the view shows.
    const QList<QByteArray> start = designer->roles();
    QVERIFY2(start.size() >= 3,
             qPrintable(QStringLiteral("shown %1; view %2")
                            .arg(QString::fromLatin1(start.join(',')), QString::fromLatin1(window.activeViewContainer()->view()->visibleRoles().join(',')))));
    QCOMPARE(start.first(), QByteArray("text"));
    rows->setCurrentCell(2, 1);
    for (QPushButton *button : designer->findChildren<QPushButton *>()) {
        if (button->text() == QStringLiteral("Move Up")) {
            button->click();
        }
    }
    rows->item(2, 0)->setCheckState(Qt::Unchecked);
    for (QCheckBox *box : designer->findChildren<QCheckBox *>()) {
        box->setChecked(false);
    }
    // The rows are now name, the former third column, the former second one, ...: the one dropped is the former second.
    for (int row = 0; row < rows->rowCount(); ++row) {
        static_cast<QSpinBox *>(rows->cellWidget(row, 2))->setValue(200 + row);
    }
    designer->findChild<QLineEdit *>()->setText(QStringLiteral("size first"));
    const QList<QByteArray> expectedRoles = designer->roles();
    const QList<int> expectedWidths = designer->widths();
    QCOMPARE(expectedRoles, (QList<QByteArray>{start.at(0), start.at(2)}));
    QCOMPARE(expectedWidths.size(), 2);
    designer->accept();

    QTRY_COMPARE(window.activeViewContainer()->view()->visibleRoles(), expectedRoles);
    GeneralSettings::setGlobalViewProps(false);
    QCOMPARE(ViewProperties(dir.url()).headerColumnWidths(), expectedWidths);
    const QStringList saved = KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("Commander FileViews")).readEntry("size first", QStringList());
    QVERIFY(!saved.isEmpty());
    QVERIFY(saved.contains(QString::fromLatin1(start.at(2))));
}

void DolphinCommanderFeaturesTest::testColumnsCanBeHiddenWhenTheViewIsNarrow()
{
    TestDir dir;
    dir.createFile("x");
    GeneralSettings::setGlobalViewProps(false);
    GeneralSettings::self()->save();
    {
        ViewProperties props(dir.url());
        props.setViewMode(DolphinView::DetailsView);
        props.setVisibleRoles({"text", "size", "modificationtime", "type"});
        props.save();
    }
    DolphinViewContainer container(dir.url(), nullptr);
    container.resize(1000, 300);
    container.show();
    QVERIFY(QTest::qWaitForWindowExposed(&container));
    QTRY_COMPARE(container.view()->itemsCount(), 1);
    auto *list = container.view()->findChild<KItemListContainer *>();
    QVERIFY(list);
    const auto shown = [&]() {
        return list->controller()->view()->visibleRoles().count();
    };
    QTRY_COMPARE(shown(), 4);

    DolphinView::setHideColumnsWhenNarrow(true);
    container.view()->updateResponsiveColumns();
    QTRY_COMPARE(shown(), 4); // 1000 pixels are enough for all of them
    container.resize(520, 300);
    QTRY_COMPARE(shown(), 2); // the name and one more
    container.resize(300, 300);
    QTRY_COMPARE(shown(), 1); // only the name
    // The folder's own settings still have all the columns.
    QCOMPARE(ViewProperties(dir.url()).visibleRoles().count(), 4);
    container.resize(1000, 300);
    QTRY_COMPARE(shown(), 4);
    DolphinView::setHideColumnsWhenNarrow(false);
    container.resize(300, 300);
    QTRY_COMPARE(shown(), 4); // and with the setting off, nothing is hidden
}

void DolphinCommanderFeaturesTest::testEachColumnCanHaveItsOwnHideWidth()
{
    TestDir dir;
    dir.createFile("x");
    GeneralSettings::setGlobalViewProps(false);
    GeneralSettings::self()->save();
    {
        ViewProperties props(dir.url());
        props.setViewMode(DolphinView::DetailsView);
        props.setVisibleRoles({"text", "size", "modificationtime", "type"});
        props.save();
    }
    DolphinViewContainer container(dir.url(), nullptr);
    container.resize(1000, 300);
    container.show();
    QVERIFY(QTest::qWaitForWindowExposed(&container));
    QTRY_COMPARE(container.view()->itemsCount(), 1);
    auto *list = container.view()->findChild<KItemListContainer *>();
    QVERIFY(list);
    const auto shown = [&]() {
        return list->controller()->view()->visibleRoles();
    };
    QTRY_COMPARE(shown().count(), 4);

    // The dialog asks for the thresholds and answers with them by column.
    FileViewDesignerDialog designer({"text", "size", "modificationtime", "type"}, {}, nullptr);
    designer.setHideBelow({{"size", 900}, {"type", 400}});
    QCOMPARE(designer.hideBelow(), (QList<int>{0, 900, 0, 400}));

    // The type is to stay down to 400 pixels, the size is dropped under 900, the date follows the automatic rule.
    DolphinView::setColumnHideThresholds({{"size", 900}, {"type", 400}});
    DolphinView::setHideColumnsWhenNarrow(true);
    container.view()->updateResponsiveColumns();
    QTRY_COMPARE(shown(), (QList<QByteArray>{"text", "size", "modificationtime", "type"}));
    container.resize(700, 300);
    QTRY_COMPARE(shown(), (QList<QByteArray>{"text", "modificationtime", "type"}));
    container.resize(380, 300);
    QTRY_COMPARE(shown(), (QList<QByteArray>{"text"}));
    DolphinView::setColumnHideThresholds({});
    DolphinView::setHideColumnsWhenNarrow(false);
}

void DolphinCommanderFeaturesTest::testTheTextSizeAndIconThemeCanBeChosen()
{
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    const QFont before = QApplication::font();
    const QString iconThemeBefore = QIcon::themeName();

    // The text size of the whole program follows the dialog.
    QTimer answerer;
    answerer.setInterval(100);
    connect(&answerer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            if (auto *size = modal->findChild<QSpinBox *>(QStringLiteral("fontPointSize"))) {
                size->setValue(17);
                static_cast<QDialog *>(modal)->accept();
            }
        }
    });
    answerer.start();
    auto *themes = qobject_cast<KActionMenu *>(window.actionCollection()->action(QStringLiteral("color_theme")));
    QVERIFY(themes);
    QAction *textAndIcons = nullptr;
    for (QAction *action : themes->menu()->actions()) {
        if (action->text() == QStringLiteral("Text and Icons…")) {
            textAndIcons = action;
        }
    }
    QVERIFY(textAndIcons);
    textAndIcons->trigger();
    answerer.stop();
    QCOMPARE(QApplication::font().pointSize(), 17);
    QCOMPARE(KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("Commander")).readEntry("FontPointSize", 0), 17);

    // A named icon theme is set, and "the desktop's" puts the first one back.
    QMetaObject::invokeMethod(&window, "applyTextAndIcons", Qt::DirectConnection, Q_ARG(int, 0), Q_ARG(QString, QStringLiteral("hicolor")));
    QCOMPARE(QIcon::themeName(), QStringLiteral("hicolor"));
    QCOMPARE(QApplication::font().pointSize(), before.pointSize());
    QMetaObject::invokeMethod(&window, "applyTextAndIcons", Qt::DirectConnection, Q_ARG(int, 0), Q_ARG(QString, QString()));
    QCOMPARE(QIcon::themeName(), iconThemeBefore);
}

void DolphinCommanderFeaturesTest::testAThemeCanBeSavedToAFileAndLoadedAgain()
{
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.path() + QStringLiteral("/mine.theme");
    const QColor before = QApplication::palette().color(QPalette::Base);

    // A theme of four chosen colors and a text size...
    KConfigGroup group(KSharedConfig::openConfig(), QStringLiteral("Commander"));
    group.writeEntry("CustomTheme", QStringList{QStringLiteral("#0a141e"), QStringLiteral("#c8d2dc"), QStringLiteral("#010203"), QStringLiteral("#fa0000")});
    QMetaObject::invokeMethod(&window, "applyTextAndIcons", Qt::DirectConnection, Q_ARG(int, 15), Q_ARG(QString, QString()));
    QMetaObject::invokeMethod(&window, "applyColorTheme", Qt::DirectConnection, Q_ARG(QString, QStringLiteral("custom")));
    bool saved = false;
    QMetaObject::invokeMethod(&window, "exportTheme", Qt::DirectConnection, Q_RETURN_ARG(bool, saved), Q_ARG(QString, path));
    QVERIFY(saved);
    QVERIFY(QFile::exists(path));

    // ...is gone when the desktop's look is chosen...
    QMetaObject::invokeMethod(&window, "applyTextAndIcons", Qt::DirectConnection, Q_ARG(int, 0), Q_ARG(QString, QString()));
    QMetaObject::invokeMethod(&window, "applyColorTheme", Qt::DirectConnection, Q_ARG(QString, QStringLiteral("system")));
    group.writeEntry("CustomTheme", QStringList());
    QCOMPARE(QApplication::palette().color(QPalette::Base), before);

    // ...and comes back from the file.
    bool loaded = false;
    QMetaObject::invokeMethod(&window, "importTheme", Qt::DirectConnection, Q_RETURN_ARG(bool, loaded), Q_ARG(QString, path));
    QVERIFY(loaded);
    QCOMPARE(QApplication::palette().color(QPalette::Base), QColor(QStringLiteral("#c8d2dc")));
    QCOMPARE(QApplication::palette().color(QPalette::Highlight), QColor(QStringLiteral("#fa0000")));
    QCOMPARE(QApplication::font().pointSize(), 15);

    // A file that is not a theme is refused.
    QFile other(dir.path() + QStringLiteral("/other.txt"));
    QVERIFY(other.open(QIODevice::WriteOnly));
    other.write("nothing here");
    other.close();
    bool refused = true;
    QMetaObject::invokeMethod(&window, "importTheme", Qt::DirectConnection, Q_RETURN_ARG(bool, refused), Q_ARG(QString, other.fileName()));
    QVERIFY(!refused);

    // Back to the desktop's look for the tests that follow.
    QMetaObject::invokeMethod(&window, "applyTextAndIcons", Qt::DirectConnection, Q_ARG(int, 0), Q_ARG(QString, QString()));
    QMetaObject::invokeMethod(&window, "applyColorTheme", Qt::DirectConnection, Q_ARG(QString, QStringLiteral("system")));
    QCOMPARE(QApplication::palette().color(QPalette::Base), before);
}

void DolphinCommanderFeaturesTest::testAStyleSheetRestylesTheProgramAndTravelsWithTheTheme()
{
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    const QString style = QStringLiteral("QLabel#styled { color: #ff0000; }");

    // The dialog's text is the style sheet of the program.
    QTimer answerer;
    answerer.setInterval(100);
    connect(&answerer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            if (auto *editor = modal->findChild<QPlainTextEdit *>(QStringLiteral("styleSheetEditor"))) {
                editor->setPlainText(style);
                static_cast<QDialog *>(modal)->accept();
            }
        }
    });
    answerer.start();
    auto *themes = qobject_cast<KActionMenu *>(window.actionCollection()->action(QStringLiteral("color_theme")));
    QVERIFY(themes);
    QAction *styleAction = nullptr;
    for (QAction *action : themes->menu()->actions()) {
        if (action->text() == QStringLiteral("Style Sheet…")) {
            styleAction = action;
        }
    }
    QVERIFY(styleAction);
    styleAction->trigger();
    answerer.stop();
    QCOMPARE(qApp->styleSheet(), style);

    // A widget of the program takes the style.
    QLabel label(QStringLiteral("hello"));
    label.setObjectName(QStringLiteral("styled"));
    label.show();
    QVERIFY(QTest::qWaitForWindowExposed(&label));
    QCOMPARE(label.palette().color(QPalette::WindowText), QColor(QStringLiteral("#ff0000")));
    QCOMPARE(label.grab().toImage().isNull(), false);

    // It goes into a theme file and comes back out of it.
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.path() + QStringLiteral("/styled.theme");
    bool saved = false;
    QMetaObject::invokeMethod(&window, "exportTheme", Qt::DirectConnection, Q_RETURN_ARG(bool, saved), Q_ARG(QString, path));
    QVERIFY(saved);
    QMetaObject::invokeMethod(&window, "applyStyleSheet", Qt::DirectConnection, Q_ARG(QString, QString()));
    QVERIFY(qApp->styleSheet().isEmpty());
    bool loaded = false;
    QMetaObject::invokeMethod(&window, "importTheme", Qt::DirectConnection, Q_RETURN_ARG(bool, loaded), Q_ARG(QString, path));
    QVERIFY(loaded);
    QCOMPARE(qApp->styleSheet(), style);

    QMetaObject::invokeMethod(&window, "applyStyleSheet", Qt::DirectConnection, Q_ARG(QString, QString()));
    QMetaObject::invokeMethod(&window, "applyColorTheme", Qt::DirectConnection, Q_ARG(QString, QStringLiteral("system")));
}

void DolphinCommanderFeaturesTest::testTheQuickViewStepsWithTheUpAndDownKeys()
{
    TestDir dir;
    dir.createFiles({QStringLiteral("a.txt"), QStringLiteral("b.txt"), QStringLiteral("c.txt")});
    dir.createDir(QStringLiteral("d-folder"));
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openDirectories({dir.url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    DolphinView *view = window.activeViewContainer()->view();
    QTRY_COMPARE(view->itemsCount(), 4);

    view->selectOnlyItemsNamed({QStringLiteral("b.txt")});
    QTRY_COMPARE(view->selectedItemsCount(), 1);
    window.actionCollection()->action(QStringLiteral("quick_view"))->trigger();
    QuickViewDialog *quick = window.findChild<QuickViewDialog *>();
    QVERIFY(quick);
    QTRY_COMPARE(quick->shownName(), QStringLiteral("b.txt"));

    QTest::keyClick(quick, Qt::Key_Down);
    QTRY_COMPARE(quick->shownName(), QStringLiteral("c.txt"));
    QTRY_COMPARE(view->selectedItems().first().name(), QStringLiteral("c.txt"));
    // After the last file there is nothing; the folder is not shown.
    QTest::keyClick(quick, Qt::Key_Down);
    QCOMPARE(quick->shownName(), QStringLiteral("c.txt"));
    QTest::keyClick(quick, Qt::Key_Up);
    QTRY_COMPARE(quick->shownName(), QStringLiteral("b.txt"));
    QTest::keyClick(quick, Qt::Key_Up);
    QTRY_COMPARE(quick->shownName(), QStringLiteral("a.txt"));
    QTest::keyClick(quick, Qt::Key_Escape);
    QVERIFY(!quick->isVisible());
}

void DolphinCommanderFeaturesTest::testAViewDesignGoesToAFileAndComesBack()
{
    TestDir dir;
    dir.createFile("x");
    GeneralSettings::setGlobalViewProps(false);
    GeneralSettings::self()->save();
    {
        ViewProperties props(dir.url());
        props.setViewMode(DolphinView::DetailsView);
        props.setVisibleRoles({"text", "size", "modificationtime"});
        props.setHeaderColumnWidths({310, 90, 170});
        props.save();
    }
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openDirectories({dir.url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    QTRY_COMPARE(window.activeViewContainer()->view()->itemsCount(), 1);
    GeneralSettings::setGlobalViewProps(false);
    GeneralSettings::self()->save();

    QTemporaryDir files;
    QVERIFY(files.isValid());
    const QString path = files.path() + QStringLiteral("/mine.json");
    bool saved = false;
    QMetaObject::invokeMethod(&window, "exportViewDesign", Qt::DirectConnection, Q_RETURN_ARG(bool, saved), Q_ARG(QString, path));
    QVERIFY(saved);
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QJsonObject design = QJsonDocument::fromJson(file.readAll()).object();
    QCOMPARE(design.value(QStringLiteral("mode")).toString(), QStringLiteral("details"));
    QCOMPARE(design.value(QStringLiteral("roles")).toArray().size(), 3);
    QCOMPARE(design.value(QStringLiteral("widths")).toArray().at(0).toInt(), 310);

    // Another folder takes the design from the file.
    TestDir other;
    other.createFile("y");
    {
        ViewProperties props(other.url());
        props.setViewMode(DolphinView::DetailsView);
        props.setVisibleRoles({"text", "type"});
        props.save();
    }
    window.openDirectories({other.url().toString()}, false);
    QTRY_COMPARE(window.activeViewContainer()->url().adjusted(QUrl::StripTrailingSlash).path(), other.url().adjusted(QUrl::StripTrailingSlash).path());
    QTRY_COMPARE(window.activeViewContainer()->view()->itemsCount(), 1);
    GeneralSettings::setGlobalViewProps(false);
    GeneralSettings::self()->save();
    bool loaded = false;
    QMetaObject::invokeMethod(&window, "importViewDesign", Qt::DirectConnection, Q_RETURN_ARG(bool, loaded), Q_ARG(QString, path));
    QVERIFY(loaded);
    QTRY_COMPARE(window.activeViewContainer()->view()->visibleRoles(), (QList<QByteArray>{"text", "size", "modificationtime"}));
    GeneralSettings::setGlobalViewProps(false);
    QCOMPARE(ViewProperties(other.url()).headerColumnWidths(), (QList<int>{310, 90, 170}));

    // A file that is no design is refused.
    QFile nonsense(files.path() + QStringLiteral("/nonsense.json"));
    QVERIFY(nonsense.open(QIODevice::WriteOnly));
    nonsense.write("{\"a\": 1}");
    nonsense.close();
    bool refused = true;
    QMetaObject::invokeMethod(&window, "importViewDesign", Qt::DirectConnection, Q_RETURN_ARG(bool, refused), Q_ARG(QString, nonsense.fileName()));
    QVERIFY(!refused);
}

void DolphinCommanderFeaturesTest::testTheFirstStartAsksForALayoutAndATheme()
{
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    // The dialog is answered with the Dark theme and the Columns layout.
    QTimer answerer;
    answerer.setInterval(100);
    connect(&answerer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            if (auto *theme = modal->findChild<QComboBox *>(QStringLiteral("firstTheme"))) {
                theme->setCurrentIndex(theme->findData(QStringLiteral("dark")));
                modal->findChild<QComboBox *>(QStringLiteral("firstLayout"))->setCurrentIndex(1);
                static_cast<QDialog *>(modal)->accept();
            }
        }
    });
    answerer.start();
    const QColor before = QApplication::palette().color(QPalette::Base);
    KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("Commander")).writeEntry("FirstStartDone", false);
    QMetaObject::invokeMethod(&window, "askFirstStartChoices", Qt::DirectConnection);
    answerer.stop();
    QVERIFY(QApplication::palette().color(QPalette::Base).lightnessF() < 0.3);
    QVERIFY(KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("Commander")).readEntry("FirstStartDone", false));
    QCOMPARE(KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("Commander")).readEntry("ColorTheme"), QStringLiteral("dark"));
    QMetaObject::invokeMethod(&window, "applyColorTheme", Qt::DirectConnection, Q_ARG(QString, QStringLiteral("system")));
    QCOMPARE(QApplication::palette().color(QPalette::Base), before);
}

void DolphinCommanderFeaturesTest::testADesignCanBeTriedWithoutSavingIt()
{
    TestDir dir;
    dir.createFile("x");
    GeneralSettings::setGlobalViewProps(false);
    GeneralSettings::self()->save();
    {
        ViewProperties props(dir.url());
        props.setViewMode(DolphinView::DetailsView);
        props.setVisibleRoles({"text", "size", "modificationtime"});
        props.save();
    }
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openDirectories({dir.url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    QTRY_COMPARE(window.activeViewContainer()->view()->itemsCount(), 1);
    GeneralSettings::setGlobalViewProps(false);
    GeneralSettings::self()->save();
    QTRY_COMPARE(window.activeViewContainer()->view()->visibleRoles(), (QList<QByteArray>{"text", "size", "modificationtime"}));

    window.actionCollection()->action(QStringLiteral("design_file_view"))->trigger();
    FileViewDesignerDialog *designer = nullptr;
    QTRY_VERIFY((designer = [&]() -> FileViewDesignerDialog * {
        for (QWidget *top : QApplication::topLevelWidgets()) {
            if (auto *found = qobject_cast<FileViewDesignerDialog *>(top)) {
                return found;
            }
        }
        return nullptr;
    }()));
    auto *rows = designer->findChild<QTableWidget *>();
    QVERIFY(rows);
    rows->item(2, 0)->setCheckState(Qt::Unchecked); // no date
    auto *apply = designer->findChild<QPushButton *>(QStringLiteral("applyWithoutSaving"));
    QVERIFY(apply);
    apply->click();

    // The view shows the design now (the list of the columns on screen), the folder's own settings are as they were.
    auto *list = window.activeViewContainer()->view()->findChild<KItemListContainer *>();
    QVERIFY(list);
    QTRY_COMPARE(list->controller()->view()->visibleRoles(), (QList<QByteArray>{"text", "size"}));
    GeneralSettings::setGlobalViewProps(false);
    QCOMPARE(ViewProperties(dir.url()).visibleRoles(), (QList<QByteArray>{"text", "size", "modificationtime"}));
}

void DolphinCommanderFeaturesTest::testClosingTheWindowCanOnlyHideIt()
{
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    DolphinMainWindow::pretendThereIsATray(true);
    QAction *keep = window.actionCollection()->action(QStringLiteral("keep_running_when_closed"));
    QVERIFY(keep);

    // Off: closing is closing.
    keep->setChecked(false);
    QVERIFY(!DolphinMainWindow::keepsRunningWhenClosed());
    window.close();
    QVERIFY(!window.isHiddenToTray());
    window.show();

    // On: closing hides the window and leaves it waiting in the tray.
    keep->setChecked(true);
    QVERIFY(DolphinMainWindow::keepsRunningWhenClosed());
    window.close();
    QVERIFY(window.isHiddenToTray());
    QVERIFY(window.isHidden());
    // The menu of the tray icon shows the window again, and Quit closes it for good.
    auto *tray = window.findChild<QSystemTrayIcon *>();
    QVERIFY(tray);
    QVERIFY(tray->contextMenu());
    const QList<QAction *> trayActions = tray->contextMenu()->actions();
    QCOMPARE(trayActions.size(), 2);
    trayActions.first()->trigger(); // Show
    QVERIFY(!window.isHiddenToTray());
    QVERIFY(window.isVisible());
    // The key that works from any program brings it back from the tray, or from being minimized.
    window.close();
    QVERIFY(window.isHiddenToTray());
    QAction *bringBack = window.actionCollection()->action(QStringLiteral("bring_window_back"));
    QVERIFY(bringBack);
    bringBack->trigger();
    QVERIFY(!window.isHiddenToTray());
    QVERIFY(window.isVisible());
    window.showMinimized();
    bringBack->trigger();
    QVERIFY(!window.isMinimized());

    window.close();
    QVERIFY(window.isHiddenToTray());
    trayActions.last()->trigger(); // Quit
    QVERIFY(!window.isHiddenToTray());

    keep->setChecked(false);
    DolphinMainWindow::pretendThereIsATray(false);
}

void DolphinCommanderFeaturesTest::testTheTextOfOfficeDocumentsIsShown()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const auto makeZip = [&](const QString &name, const QString &part, const QByteArray &xml) -> QString {
        KZip zip(dir.path() + QLatin1Char('/') + name);
        if (!zip.open(QIODevice::WriteOnly)) {
            return QString();
        }
        zip.writeFile(part, xml);
        zip.close();
        return dir.path() + QLatin1Char('/') + name;
    };

    const QString docx = makeZip(QStringLiteral("letter.docx"),
                                 QStringLiteral("word/document.xml"),
                                 "<w:document xmlns:w='w'><w:body><w:p><w:r><w:t>Dear</w:t></w:r><w:r><w:t> reader</w:t></w:r></w:p><w:p><w:r><w:t>Second "
                                 "line</w:t></w:r></w:p></w:body></w:document>");
    QCOMPARE(FilePreviewWidget::officeDocumentText(docx), QStringLiteral("Dear reader\nSecond line"));

    const QString xlsx =
        makeZip(QStringLiteral("sheet.xlsx"), QStringLiteral("xl/sharedStrings.xml"), "<sst xmlns='x'><si><t>Name</t></si><si><t>Total</t></si></sst>");
    QCOMPARE(FilePreviewWidget::officeDocumentText(xlsx), QStringLiteral("Name\nTotal"));

    const QString odt = makeZip(QStringLiteral("note.odt"),
                                QStringLiteral("content.xml"),
                                "<o:doc xmlns:o='o' xmlns:text='t'><text:h>Title</text:h><text:p>Body <text:span>text</text:span></text:p></o:doc>");
    QCOMPARE(FilePreviewWidget::officeDocumentText(odt), QStringLiteral("Title\nBody text"));

    // Not a document, not a zip, and missing files give nothing.
    QFile plain(dir.path() + QStringLiteral("/plain.docx"));
    QVERIFY(plain.open(QIODevice::WriteOnly));
    plain.write("not a zip");
    plain.close();
    QVERIFY(FilePreviewWidget::officeDocumentText(plain.fileName()).isEmpty());
    QVERIFY(FilePreviewWidget::officeDocumentText(dir.path() + QStringLiteral("/missing.docx")).isEmpty());
    QVERIFY(FilePreviewWidget::officeDocumentText(dir.path() + QStringLiteral("/notes.txt")).isEmpty());

    // The preview shows the text.
    FilePreviewWidget preview;
    preview.resize(400, 300);
    preview.show();
    KFileItem item(QUrl::fromLocalFile(docx));
    item.determineMimeType();
    preview.setItem(item);
    auto *text = preview.findChild<QPlainTextEdit *>();
    QVERIFY(text);
    QTRY_VERIFY(text->toPlainText().contains(QStringLiteral("Dear reader")));
}

void DolphinCommanderFeaturesTest::testTheQuickViewSeeksAndStepsThroughSound()
{
    // Twenty seconds of silence: 8000 samples a second, 8 bits, one channel.
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const quint32 dataSize = 8000 * 20;
    QByteArray wav;
    QDataStream stream(&wav, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream.writeRawData("RIFF", 4);
    stream << quint32(36 + dataSize);
    stream.writeRawData("WAVEfmt ", 8);
    stream << quint32(16) << quint16(1) << quint16(1) << quint32(8000) << quint32(8000) << quint16(1) << quint16(8);
    stream.writeRawData("data", 4);
    stream << dataSize;
    wav.append(QByteArray(int(dataSize), char(128)));
    QFile file(dir.path() + QStringLiteral("/silence.wav"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(wav);
    file.close();

    QuickViewDialog quick(nullptr);
    KFileItem item(QUrl::fromLocalFile(file.fileName()));
    item.determineMimeType();
    quick.show(item);
    QTRY_VERIFY_WITH_TIMEOUT(quick.mediaDuration() > 0
                                 || !QTest::qWaitFor(
                                     [&]() {
                                         return quick.mediaDuration() > 0;
                                     },
                                     100),
                             8000);
    if (quick.mediaDuration() <= 0) {
        QSKIP("No media backend can read the sound here.");
    }
    QVERIFY(qAbs(quick.mediaDuration() - 20000) < 500);
    QCOMPARE(quick.shownName(), QStringLiteral("silence.wav"));

    // Right and Left seek by five seconds (when the setting asks for seconds), Shift by an eighth of the length, [ and ] by a frame.
    CommanderSettings::setValue(QStringLiteral("MediaJumpUnit"), QStringLiteral("seconds"));
    CommanderSettings::setValue(QStringLiteral("MediaJumpSecondsBack"), 5);
    CommanderSettings::setValue(QStringLiteral("MediaJumpSecondsForward"), 5);
    const auto cleanUp = qScopeGuard([]() {
        for (const char *key : {"MediaJumpUnit", "MediaJumpSecondsBack", "MediaJumpSecondsForward"}) {
            CommanderSettings::remove(QString::fromLatin1(key));
        }
    });
    QTest::keyClick(&quick, Qt::Key_Right);
    QTRY_COMPARE_WITH_TIMEOUT(quick.mediaPosition(), qint64(5000), 3000);
    QTest::keyClick(&quick, Qt::Key_Right, Qt::ShiftModifier);
    QTRY_VERIFY_WITH_TIMEOUT(qAbs(quick.mediaPosition() - 7500) < 200, 3000);
    QTest::keyClick(&quick, Qt::Key_Left);
    QTRY_VERIFY_WITH_TIMEOUT(qAbs(quick.mediaPosition() - 2500) < 200, 3000);
    QTest::keyClick(&quick, Qt::Key_Left);
    QTRY_COMPARE_WITH_TIMEOUT(quick.mediaPosition(), qint64(0), 3000); // not before the start
    QTest::keyClick(&quick, Qt::Key_BracketRight);
    QTRY_VERIFY_WITH_TIMEOUT(qAbs(quick.mediaPosition() - 40) < 30, 3000);
    QTest::keyClick(&quick, Qt::Key_BracketLeft);
    QTRY_VERIFY_WITH_TIMEOUT(quick.mediaPosition() < 30, 3000);
}

void DolphinCommanderFeaturesTest::testTheQuickViewOffersAMapForAPhotoWithAPosition()
{
    QCOMPARE(CommanderTools::mapUrl(QPointF(13.405, 52.52)).toString(),
             QStringLiteral("https://www.openstreetmap.org/?mlat=52.520000&mlon=13.405000#map=16/52.520000/13.405000"));
    if (QStandardPaths::findExecutable(QStringLiteral("exiv2")).isEmpty()) {
        QSKIP("exiv2 is needed to put a position into a test photo.");
    }
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QImage image(32, 32, QImage::Format_RGB32);
    image.fill(Qt::darkGreen);
    const QString withPosition = dir.path() + QStringLiteral("/berlin.jpg");
    const QString without = dir.path() + QStringLiteral("/plain.jpg");
    QVERIFY(image.save(withPosition, "JPEG"));
    QVERIFY(image.save(without, "JPEG"));
    // 52°31'12" N, 13°24'18" E
    QCOMPARE(QProcess::execute(QStringLiteral("exiv2"),
                               {QStringLiteral("-M"),
                                QStringLiteral("set Exif.GPSInfo.GPSLatitudeRef N"),
                                QStringLiteral("-M"),
                                QStringLiteral("set Exif.GPSInfo.GPSLatitude 52/1 31/1 12/1"),
                                QStringLiteral("-M"),
                                QStringLiteral("set Exif.GPSInfo.GPSLongitudeRef E"),
                                QStringLiteral("-M"),
                                QStringLiteral("set Exif.GPSInfo.GPSLongitude 13/1 24/1 18/1"),
                                withPosition}),
             0);

    const auto location = CommanderTools::photoLocation(withPosition);
    if (!location) {
        QSKIP("No metadata extractor reads the position here.");
    }
    QVERIFY(qAbs(location->y() - 52.52) < 0.001);
    QVERIFY(qAbs(location->x() - 13.405) < 0.001);
    QVERIFY(!CommanderTools::photoLocation(without));

    QuickViewDialog quick(nullptr);
    KFileItem photo(QUrl::fromLocalFile(withPosition));
    photo.determineMimeType();
    quick.show(photo);
    QVERIFY(quick.mapLink().isValid());
    QVERIFY(quick.mapLink().toString().contains(QStringLiteral("mlat=52.52")));
    bool hasMapButton = false;
    for (QPushButton *candidate : quick.findChildren<QPushButton *>()) {
        hasMapButton = hasMapButton || (candidate->text() == QStringLiteral("Show on Map") && candidate->isVisibleTo(&quick));
    }
    QVERIFY(hasMapButton);
    KFileItem plainPhoto(QUrl::fromLocalFile(without));
    plainPhoto.determineMimeType();
    quick.show(plainPhoto);
    QVERIFY(!quick.mapLink().isValid());
}

void DolphinCommanderFeaturesTest::testAPictureCanBeShownFittedFilledOrAtItsOwnSize()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QImage wide(800, 200, QImage::Format_RGB32);
    wide.fill(Qt::darkBlue);
    const QString path = dir.path() + QStringLiteral("/wide.png");
    QVERIFY(wide.save(path));

    FilePreviewWidget preview;
    preview.resize(400, 500);
    preview.show();
    QVERIFY(QTest::qWaitForWindowExposed(&preview));
    KFileItem item(QUrl::fromLocalFile(path));
    item.determineMimeType();
    preview.setItem(item);
    QTRY_VERIFY(preview.showsImage());
    const QSize room = preview.findChild<QScrollArea *>()->viewport()->size();

    // Fit: all of the picture is in the window, with its proportions (4 to 1), as large as the window allows.
    QCOMPARE(preview.imageMode(), FilePreviewWidget::ImageMode::Fit);
    QTRY_VERIFY(preview.shownImageSize().width() >= room.width() - 2);
    const QSize fitted = preview.shownImageSize();
    QVERIFY(fitted.width() <= room.width() && fitted.height() <= room.height());
    QVERIFY(qAbs(fitted.width() / double(fitted.height()) - 4.0) < 0.1);

    // Fill width: as wide as the window.
    preview.setImageMode(FilePreviewWidget::ImageMode::FillWidth);
    QCOMPARE(preview.shownImageSize().width(), room.width());

    // Actual size: the pixels of the file.
    preview.setImageMode(FilePreviewWidget::ImageMode::ActualSize);
    QCOMPARE(preview.shownImageSize(), QSize(800, 200));

    // The quick view offers the three ways for a picture, and not for a text.
    QuickViewDialog quick(nullptr);
    quick.show(item);
    QWidget *modes = quick.findChild<QWidget *>(QStringLiteral("imageModes"));
    QVERIFY(modes);
    QVERIFY(modes->isVisibleTo(&quick));
    QCOMPARE(modes->findChildren<QPushButton *>().size(), 3);
    QFile text(dir.path() + QStringLiteral("/note.txt"));
    QVERIFY(text.open(QIODevice::WriteOnly));
    text.write("hello");
    text.close();
    KFileItem textItem(QUrl::fromLocalFile(text.fileName()));
    textItem.determineMimeType();
    quick.show(textItem);
    QVERIFY(!modes->isVisibleTo(&quick));
}

void DolphinCommanderFeaturesTest::testTakeScreenshots()
{
    const QString outDir = qEnvironmentVariable("COMMANDER_SHOTS");
    if (outDir.isEmpty()) {
        QSKIP("Only when COMMANDER_SHOTS names a folder.");
    }
    TestDir left;
    TestDir right;
    for (const QString &name : {QStringLiteral("report.docx"),
                                QStringLiteral("photo.jpg"),
                                QStringLiteral("notes.txt"),
                                QStringLiteral("buy milk.2do"),
                                QStringLiteral("done thing.2dx"),
                                QStringLiteral("song.mp3")}) {
        left.createFile(name);
    }
    left.createDir(QStringLiteral("projects"));
    left.createDir(QStringLiteral("archive"));
    right.createFile(QStringLiteral("report.docx"));
    right.createDir(QStringLiteral("backup"));
    KFileMetaData::UserMetaData(left.path() + QStringLiteral("/notes.txt")).setTags({QStringLiteral("green")});
    KFileMetaData::UserMetaData(left.path() + QStringLiteral("/photo.jpg")).setTags({QStringLiteral("red")});
    KFileMetaData::UserMetaData(left.path() + QStringLiteral("/report.docx")).setTags({QStringLiteral("blue")});
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.resize(1200, 700);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.openDirectories({left.url().toString()}, false);
    QTRY_VERIFY(window.activeViewContainer());
    window.actionCollection()->action(QStringLiteral("focus_inactive_split_view"))->trigger();
    window.openDirectories({right.url().toString()}, false);

    // Every menu of the menu bar, opened and saved, so that the way the actions are grouped can be looked at.
    if (QMenuBar *bar = window.menuBar()) {
        bar->show();
        const auto menus = bar->findChildren<QMenu *>(QString(), Qt::FindDirectChildrenOnly);
        for (QAction *entry : bar->actions()) {
            if (QMenu *menu = entry->menu()) {
                menu->popup(QPoint(40, 40));
                QTest::qWait(150); // UNAVOIDABLE: a popup is painted after it is shown; no signal says when
                menu->grab().save(outDir + QStringLiteral("/menu-") + entry->text().remove(QLatin1Char('&')) + QStringLiteral(".png"));
                menu->hide();
            }
        }
        Q_UNUSED(menus)
    }
    QTest::qWait(1500); // UNAVOIDABLE: the screenshots are taken of what is painted; no signal says that painting is done
    window.actionCollection()->action(QStringLiteral("age_stripes"))->trigger();
    QAction *notificationsPanel = window.actionCollection()->action(QStringLiteral("show_notifications_panel"));
    notificationsPanel->trigger();
    window.activeViewContainer()->showMessage(QStringLiteral("a message in the panel"), KMessageWidget::Information);
    QTest::qWait(800); // UNAVOIDABLE: the screenshots are taken of what is painted; no signal says that painting is done
    QVERIFY(window.grab().save(outDir + QStringLiteral("/light.png")));
    QMetaObject::invokeMethod(&window, "applyColorTheme", Qt::DirectConnection, Q_ARG(QString, QStringLiteral("dark")));
    QTest::qWait(800); // UNAVOIDABLE: the screenshots are taken of what is painted; no signal says that painting is done
    QVERIFY(window.grab().save(outDir + QStringLiteral("/dark.png")));
    QMetaObject::invokeMethod(&window, "applyColorTheme", Qt::DirectConnection, Q_ARG(QString, QStringLiteral("system")));

    // The other layouts.
    auto *layoutMenu = qobject_cast<KActionMenu *>(window.actionCollection()->action(QStringLiteral("commander_layouts")));
    layoutMenu->menu()->actions().at(2)->trigger(); // Columns
    QTest::qWait(1200); // UNAVOIDABLE: the screenshots are taken of what is painted; no signal says that painting is done
    QVERIFY(window.grab().save(outDir + QStringLiteral("/layout-columns.png")));
    layoutMenu->menu()->actions().at(0)->trigger(); // Classic
    QTest::qWait(1200); // UNAVOIDABLE: the screenshots are taken of what is painted; no signal says that painting is done
    QVERIFY(window.grab().save(outDir + QStringLiteral("/layout-classic.png")));
    layoutMenu->menu()->actions().at(1)->trigger(); // Standard
    QTest::qWait(500); // UNAVOIDABLE: the screenshots are taken of what is painted; no signal says that painting is done

    // The windows of the tools.
    FileViewDesignerDialog designer({"text", "size", "modificationtime"}, {300, 90, 160}, nullptr);
    designer.show();
    QTest::qWait(300); // UNAVOIDABLE: the screenshots are taken of what is painted; no signal says that painting is done
    QVERIFY(designer.grab().save(outDir + QStringLiteral("/designer.png")));

    {
        CommanderSettingsDialog settingsDialog;
        settingsDialog.show();
        QTest::qWait(300); // UNAVOIDABLE: the screenshots are taken of what is painted; no signal says that painting is done
        auto *tabs = settingsDialog.findChild<QTabWidget *>();
        for (int i = 0; tabs && i < tabs->count(); ++i) {
            tabs->setCurrentIndex(i);
            QTest::qWait(150); // UNAVOIDABLE: the screenshots are taken of what is painted; no signal says that painting is done
            QVERIFY(settingsDialog.grab().save(outDir + QStringLiteral("/settings-%1.png").arg(tabs->tabText(i))));
        }
    }

    QImage picture(600, 300, QImage::Format_RGB32);
    picture.fill(QColor(30, 120, 200));
    QVERIFY(picture.save(left.path() + QStringLiteral("/picture.png")));
    QuickViewDialog quick(nullptr);
    KFileItem item(QUrl::fromLocalFile(left.path() + QStringLiteral("/picture.png")));
    item.determineMimeType();
    quick.show(item);
    QTest::qWait(600); // UNAVOIDABLE: the screenshots are taken of what is painted; no signal says that painting is done
    QVERIFY(quick.grab().save(outDir + QStringLiteral("/quickview.png")));

    FolderSizesDialog sizes({left.path() + QStringLiteral("/projects"), left.path() + QStringLiteral("/archive")}, nullptr);
    sizes.show();
    QTest::qWait(600); // UNAVOIDABLE: the screenshots are taken of what is painted; no signal says that painting is done
    QVERIFY(sizes.grab().save(outDir + QStringLiteral("/sizes.png")));

    left.createFile(QStringLiteral("twin1.txt"), "same");
    left.createFile(QStringLiteral("twin2.txt"), "same");
    DuplicateFinderDialog duplicates(left.path(), nullptr);
    duplicates.show();
    QTest::qWait(800); // UNAVOIDABLE: the screenshots are taken of what is painted; no signal says that painting is done
    QVERIFY(duplicates.grab().save(outDir + QStringLiteral("/duplicates.png")));

    auto *themes = qobject_cast<KActionMenu *>(window.actionCollection()->action(QStringLiteral("file_views")));
    themes->menu()->popup(QPoint(0, 0));
    QTest::qWait(300); // UNAVOIDABLE: the screenshots are taken of what is painted; no signal says that painting is done
    QVERIFY(themes->menu()->grab().save(outDir + QStringLiteral("/fileviews-menu.png")));
    themes->menu()->hide();
    auto *toolsThemes = qobject_cast<KActionMenu *>(window.actionCollection()->action(QStringLiteral("color_theme")));
    toolsThemes->menu()->popup(QPoint(0, 0));
    QTest::qWait(300); // UNAVOIDABLE: the screenshots are taken of what is painted; no signal says that painting is done
    QVERIFY(toolsThemes->menu()->grab().save(outDir + QStringLiteral("/theme-menu.png")));
    toolsThemes->menu()->hide();
    notificationsPanel->trigger(); // closed again, as it was
}

void DolphinCommanderFeaturesTest::testF7ShowsOnlyTheNames()
{
    TestDir dir;
    dir.createFile("x");
    GeneralSettings::setGlobalViewProps(false);
    GeneralSettings::self()->save();
    {
        ViewProperties props(dir.url());
        props.setViewMode(DolphinView::DetailsView);
        props.setVisibleRoles({"text", "size", "modificationtime"});
        props.save();
    }
    DolphinViewContainer container(dir.url(), nullptr);
    container.resize(1000, 300);
    container.show();
    QVERIFY(QTest::qWaitForWindowExposed(&container));
    QTRY_COMPARE(container.view()->itemsCount(), 1);
    auto *list = container.view()->findChild<KItemListContainer *>();
    QVERIFY(list);
    QTRY_COMPARE(list->controller()->view()->visibleRoles().count(), 3);

    DolphinView::setNamesOnly(true);
    container.view()->updateResponsiveColumns();
    QTRY_COMPARE(list->controller()->view()->visibleRoles(), (QList<QByteArray>{"text"}));
    QCOMPARE(ViewProperties(dir.url()).visibleRoles().count(), 3); // the folder keeps its columns
    DolphinView::setNamesOnly(false);
    container.view()->updateResponsiveColumns();
    QTRY_COMPARE(list->controller()->view()->visibleRoles().count(), 3);

    // The key of OneCommander is F7.
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    QAction *names = window.actionCollection()->action(QStringLiteral("names_only"));
    QVERIFY(names);
    QVERIFY(names->shortcuts().contains(QKeySequence(Qt::Key_F7)));
}

void DolphinCommanderFeaturesTest::testALostWindowCanBeCenteredAndTheThemeReloaded()
{
    QTimer closer;
    closer.setInterval(200);
    connect(&closer, &QTimer::timeout, this, [&]() {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            modal->close();
        }
    });
    closer.start();
    DolphinMainWindow window;
    closer.stop();
    window.resize(600, 400);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QScreen *screen = QGuiApplication::primaryScreen();
    QVERIFY(screen);

    // A window that was moved far off is brought back into the middle of the screen.
    window.move(screen->availableGeometry().bottomRight() + QPoint(2000, 2000));
    window.actionCollection()->action(QStringLiteral("center_window"))->trigger();
    const QPoint center = window.frameGeometry().center();
    const QPoint screenCenter = screen->availableGeometry().center();
    QVERIFY2((center - screenCenter).manhattanLength() <= 4,
             qPrintable(QStringLiteral("window at %1,%2, screen center at %3,%4").arg(center.x()).arg(center.y()).arg(screenCenter.x()).arg(screenCenter.y())));
    QVERIFY(window.actionCollection()->action(QStringLiteral("center_window"))->shortcuts().contains(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F1)));

    // Reload Theme reads the settings again: a theme and a style sheet that were written to them are applied.
    const QColor before = QApplication::palette().color(QPalette::Base);
    KConfigGroup group(KSharedConfig::openConfig(), QStringLiteral("Commander"));
    group.writeEntry("ColorTheme", QStringLiteral("dark"));
    group.writeEntry("StyleSheet", QStringLiteral("QLabel#reloaded { color: #00ff00; }"));
    window.actionCollection()->action(QStringLiteral("reload_theme"))->trigger();
    QVERIFY(QApplication::palette().color(QPalette::Base).lightnessF() < 0.3);
    QVERIFY(qApp->styleSheet().contains(QStringLiteral("QLabel#reloaded { color: #00ff00; }"))); // after the flat look that goes with the dark colors
    QVERIFY(window.actionCollection()->action(QStringLiteral("reload_theme"))->shortcuts().contains(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F5)));

    group.writeEntry("ColorTheme", QStringLiteral("system"));
    group.writeEntry("StyleSheet", QString());
    window.actionCollection()->action(QStringLiteral("reload_theme"))->trigger();
    QCOMPARE(QApplication::palette().color(QPalette::Base), before);
    QVERIFY(qApp->styleSheet().isEmpty());
}

void DolphinCommanderFeaturesTest::testConvertImage()
{
    TestDir dir;
    QImage image(4, 4, QImage::Format_RGB32);
    image.fill(Qt::red);
    QVERIFY(image.save(dir.path() + QStringLiteral("/pic.png")));
    const QString jpg = CommanderTools::convertImage(dir.path() + QStringLiteral("/pic.png"), QStringLiteral("jpg"));
    QVERIFY(jpg.endsWith(QStringLiteral("/pic.jpg")));
    QVERIFY(QFile::exists(jpg));
    // Not overwritten, and no image is no conversion.
    QVERIFY(CommanderTools::convertImage(dir.path() + QStringLiteral("/pic.png"), QStringLiteral("jpg")).isEmpty());
    dir.createFile("text", "hello");
    QVERIFY(CommanderTools::convertImage(dir.path() + QStringLiteral("/text"), QStringLiteral("png")).isEmpty());
}

void DolphinCommanderFeaturesTest::testToDoNames()
{
    QCOMPARE(CommanderTools::toggledToDoName(QStringLiteral("buy milk.2do")), QStringLiteral("buy milk.2dx"));
    QCOMPARE(CommanderTools::toggledToDoName(QStringLiteral("buy milk.2dx")), QStringLiteral("buy milk.2do"));
    QCOMPARE(CommanderTools::toggledToDoName(QStringLiteral("notes.txt")), QStringLiteral("notes.txt"));
}

void DolphinCommanderFeaturesTest::testFolderSize()
{
    TestDir dir;
    dir.createFile("a", "12345");
    dir.createFile("sub/deep/b", "123");
    QCOMPARE(CommanderTools::folderSize(dir.path()), qint64(8));
    QCOMPARE(CommanderTools::folderSize(dir.path() + QStringLiteral("/sub")), qint64(3));
}

void DolphinCommanderFeaturesTest::testFindDuplicates()
{
    TestDir dir;
    dir.createFile("a", "same");
    dir.createFile("sub/b", "same");
    dir.createFile("c", "diff");
    dir.createFile("d", "sam3");
    dir.createFile("e", "");
    dir.createFile("f", "");
    const QList<QStringList> groups = CommanderTools::findDuplicates(dir.path());
    QCOMPARE(groups.size(), 1);
    QCOMPARE(groups.first().size(), 2);
    QVERIFY(groups.first().first().endsWith(QStringLiteral("/a")));
    QVERIFY(groups.first().last().endsWith(QStringLiteral("/sub/b")));
}

void DolphinCommanderFeaturesTest::testATabDroppedAmongPinnedTabsGoesAfterThem()
{
    QWidget window;
    auto *layout = new QHBoxLayout(&window);
    auto *left = new DolphinTabWidget(new DolphinNavigatorsWidgetAction(&window), &window);
    auto *right = new DolphinTabWidget(new DolphinNavigatorsWidgetAction(&window), &window);
    layout->addWidget(left);
    layout->addWidget(right);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    left->openNewActivatedTab(m_testDir->url());
    left->openNewActivatedTab(m_testDir->url());
    right->openNewActivatedTab(m_testDir->url());
    right->openNewActivatedTab(m_testDir->url());
    auto *rightBar = static_cast<DolphinTabBar *>(right->tabBar());
    rightBar->setPinned(0, true);
    DolphinTabPage *moved = left->tabPageAt(1);

    QVERIFY(QMetaObject::invokeMethod(left, "moveTabToOtherSide", Q_ARG(int, 1), Q_ARG(DolphinTabBar *, rightBar), Q_ARG(int, 0)));

    QCOMPARE(right->tabPageAt(1), moved);
    QVERIFY(rightBar->isPinned(0));
    QVERIFY(!rightBar->isPinned(1));
}

QTEST_MAIN(DolphinCommanderFeaturesTest)

void DolphinCommanderFeaturesTest::testTheNavigationRowAndDefaultsAreOneCommanders()
{
    // OneCommander's row: back, forward, up, keep folders above files, A-Z, Z-A, then the views.
    ViewHeader *header = m_container->findChild<ViewHeader *>();
    QVERIFY(header);
    auto *foldersFirst = header->findChild<QToolButton *>(QStringLiteral("headerFoldersFirst"));
    auto *ascending = header->findChild<QToolButton *>(QStringLiteral("headerSortAscending"));
    auto *descending = header->findChild<QToolButton *>(QStringLiteral("headerSortDescending"));
    QVERIFY(foldersFirst && ascending && descending);
    QVERIFY(!foldersFirst->isHidden() && !ascending->isHidden() && !descending->isHidden());
    QCOMPARE(foldersFirst->toolTip(), QStringLiteral("Keep folders above files (On/Off)"));
    QVERIFY(ascending->x() > foldersFirst->x() || !header->isVisible());

    DolphinView *view = m_container->view();
    view->setSortRole("text");
    descending->click();
    QCOMPARE(view->sortOrder(), Qt::DescendingOrder);
    QVERIFY(descending->isChecked() && !ascending->isChecked());
    QCOMPARE(ascending->toolTip(), QStringLiteral("Sorts items by name (A-Z)"));
    QCOMPARE(descending->toolTip(), QStringLiteral("Sorts items by name (Z-A)"));
    ascending->click();
    QCOMPARE(view->sortOrder(), Qt::AscendingOrder);
    QVERIFY(ascending->isChecked() && !descending->isChecked());

    // The settings window starts from OneCommander's own defaults (read from its configuration).
    const struct {
        const char *key;
        QVariant value;
    } defaults[] = {
        {"RenameOnLostFocus", QStringLiteral("cancel")},
        {"LiveSort", QStringLiteral("keep")},
        {"RenameItemsOnSecondClick", true},
        {"SwitchToNewTab", true},
        {"ClearHistoryOnClose", true},
        {"HistoryMaxItems", 8},
        {"RemoveDuplicatesFromTabsHistory", false},
        {"InheritFilesView", true},
        {"ItemBackgroundColorSource", QStringLiteral("none")},
        {"ShowFolderSize", true},
        {"ShowKeepFoldersOnTopToggle", true},
        {"ContextMenuItemPadding", 1},
        {"AnimationDuration", 250},
        {"MediaJumpUnit", QStringLiteral("percent")},
        {"MediaJumpSecondsBack", 10},
        {"MediaJumpSecondsForward", 30},
        {"PreviewTextMaxLength", 10000},
        {"HiddenFilesExtList", QStringLiteral("tmp,temp")},
        {"HiddenFilesPrefixList", QStringLiteral("~$")},
    };
    for (const auto &d : defaults) {
        QVERIFY2(!CommanderSettings::has(QString::fromLatin1(d.key)), d.key);
        bool found = false;
        for (const CommanderSettingsDialog::Setting &setting : CommanderSettingsDialog::settings()) {
            if (setting.key == QLatin1String(d.key)) {
                found = true;
                QCOMPARE(setting.defaultValue.toString(), d.value.toString());
            }
        }
        QVERIFY2(found, d.key);
    }

    // Office's lock files and .tmp files are hidden as there.
    KFileItemModelFilter filter;
    filter.reloadHiddenRules();
    filter.setHiddenRulesActive(true);
    auto file = [](const QString &name) {
        return KFileItem(QUrl::fromLocalFile(QStringLiteral("/tmp/") + name), QString(), KFileItem::Unknown);
    };
    QVERIFY(!filter.matches(file(QStringLiteral("~$report.docx"))));
    QVERIFY(!filter.matches(file(QStringLiteral("build.temp"))));
    QVERIFY(filter.matches(file(QStringLiteral("report.docx"))));
}

#include "dolphincommanderfeaturestest.moc"
