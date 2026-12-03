/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "columnsstrip.h"

#include "draganddrophelper.h"

#include "commandersettings.h"

#include "kitemviews/kfileitemlistview.h"
#include "kitemviews/kfileitemmodel.h"
#include "kitemviews/kitemlistcontainer.h"
#include "kitemviews/kitemlistcontroller.h"
#include "kitemviews/kitemlistselectionmanager.h"

#include <KFileItem>
#include <KIO/OpenUrlJob>
#include <KJobUiDelegate>
#include <KLocalizedString>
#include <KNotificationJobUiDelegate>

#include <QApplication>
#include <QDropEvent>
#include <QEasingCurve>
#include <QElapsedTimer>
#include <QEnterEvent>
#include <QGraphicsSceneDragDropEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QResizeEvent>
#include <QSplitterHandle>
#include <QTimer>
#include <QVBoxLayout>

#include <functional>

namespace
{
/** A column is never narrower than this, even if the user drags a divider. */
int minimumColumnWidth()
{
    // OneCommander's "Columns minimum width".
    return qBound(40, CommanderSettings::intValue(QStringLiteral("ColumnMinimumWidth"), 80), 400);
}
/** Columns are hidden, farthest back first, until the rest can have at least this much. */
int preferredColumnWidth()
{
    // OneCommander's "Columns small width": the width the left-most columns contract to when there is no room.
    return qBound(40, CommanderSettings::intValue(QStringLiteral("ColumnWidthSmall"), 150), 400);
}
/** The width a new column starts with. Columns are only made narrower than this if there is not enough room. */
int defaultColumnWidth()
{
    // OneCommander's "Current (rightmost) column pane width in Columns layout".
    return qBound(80, CommanderSettings::intValue(QStringLiteral("ColumnWidthCurrentColumnsLayout"), 170), 1000);
}
/** The widest a column may be once another has opened after it. */
int widestOtherColumnWidth()
{
    // OneCommander's "Maximum non-current column width".
    return qBound(80, CommanderSettings::intValue(QStringLiteral("ColumnWidthOther"), 1000), 1000);
}
/** The width the folder before the last column is given. */
int parentColumnWidth(int fallback)
{
    // OneCommander's "Parent column width".
    return CommanderSettings::has(QStringLiteral("ColumnParentWidth")) ? qBound(40, CommanderSettings::intValue(QStringLiteral("ColumnParentWidth"), 170), 600)
                                                                       : fallback;
}
/** OneCommander's "Trigger width": only columns narrower than this expand under the cursor. */
int expandTriggerWidth()
{
    return qBound(40, CommanderSettings::intValue(QStringLiteral("ColumnAdvancedExpandTriggerWidth"), 150), 600);
}
constexpr int StripHeight = 224;
/** The width of the strip that stands for a column that is hidden. */
constexpr int CollapsedLabelWidth = 14;

/** A narrow strip with the name of a folder written upwards. A click on it opens the folder. */
class CollapsedLabel : public QWidget
{
public:
    CollapsedLabel(const QString &text, const std::function<void()> &clicked, QWidget *parent)
        : QWidget(parent)
        , m_text(text)
        , m_clicked(clicked)
    {
        setFixedWidth(CollapsedLabelWidth);
        QFont smaller = font();
        smaller.setPointSizeF(smaller.pointSizeF() * 0.85);
        setFont(smaller);
        setCursor(Qt::PointingHandCursor);
        setToolTip(text);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.fillRect(rect(), palette().alternateBase());
        painter.setPen(palette().color(QPalette::Disabled, QPalette::WindowText));
        painter.translate(0, height());
        painter.rotate(-90);
        // OneCommander's "Folder name alignment" of a collapsed column: at the top (as there) or at the bottom.
        const bool atTop = CommanderSettings::stringValue(QStringLiteral("CollapsedFolderNameAlignment"), QStringLiteral("top")) != QLatin1String("bottom");
        painter.drawText(QRect(4, 0, height() - 8, width()),
                         Qt::AlignVCenter | (atTop ? Qt::AlignRight : Qt::AlignLeft),
                         fontMetrics().elidedText(m_text, Qt::ElideRight, height() - 8));
    }
    void mouseReleaseEvent(QMouseEvent *) override
    {
        m_clicked();
    }

private:
    QString m_text;
    std::function<void()> m_clicked;
};

/** The url that stands for the first column ("This PC"). */
QUrl firstColumnUrl()
{
    return QUrl(QStringLiteral("commander-firstcolumn:/"));
}

QUrl parentUrl(const QUrl &url)
{
    QUrl up = url.adjusted(QUrl::StripTrailingSlash);
    if (up.path().isEmpty() || up.path() == QLatin1String("/")) {
        return QUrl();
    }
    return up.adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash);
}
}

namespace
{
bool s_resizingLocked = false;

class LockableHandle : public QSplitterHandle
{
public:
    using QSplitterHandle::QSplitterHandle;

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        if (!s_resizingLocked) {
            QSplitterHandle::mousePressEvent(event);
        }
    }
    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (!s_resizingLocked) {
            QSplitterHandle::mouseMoveEvent(event);
        }
    }
    void enterEvent(QEnterEvent *event) override
    {
        setCursor(s_resizingLocked ? Qt::ArrowCursor : Qt::SplitHCursor);
        QSplitterHandle::enterEvent(event);
    }
};
}

void ColumnsStrip::setResizingLocked(bool locked)
{
    s_resizingLocked = locked;
}

bool ColumnsStrip::isResizingLocked()
{
    return s_resizingLocked;
}

QSplitterHandle *ColumnsStrip::createHandle()
{
    return new LockableHandle(orientation(), this);
}

ColumnsStrip::ColumnsStrip(QWidget *parent)
    : QSplitter(Qt::Horizontal, parent)
{
    setChildrenCollapsible(false);
    setHandleWidth(3);
    setFixedHeight(StripHeight);

    m_filler = new QWidget(this);
    addWidget(m_filler);

    m_hoverTimer = new QTimer(this);
    m_hoverTimer->setSingleShot(true);
    connect(m_hoverTimer, &QTimer::timeout, this, [this]() {
        m_hoverColumn = m_pendingHoverColumn;
        m_animateNextLayout = true;
        updateColumnLayout();
    });

    // Remember what the user dragged, but only for the columns that are shown.
    connect(this, &QSplitter::splitterMoved, this, [this]() {
        // A divider the user drags wins over widths that are still on their way.
        if (m_sizeTimer) {
            m_sizeTimer->stop();
        }
        const QList<int> widths = sizes();
        const int offset = m_columns.size();
        for (int i = m_firstVisibleColumn; i < m_columns.size() && offset + i < widths.size(); ++i) {
            m_columnWidths[i] = qMax(widths.at(offset + i), 1);
        }
    });
}

ColumnsStrip::~ColumnsStrip() = default;

QUrl ColumnsStrip::url() const
{
    return m_url;
}

void ColumnsStrip::setShowHiddenFiles(bool show)
{
    m_showHiddenFiles = show;
    for (Column &column : m_columns) {
        if (column.model && !column.sharesModel) {
            column.model->setShowHiddenFiles(show);
        }
    }
}

void ColumnsStrip::setCurrentFolderModel(KFileItemModel *model)
{
    if (model == m_currentFolderModel) {
        return;
    }
    m_currentFolderModel = model;
    // The column of the shown folder is made again with the new model.
    if (!m_columns.isEmpty() && m_columns.constLast().url.matches(m_url, QUrl::StripTrailingSlash)) {
        removeLastColumn();
    }
    const QUrl url = m_url;
    m_url = QUrl();
    setUrl(url);
}

void ColumnsStrip::setFirstColumn(QWidget *body, const QString &title, const std::function<QUrl(const QUrl &)> &rootOf)
{
    m_firstColumnBody = body;
    m_firstColumnTitle = title;
    m_rootOf = rootOf;
    // Parked in the filler while its column is not there: a child of the splitter itself would become a pane.
    if (body) {
        body->hide();
        body->setParent(m_filler);
    }
    // All columns again, with the first one.
    while (!m_columns.isEmpty()) {
        removeLastColumn();
    }
    const QUrl url = m_url;
    m_url = QUrl();
    setUrl(url);
}

void ColumnsStrip::applySizes(const QList<int> &target)
{
    // OneCommander's "Expand duration": the widths go to their new values over that time; a strip that is not shown,
    // or a change of the widgets themselves, goes there at once. A timer of its own steps the widths, so they arrive
    // whatever Qt's animation timer is doing.
    const int duration = qBound(0, CommanderSettings::intValue(QStringLiteral("ColumnAdvancedDuration"), 200), 3000);
    const QList<int> start = sizes();
    const bool sameCount = start.size() == target.size();
    const bool newColumnsAnimate = !CommanderSettings::boolValue(QStringLiteral("CreateNewColumnsWithoutAnimating"), true);
    // A layout that comes while the widths move goes on from where they are to the new widths.
    const bool running = m_sizeTimer && m_sizeTimer->isActive();
    if (m_sizeTimer) {
        m_sizeTimer->stop();
    }
    const int added = m_addedColumns;
    m_addedColumns = 0;
    const bool expanding = m_animateNextLayout;
    m_animateNextLayout = false;
    const bool columnsCome = added > 0 && newColumnsAnimate;
    if (duration == 0 || !isVisible() || !sameCount || !(expanding || columnsCome || running)) {
        setSizes(target);
        return;
    }
    // New columns grow from nothing at the end (the splitter already counts them); the filler gives them the room.
    QList<int> from = start;
    if (columnsCome) {
        const int count = m_columns.size();
        for (int i = qMax(0, count - added); i < count; ++i) {
            const int index = count + i;
            if (index < from.size() - 1) {
                from.last() += from.at(index);
                from[index] = 0;
            }
        }
    }
    if (!m_sizeTimer) {
        m_sizeTimer = new QTimer(this);
        m_sizeTimer->setInterval(15);
    }
    m_sizeTimer->disconnect(this);
    m_sizeClock.start();
    const QEasingCurve easing(QEasingCurve::OutCubic);
    connect(m_sizeTimer, &QTimer::timeout, this, [this, from, target, duration, easing]() {
        const double t = qMin(1.0, double(m_sizeClock.elapsed()) / duration);
        const double eased = easing.valueForProgress(t);
        QList<int> step;
        step.reserve(target.size());
        for (int i = 0; i < target.size(); ++i) {
            step.append(int(from.at(i) + (target.at(i) - from.at(i)) * eased));
        }
        setSizes(t >= 1.0 ? target : step);
        if (t >= 1.0) {
            m_sizeTimer->stop();
        }
    });
    // From the first frame on, not from the sizes the splitter gave the new widgets.
    setSizes(from);
    m_sizeTimer->start();
}

bool ColumnsStrip::isExpandingOnHover()
{
    return CommanderSettings::boolValue(QStringLiteral("ColumnAutoExpandStandardLayout"), false);
}

bool ColumnsStrip::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::MouseButtonRelease && static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton) {
        for (const Column &column : std::as_const(m_columns)) {
            if (watched == column.title) {
                Q_EMIT titleClicked(column.url == firstColumnUrl() ? QUrl() : column.url);
                return true;
            }
        }
    }
    if ((event->type() == QEvent::Enter || event->type() == QEvent::Leave) && isExpandingOnHover()) {
        for (int i = 0; i < m_columns.size(); ++i) {
            if (watched != m_columns.at(i).widget && watched != m_columns.at(i).label) {
                continue;
            }
            if (event->type() == QEvent::Enter) {
                // Only a column folded into a label, or one narrower than the trigger width, expands.
                const bool narrow = m_columns.at(i).label->isVisible() || m_columns.at(i).widget->width() < expandTriggerWidth();
                if (narrow && i != m_hoverColumn) {
                    m_pendingHoverColumn = i;
                    m_hoverTimer->start(qBound(0, CommanderSettings::intValue(QStringLiteral("ColumnAdvancedDelay"), 300), 3000));
                } else if (!narrow) {
                    m_hoverTimer->stop();
                }
            }
            break;
        }
    }
    return QSplitter::eventFilter(watched, event);
}

void ColumnsStrip::leaveEvent(QEvent *event)
{
    QSplitter::leaveEvent(event);
    m_hoverTimer->stop();
    if (m_hoverColumn >= 0) {
        m_hoverColumn = -1;
        m_animateNextLayout = true;
        updateColumnLayout();
    }
}

int ColumnsStrip::expandedColumn() const
{
    return m_hoverColumn;
}

void ColumnsStrip::setLeadingSpace(int space)
{
    if (space == m_leadingSpace) {
        return;
    }
    m_leadingSpace = space;
    updateColumnLayout();
}

void ColumnsStrip::setTrailingSpace(int space)
{
    if (space == m_trailingSpace) {
        return;
    }
    m_trailingSpace = space;
    updateColumnLayout();
}

void ColumnsStrip::removeLastColumn()
{
    Column column = m_columns.takeLast();
    // The body of the first column is not the strip's to delete.
    if (column.url == firstColumnUrl() && m_firstColumnBody && m_firstColumnBody->parentWidget() == column.widget) {
        m_firstColumnBody->hide();
        m_firstColumnBody->setParent(m_filler);
    }
    column.widget->hide();
    column.widget->setParent(nullptr);
    column.widget->deleteLater();
    column.label->hide();
    column.label->setParent(nullptr);
    column.label->deleteLater();
}

void ColumnsStrip::setUrl(const QUrl &url)
{
    if (url == m_url && !m_columns.isEmpty()) {
        return;
    }
    m_url = url;

    // Path from the root down to the shown folder.
    QList<QUrl> path;
    for (QUrl current = url.adjusted(QUrl::StripTrailingSlash); current.isValid(); current = parentUrl(current)) {
        path.prepend(current);
        if (parentUrl(current).isEmpty()) {
            break;
        }
    }

    // As OneCommander's column pane: the folders leading to the shown folder, and the shown folder itself last.
    // With a first column ("This PC"), the folders start at the drive.
    QList<QUrl> columnUrls = path;
    const QUrl root = m_firstColumnBody && m_rootOf ? m_rootOf(url).adjusted(QUrl::StripTrailingSlash) : QUrl();
    if (root.isValid() && !root.isEmpty()) {
        while (!columnUrls.isEmpty() && !columnUrls.constFirst().matches(root, QUrl::StripTrailingSlash)) {
            columnUrls.removeFirst();
            path.removeFirst();
        }
        if (!columnUrls.isEmpty()) {
            columnUrls.prepend(firstColumnUrl());
            path.prepend(firstColumnUrl());
        }
    }

    m_hoverColumn = -1;
    m_hoverTimer->stop();
    // The column that shares the list's model shows whatever folder the list is on, so it only stays
    // as the column of the shown folder.
    if (!m_columns.isEmpty() && m_columns.constLast().sharesModel) {
        removeLastColumn();
    }

    // Keep the longest common prefix of existing columns, drop the rest.
    int keep = 0;
    while (keep < m_columns.size() && keep < columnUrls.size() && m_columns.at(keep).url.adjusted(QUrl::StripTrailingSlash) == columnUrls.at(keep)) {
        ++keep;
    }
    while (m_columns.size() > keep) {
        removeLastColumn();
    }
    for (int i = keep; i < columnUrls.size(); ++i) {
        const bool shownFolder = i == columnUrls.size() - 1;
        Column column = createColumn(columnUrls.at(i), shownFolder ? m_currentFolderModel.data() : nullptr);
        // The labels of all columns come first, then the columns themselves.
        insertWidget(m_columns.size(), column.label);
        insertWidget(m_columns.size() * 2 + 1, column.widget);
        column.widget->installEventFilter(this);
        column.label->installEventFilter(this);
        m_columns.append(column);
        ++m_addedColumns;
    }
    while (m_columnWidths.size() < m_columns.size()) {
        m_columnWidths.append(defaultColumnWidth());
    }
    while (m_columnWidths.size() > m_columns.size()) {
        m_columnWidths.removeLast();
    }
    // Every column highlights the folder that leads to the next one, the last column
    // highlights the folder shown in the view.
    for (int i = 0; i < m_columns.size() && i + 1 < path.size(); ++i) {
        if (m_columns.at(i).model) {
            selectChild(m_columns[i], path.at(i + 1));
        }
    }

    updateColumnLayout();
}

void ColumnsStrip::resizeEvent(QResizeEvent *event)
{
    QSplitter::resizeEvent(event);
    updateColumnLayout();
}

void ColumnsStrip::showEvent(QShowEvent *event)
{
    QSplitter::showEvent(event);
    updateColumnLayout();
}

void ColumnsStrip::updateColumnLayout()
{
    const int count = m_columns.size();
    if (count == 0 || width() <= 0) {
        return;
    }

    // Show as many of the last columns as have room, but at least one. The columns that do not fit are
    // narrow labels at the left, which takes some of the room.
    int visibleCount = 1;
    for (int v = count; v > 1; --v) {
        if ((width() - (count - v) * CollapsedLabelWidth) / v >= preferredColumnWidth()) {
            visibleCount = v;
            break;
        }
    }
    m_firstVisibleColumn = count - visibleCount;

    // Every column gets the width that was asked for, or less if they do not all fit. What is
    // left over goes to the filler behind the last column.
    // The columns before the last are held to the widest other width, and the one right before it can have its own.
    const auto askedWidth = [&](int i) {
        int asked = m_columnWidths.at(i);
        if (i == count - 2) {
            asked = parentColumnWidth(asked);
        }
        // OneCommander's "Current (rightmost) column pane width in Standard layout": the column of the shown folder.
        if (i == count - 1 && CommanderSettings::has(QStringLiteral("ColumnWidthCurrentStandardLayout"))) {
            asked = qBound(80, CommanderSettings::intValue(QStringLiteral("ColumnWidthCurrentStandardLayout"), 300), 1000);
        }
        return i < count - 1 ? qMin(asked, widestOtherColumnWidth()) : asked;
    };
    // OneCommander's "Expand Column when cursor enters it": the column under the cursor, narrow or folded into a
    // label, gets the width it asks for and the others share the rest.
    const int hover = m_hoverColumn >= 0 && m_hoverColumn < count ? m_hoverColumn : -1;
    const bool hoverWasFolded = hover >= 0 && hover < m_firstVisibleColumn;
    const int foldedLabels = m_firstVisibleColumn - (hoverWasFolded ? 1 : 0);
    const int shownColumns = visibleCount + (hoverWasFolded ? 1 : 0);
    const int room = width() - shownColumns * handleWidth() - foldedLabels * (CollapsedLabelWidth + handleWidth());
    const int hoverWidth = hover >= 0 ? qMin(qMax(askedWidth(hover), expandTriggerWidth()), room / 2) : 0;
    int wanted = 0;
    for (int i = m_firstVisibleColumn; i < count; ++i) {
        if (i != hover) {
            wanted += askedWidth(i);
        }
    }
    const int available = room - hoverWidth;
    const double scale = wanted > available ? double(available) / wanted : 1.0;
    QList<int> newSizes;
    for (int i = 0; i < count; ++i) {
        const bool collapsed = i < m_firstVisibleColumn && i != hover;
        m_columns.at(i).label->setVisible(collapsed);
        newSizes.append(collapsed ? CollapsedLabelWidth : 0);
    }
    int used = 0;
    for (int i = 0; i < count; ++i) {
        const bool visible = i >= m_firstVisibleColumn || i == hover;
        m_columns.at(i).widget->setVisible(visible);
        int columnWidth = 0;
        if (i == hover) {
            columnWidth = hoverWidth;
        } else if (visible) {
            columnWidth = qMax(minimumColumnWidth(), int(askedWidth(i) * scale));
        }
        newSizes.append(columnWidth);
        used += columnWidth;
    }
    const int leftOver = qMax(0, room - used);
    // OneCommander's "Column Pane alignment in Standard Layout": the room the columns leave is after them (left),
    // before them (right) or on both sides (center).
    const QString align = CommanderSettings::stringValue(QStringLiteral("ColumnAlignStandardLayout"), QStringLiteral("left"));
    const int before = align == QLatin1String("right") ? leftOver : (align == QLatin1String("center") ? leftOver / 2 : 0);
    setContentsMargins(before, 0, 0, 0);
    newSizes.append(leftOver - before);
    applySizes(newSizes);

    // The title of a column at the left edge makes room for the button over that corner, and the last one, when it
    // reaches the right edge, for the button over the other corner.
    const bool lastReachesTheEnd = leftOver - before < m_trailingSpace;
    for (int i = 0; i < count; ++i) {
        if (auto *title = qobject_cast<QLabel *>(m_columns.at(i).title)) {
            const bool atTheEdge = i == 0 && m_firstVisibleColumn == 0;
            const bool atTheEnd = i == count - 1 && lastReachesTheEnd;
            title->setContentsMargins(atTheEdge ? 4 + m_leadingSpace : 4, 2, atTheEnd ? 4 + m_trailingSpace : 4, 2);
        }
    }
}

ColumnsStrip::Column ColumnsStrip::createColumn(const QUrl &url, KFileItemModel *sharedModel)
{
    Column column;
    column.url = url;

    if (url == firstColumnUrl()) {
        auto *wrapper = new QWidget(this);
        auto *wrapperLayout = new QVBoxLayout(wrapper);
        wrapperLayout->setContentsMargins(0, 0, 0, 0);
        wrapperLayout->setSpacing(0);
        auto *title = new QLabel(m_firstColumnTitle, wrapper);
        title->setObjectName(QStringLiteral("firstColumnTitle"));
        QFont titleFont = title->font();
        titleFont.setPointSizeF(titleFont.pointSizeF() * 1.4);
        title->setFont(titleFont);
        title->setContentsMargins(4, 2, 4, 2);
        title->setMinimumWidth(1);
        title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        title->setCursor(Qt::PointingHandCursor);
        title->installEventFilter(this);
        wrapperLayout->addWidget(title);
        m_firstColumnBody->setParent(wrapper);
        m_firstColumnBody->show();
        wrapperLayout->addWidget(m_firstColumnBody, 1);
        wrapper->setMinimumWidth(minimumColumnWidth());
        column.widget = wrapper;
        column.title = title;
        // The narrow strip of the first column has no folder to open.
        column.label = new CollapsedLabel(m_firstColumnTitle, []() { }, this);
        column.label->hide();
        return column;
    }

    auto *view = new KFileItemListView();
    // OneCommander's columns have no checkbox at the end of the rows.
    view->setProperty("noRowCheckboxes", true);
    view->setItemLayout(KFileItemListView::DetailsLayout);
    view->setVisibleRoles({"text"});
    view->setEnabledSelectionToggles(false);

    column.sharesModel = sharedModel != nullptr;
    view->setOnlyShowsModel(column.sharesModel);
    if (sharedModel) {
        column.model = sharedModel;
    } else {
        column.model = new KFileItemModel(this);
        column.model->setShowHiddenFiles(m_showHiddenFiles);
    }

    if (column.sharesModel) {
        column.controller = new KItemListController(nullptr, view, this);
        column.controller->setSharedModel(column.model);
        // The model goes with the view it belongs to, which can happen before this column goes.
        connect(column.model, &QObject::destroyed, column.controller, [controller = column.controller]() {
            controller->setSharedModel(nullptr);
        });
    } else {
        column.controller = new KItemListController(column.model, view, this);
    }
    column.controller->setSelectionBehavior(KItemListController::SingleSelection);
    column.controller->setSingleClickActivationEnforced(true);

    auto *container = new KItemListContainer(column.controller);
#ifndef QT_NO_ACCESSIBILITY
    view->setAccessibleParentsObject(container);
#endif
    container->setEnabledFrame(false);
    container->setMinimumWidth(minimumColumnWidth());
    // Long names are cut off instead of making the column scroll sideways.
    container->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    // The name of the folder is above its list.
    auto *wrapper = new QWidget(this);
    auto *wrapperLayout = new QVBoxLayout(wrapper);
    wrapperLayout->setContentsMargins(0, 0, 0, 0);
    wrapperLayout->setSpacing(0);
    const QString folderName = url.adjusted(QUrl::StripTrailingSlash).fileName();
    auto *title = new QLabel(folderName.isEmpty() ? i18nc("@title the root folder", "Root") : folderName, wrapper);
    QFont titleFont = title->font();
    titleFont.setPointSizeF(titleFont.pointSizeF() * 1.4);
    title->setFont(titleFont);
    title->setContentsMargins(4, 2, 4, 2);
    title->setMinimumWidth(1);
    title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    title->setToolTip(url.toDisplayString(QUrl::PreferLocalFile));
    // OneCommander's names over the columns open their folders when clicked.
    title->setCursor(Qt::PointingHandCursor);
    title->installEventFilter(this);
    wrapperLayout->addWidget(title);
    column.title = title;
    // A folder with nothing in it says so, as OneCommander's columns do.
    auto *emptyLabel = new QLabel(i18nc("@info the folder of a column has nothing in it", "Empty"), wrapper);
    emptyLabel->setObjectName(QStringLiteral("columnEmptyLabel"));
    emptyLabel->setAlignment(Qt::AlignHCenter);
    emptyLabel->setContentsMargins(0, 8, 0, 0);
    emptyLabel->setEnabled(false);
    emptyLabel->hide();
    wrapperLayout->addWidget(emptyLabel);
    column.emptyLabel = emptyLabel;
    wrapperLayout->addWidget(container, 1);
    wrapper->setMinimumWidth(minimumColumnWidth());
    column.widget = wrapper;

    // The model and controller are parented to this widget so they outlive the QObject tree
    // of the container, but they must not stay around after their column is deleted.
    if (!column.sharesModel) {
        connect(container, &QObject::destroyed, column.model, &QObject::deleteLater);
    }
    connect(container, &QObject::destroyed, column.controller, &QObject::deleteLater);

    // OneCommander takes drops on the folders of the column pane: into a folder that is dropped onto, or into the
    // folder of the column when dropped beside its items.
    connect(column.controller,
            &KItemListController::itemDropEvent,
            this,
            [this, model = QPointer<KFileItemModel>(column.model), url](int index, QGraphicsSceneDragDropEvent *event) {
                QUrl destination = url;
                if (model && index >= 0) {
                    const KFileItem item = model->fileItem(index);
                    if (!item.isNull() && item.isDir()) {
                        destination = item.url();
                    }
                }
                QDropEvent dropEvent(event->pos().toPoint(), event->possibleActions(), event->mimeData(), event->buttons(), event->modifiers());
                dropEvent.setDropAction(event->dropAction());
                DragAndDropHelper::dropUrls(destination, &dropEvent, window());
            });

    // Column storage may be reallocated, so look the column up by url when it is used.
    const QUrl columnUrl = url;
    connect(column.controller, &KItemListController::itemActivated, this, [this, columnUrl](int index) {
        for (const Column &c : std::as_const(m_columns)) {
            if (c.url == columnUrl) {
                slotItemActivated(c, index);
                return;
            }
        }
    });

    const QString name = url.adjusted(QUrl::StripTrailingSlash).fileName();
    column.label = new CollapsedLabel(
        name.isEmpty() ? i18nc("@title the root folder", "Root") : name,
        [this, url]() {
            Q_EMIT urlRequested(url);
        },
        this);
    column.label->hide();

    const auto updateEmptyLabel = [model = QPointer<KFileItemModel>(column.model), emptyLabel = QPointer<QLabel>(emptyLabel)]() {
        if (model && emptyLabel) {
            emptyLabel->setVisible(model->count() == 0);
        }
    };
    connect(column.model, &KFileItemModel::directoryLoadingCompleted, emptyLabel, updateEmptyLabel);
    connect(column.model, &KFileItemModel::itemsInserted, emptyLabel, updateEmptyLabel);
    connect(column.model, &KFileItemModel::itemsRemoved, emptyLabel, updateEmptyLabel);

    if (column.sharesModel) {
        updateEmptyLabel();
    } else {
        column.model->loadDirectory(url);
    }
    return column;
}

void ColumnsStrip::selectChild(Column &column, const QUrl &childUrl)
{
    auto select = [model = QPointer<KFileItemModel>(column.model), controller = QPointer<KItemListController>(column.controller), childUrl]() {
        if (!model || !controller) {
            return;
        }
        const int index = model->index(childUrl);
        if (index >= 0) {
            controller->selectionManager()->setCurrentItem(index);
            controller->selectionManager()->clearSelection();
            controller->selectionManager()->setSelected(index);
        }
    };
    select();
    // The listing may not be finished yet.
    connect(column.model, &KFileItemModel::directoryLoadingCompleted, column.model, select, Qt::SingleShotConnection);
}

void ColumnsStrip::slotItemActivated(const Column &column, int index)
{
    const KFileItem item = column.model->fileItem(index);
    if (item.isNull()) {
        return;
    }
    if (item.isDir()) {
        Q_EMIT urlRequested(item.targetUrl());
        return;
    }
    // A click on a file selects it in the list, as in OneCommander; a second click on it soon after (a double
    // click, or Enter) opens it.
    const bool secondClick = m_lastClickedFile == item.url() && m_lastClickTime.isValid() && m_lastClickTime.elapsed() <= QApplication::doubleClickInterval();
    m_lastClickedFile = item.url();
    m_lastClickTime.start();
    if (!secondClick) {
        Q_EMIT fileSelectionRequested(column.url, item.url());
        return;
    }
    m_lastClickTime.invalidate();
    auto *job = new KIO::OpenUrlJob(item.targetUrl(), item.mimetype(), this);
    job->setUiDelegate(new KNotificationJobUiDelegate(KJobUiDelegate::AutoErrorHandlingEnabled));
    job->start();
}
