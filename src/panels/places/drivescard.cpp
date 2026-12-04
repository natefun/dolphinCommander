/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "drivescard.h"

#include "views/draganddrophelper.h"

#include "commandersettings.h"
#include "dolphinplacesmodelsingleton.h"

#include <KFilePlacesModel>

#include <KLocalizedString>

#include <QContextMenuEvent>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileInfo>
#include <QIcon>
#include <QLocale>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QSet>
#include <QStorageInfo>
#include <QSysInfo>
#include <QTimer>

namespace
{
constexpr int LineHeight = 30;
constexpr int TitleHeight = 28;
constexpr int Margin = 8;
}

DrivesCard::DrivesCard(QWidget *parent)
    : QWidget(parent)
{
    // OneCommander takes drops on the folders of the sidebar: what is dropped goes into the folder under the cursor.
    setAcceptDrops(true);
    setMouseTracking(true);
    setCursor(Qt::PointingHandCursor);
    m_timer = new QTimer(this);
    m_timer->setInterval(15000);
    connect(m_timer, &QTimer::timeout, this, &DrivesCard::refresh);
    refresh();
    m_timer->start();
    // The drives that are not mounted come from the places, which also mount them.
    KFilePlacesModel *places = DolphinPlacesModelSingleton::instance().placesModel();
    connect(places, &QAbstractItemModel::rowsInserted, this, &DrivesCard::refresh);
    connect(places, &QAbstractItemModel::rowsRemoved, this, &DrivesCard::refresh);
    connect(places, &QAbstractItemModel::dataChanged, this, &DrivesCard::refresh);
    connect(places, &KFilePlacesModel::setupDone, this, [this, places](const QModelIndex &index, bool success) {
        if (success && m_pendingSetup == QPersistentModelIndex(index)) {
            m_pendingSetup = QPersistentModelIndex();
            refresh();
            Q_EMIT driveActivated(places->url(index));
        }
    });
    connect(CommanderSettings::notifier(), &CommanderSettings::Notifier::changed, this, [this](const QString &key) {
        if (key == QLatin1String("ComputerNameQuestion") || key == QLatin1String("ComputerNameCustom") || key == QLatin1String("DrivePaneTitle")) {
            update();
        }
    });
}

QString DrivesCard::title() const
{
    // OneCommander's card in the sidebar is "Drives"; the alias names the first column pane.
    return i18nc("@title:group", "Drives");
}

QString DrivesCard::columnTitle()
{
    // OneCommander's "Root folder alias": the name of the first column pane, with the drives. A custom alias ("This PC"
    // as there), or the name of the machine.
    if (CommanderSettings::stringValue(QStringLiteral("ComputerNameQuestion"), QStringLiteral("custom")) == QLatin1String("machine")) {
        return QSysInfo::machineHostName();
    }
    const QString alias = CommanderSettings::stringValue(QStringLiteral("ComputerNameCustom"), QStringLiteral("This PC")).trimmed();
    return alias.isEmpty() ? QSysInfo::machineHostName() : alias;
}

QString DrivesCard::usageText(qint64 usedBytes, qint64 totalBytes)
{
    const QLocale locale;
    const double gb = 1000.0 * 1000.0 * 1000.0;
    return i18nc("@info used and total size of a drive in gigabytes",
                 "%1 / %2 GB",
                 locale.toString(qRound64(usedBytes / gb)),
                 locale.toString(qRound64(totalBytes / gb)));
}

QStringList DrivesCard::names() const
{
    QStringList list;
    for (const Drive &drive : m_drives) {
        list << displayName(drive);
    }
    return list;
}

QStringList DrivesCard::mountPoints() const
{
    QStringList paths;
    for (const Drive &drive : m_drives) {
        paths << drive.path;
    }
    return paths;
}

void DrivesCard::refresh()
{
    QList<Drive> drives;
    QSet<QByteArray> devices; // subvolumes and bind mounts of one disk show up once
    const auto volumes = QStorageInfo::mountedVolumes();
    for (const QStorageInfo &volume : volumes) {
        if (!volume.isValid() || !volume.isReady() || volume.bytesTotal() <= 0) {
            continue;
        }
        const QString path = volume.rootPath();
        // Only real drives: the root, home and what is mounted by the user, not the system's own pseudo file systems.
        const QByteArray type = volume.fileSystemType();
        // The root is a drive whatever its file system (an overlay on a live system or in a container).
        if (path != QLatin1String("/")
            && (type == "tmpfs" || type == "devtmpfs" || type == "squashfs" || type == "overlay" || type.startsWith("fuse.portal"))) {
            continue;
        }
        // A file mounted on its own (a container's /etc/hostname) is no drive.
        if (!QFileInfo(path).isDir()) {
            continue;
        }
        // The system's own mounts are left out; what the desktop mounts for the user (/run/media/<user>/…) is a drive.
        const bool userMedia = path.startsWith(QLatin1String("/run/media/"));
        if (path.startsWith(QLatin1String("/boot")) || path.startsWith(QLatin1String("/sys")) || path.startsWith(QLatin1String("/proc"))
            || (path.startsWith(QLatin1String("/run")) && !userMedia) || path.startsWith(QLatin1String("/var/lib"))
            || path.startsWith(QLatin1String("/snap"))) {
            continue;
        }
        if (type == "nsfs" || type.startsWith("fuse.gvfs")) {
            continue;
        }
        const QByteArray device = volume.device();
        if (!device.isEmpty() && devices.contains(device)) {
            continue;
        }
        devices.insert(device);
        Drive drive;
        drive.path = path;
        drive.name =
            path == QLatin1String("/") ? i18nc("@item the root folder as a drive", "Root") : (volume.name().isEmpty() ? volume.displayName() : volume.name());
        drive.icon = QIcon::fromTheme(path == QLatin1String("/") ? QStringLiteral("drive-harddisk-root") : QStringLiteral("drive-harddisk"),
                                      QIcon::fromTheme(QStringLiteral("drive-harddisk")));
        drive.total = volume.bytesTotal();
        drive.used = volume.bytesTotal() - volume.bytesAvailable();
        drives << drive;
    }
    // Then the drives of the places (disks, partitions, sticks and phones), named and drawn as the places show them.
    // OneCommander lists every drive, mounted or not; one that is not mounted is mounted by a click.
    KFilePlacesModel *places = DolphinPlacesModelSingleton::instance().placesModel();
    for (int row = 0; row < places->rowCount(); ++row) {
        const QModelIndex index = places->index(row, 0);
        const KFilePlacesModel::GroupType group = places->groupType(index);
        if ((group != KFilePlacesModel::DevicesType && group != KFilePlacesModel::RemovableDevicesType) || places->isHidden(index)) {
            continue;
        }
        const QUrl url = places->url(index);
        const QString path = url.isLocalFile() ? QDir::cleanPath(url.toLocalFile()) : QString();
        auto mounted = std::find_if(drives.begin(), drives.end(), [&path](const Drive &drive) {
            return !path.isEmpty() && QDir::cleanPath(drive.path) == path;
        });
        if (mounted != drives.end()) {
            if (mounted->path != QLatin1String("/")) {
                mounted->name = places->text(index);
                mounted->icon = places->icon(index);
            }
            continue;
        }
        if (!places->setupNeeded(index)) {
            // A disk of the places that is mounted where the list above does not look: a drive all the same.
            const QStorageInfo volume(path);
            if (path.isEmpty() || !volume.isValid() || !volume.isReady() || volume.bytesTotal() <= 0) {
                continue;
            }
            Drive drive;
            drive.path = path;
            drive.name = path == QLatin1String("/") ? i18nc("@item the root folder as a drive", "Root") : places->text(index);
            drive.icon = places->icon(index);
            drive.total = volume.bytesTotal();
            drive.used = volume.bytesTotal() - volume.bytesAvailable();
            drives << drive;
            continue;
        }
        Drive drive;
        drive.name = places->text(index);
        drive.icon = places->icon(index);
        drive.device = QPersistentModelIndex(index);
        drives << drive;
    }
    const bool changed = drives.size() != m_drives.size();
    m_drives = drives;
    if (changed) {
        updateGeometry();
    }
    update();
}

QSize DrivesCard::sizeHint() const
{
    // OneCommander's left column is about 232 pixels wide.
    return QSize(232, 2 * Margin + TitleHeight + LineHeight * int(m_drives.size()));
}

void DrivesCard::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    refresh();
}

QString DrivesCard::displayName(const Drive &drive)
{
    // OneCommander's "Drive pane title display": the name, the mount point (the drive letter there), or both. A drive that is not mounted has only its name.
    // The name by default: OneCommander's short drive letter is a name here, the mount points being long paths.
    const QString format = CommanderSettings::stringValue(QStringLiteral("DrivePaneTitle"), QStringLiteral("name"));
    if (drive.path.isEmpty() || format == QLatin1String("name")) {
        return drive.name;
    }
    if (format == QLatin1String("name-mount")) {
        return QStringLiteral("%1 (%2)").arg(drive.name, drive.path);
    }
    if (format == QLatin1String("mount-name")) {
        return QStringLiteral("%1 [%2]").arg(drive.path, drive.name);
    }
    return drive.path;
}

QRect DrivesCard::lineRect(int index) const
{
    if (m_columnStyle) {
        return QRect(6, 4 + index * LineHeight, width() - 12, LineHeight);
    }
    return QRect(Margin * 2, Margin + TitleHeight + index * LineHeight, width() - Margin * 4, LineHeight);
}

void DrivesCard::setColumnStyle(bool column)
{
    m_columnStyle = column;
    setCursor(column ? Qt::ArrowCursor : Qt::PointingHandCursor);
    updateGeometry();
    update();
}

void DrivesCard::setCurrentPath(const QString &path)
{
    if (path != m_currentPath) {
        m_currentPath = path;
        update();
    }
}

QString DrivesCard::mountPointOf(const QString &path) const
{
    QString best;
    const QString cleanPath = QDir::cleanPath(path);
    for (const Drive &drive : m_drives) {
        if (drive.path.isEmpty()) {
            continue;
        }
        const QString mount = QDir::cleanPath(drive.path);
        const bool inside = cleanPath == mount || mount == QLatin1String("/") || cleanPath.startsWith(mount + QLatin1Char('/'));
        if (inside && mount.size() > best.size()) {
            best = mount;
        }
    }
    return best;
}

void DrivesCard::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const QPalette &colors = palette();
    const QColor window = colors.color(QPalette::Window);
    const QColor card = window.lightness() < 128
        ? (colors.color(QPalette::Button).lightness() > window.lightness() + 4 ? colors.color(QPalette::Button) : window.lighter(125))
        : window.darker(104);
    if (!m_columnStyle) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(card);
        painter.drawRoundedRect(rect().adjusted(Margin / 2, Margin / 2, -Margin / 2, -Margin / 2), 8, 8);

        QFont titleFont = font();
        titleFont.setPointSizeF(titleFont.pointSizeF() * 1.25);
        painter.setFont(titleFont);
        painter.setPen(colors.color(QPalette::WindowText));
        painter.drawText(QRect(Margin * 2, Margin, width() - Margin * 4, TitleHeight), Qt::AlignVCenter | Qt::AlignLeft, title());
        painter.setFont(font());
        painter.drawText(menuRect(), Qt::AlignCenter, QStringLiteral("\u22EF")); // OneCommander's "…" button
    }
    // In the column style the drive of the current folder is framed, as the folder leading on in the other columns.
    const QString currentMount = m_columnStyle ? mountPointOf(m_currentPath) : QString();

    painter.setFont(font());
    for (int i = 0; i < m_drives.size(); ++i) {
        const Drive &drive = m_drives.at(i);
        const QRect fullLine = lineRect(i);
        if (i == m_hoverIndex && i != m_dropIndex) {
            QColor hover = colors.color(QPalette::WindowText);
            hover.setAlpha(28);
            painter.setPen(Qt::NoPen);
            painter.setBrush(hover);
            painter.drawRoundedRect(QRectF(fullLine).adjusted(-4, 0, 3, 0), 3, 3);
        }
        if (i == m_dropIndex) {
            painter.setPen(colors.color(QPalette::Highlight));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(QRectF(fullLine).adjusted(-3.5, 0.5, 2.5, -0.5), 3, 3);
        }
        if (!currentMount.isEmpty() && QDir::cleanPath(drive.path) == currentMount) {
            QColor frame = colors.color(QPalette::Highlight);
            painter.setPen(frame);
            frame.setAlpha(60);
            painter.setBrush(frame);
            painter.drawRoundedRect(QRectF(fullLine).adjusted(-3.5, 0.5, 2.5, -0.5), 3, 3);
        }
        // The icon of the drive, then its name, as in OneCommander.
        drive.icon.paint(&painter, QRect(fullLine.left(), fullLine.top() + (fullLine.height() - 8 - 16) / 2, 16, 16));
        const QRect line = fullLine.adjusted(22, 0, 0, 0);
        const QRect top = QRect(line.left(), line.top(), line.width(), line.height() - 8);
        painter.setPen(colors.color(QPalette::WindowText));
        QFont bold = font();
        bold.setBold(true);
        painter.setFont(bold);
        const QString usage = drive.total > 0 ? usageText(drive.used, drive.total) : QString();
        painter.setFont(font());
        const int usageWidth = painter.fontMetrics().horizontalAdvance(usage);
        painter.drawText(top, Qt::AlignVCenter | Qt::AlignRight, usage);
        painter.setFont(bold);
        const QString name = painter.fontMetrics().elidedText(displayName(drive), Qt::ElideMiddle, qMax(20, top.width() - usageWidth - 8));
        painter.drawText(top, Qt::AlignVCenter | Qt::AlignLeft, name);
        painter.setFont(font());

        if (drive.total <= 0) {
            continue; // Not mounted: no bar until it is.
        }
        const QRect bar(line.left(), line.bottom() - 4, line.width(), 3);
        painter.setPen(Qt::NoPen);
        painter.setBrush(colors.color(QPalette::Mid));
        painter.drawRect(bar);
        const double fraction = drive.total > 0 ? double(drive.used) / double(drive.total) : 0.0;
        painter.setBrush(fraction > 0.9 ? QColor(200, 70, 60) : colors.color(QPalette::Highlight));
        painter.drawRect(QRect(bar.left(), bar.top(), int(bar.width() * qBound(0.0, fraction, 1.0)), bar.height()));
    }
}

QRect DrivesCard::menuRect() const
{
    return QRect(width() - Margin * 2 - 22, Margin, 22, TitleHeight);
}

void DrivesCard::activate(int index)
{
    const Drive &drive = m_drives.at(index);
    if (drive.device.isValid()) {
        m_pendingSetup = drive.device;
        DolphinPlacesModelSingleton::instance().placesModel()->requestSetup(drive.device);
        return;
    }
    Q_EMIT driveActivated(QUrl::fromLocalFile(drive.path));
}

void DrivesCard::contextMenuEvent(QContextMenuEvent *event)
{
    for (int i = 0; i < m_drives.size(); ++i) {
        if (lineRect(i).contains(event->pos())) {
            Q_EMIT driveContextMenuRequested(m_drives.at(i).path.isEmpty() ? QUrl() : QUrl::fromLocalFile(m_drives.at(i).path), event->globalPos());
            return;
        }
    }
    Q_EMIT menuRequested(event->globalPos());
}

int DrivesCard::dropIndexAt(const QPoint &pos) const
{
    for (int i = 0; i < m_drives.size(); ++i) {
        if (lineRect(i).contains(pos)) {
            const QUrl url = QUrl::fromLocalFile(m_drives.at(i).path);
            return url.isValid() && !url.isEmpty() && (url.isLocalFile() ? !url.toLocalFile().isEmpty() : true) ? i : -1;
        }
    }
    return -1;
}

void DrivesCard::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void DrivesCard::dragMoveEvent(QDragMoveEvent *event)
{
    const int index = dropIndexAt(event->position().toPoint());
    if (index != m_dropIndex) {
        m_dropIndex = index;
        update();
    }
    if (index >= 0) {
        event->acceptProposedAction();
    } else {
        event->ignore();
    }
}

void DrivesCard::dragLeaveEvent(QDragLeaveEvent *event)
{
    Q_UNUSED(event)
    m_dropIndex = -1;
    update();
}

void DrivesCard::dropEvent(QDropEvent *event)
{
    const int index = dropIndexAt(event->position().toPoint());
    m_dropIndex = -1;
    update();
    if (index < 0) {
        event->ignore();
        return;
    }
    const int i = index;
    DragAndDropHelper::dropUrls(QUrl::fromLocalFile(m_drives.at(i).path), event, window());
    event->acceptProposedAction();
}

void DrivesCard::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        if (!m_columnStyle && menuRect().contains(event->position().toPoint())) {
            Q_EMIT menuRequested(mapToGlobal(menuRect().bottomLeft()));
            return;
        }
        for (int i = 0; i < m_drives.size(); ++i) {
            if (lineRect(i).contains(event->position().toPoint())) {
                activate(i);
                return;
            }
        }
    }
    QWidget::mousePressEvent(event);
}

void DrivesCard::mouseMoveEvent(QMouseEvent *event)
{
    int index = -1;
    for (int i = 0; i < m_drives.size(); ++i) {
        if (lineRect(i).contains(event->position().toPoint())) {
            index = i;
            break;
        }
    }
    if (index != m_hoverIndex) {
        m_hoverIndex = index;
        update();
    }
    QWidget::mouseMoveEvent(event);
}

void DrivesCard::leaveEvent(QEvent *event)
{
    if (m_hoverIndex != -1) {
        m_hoverIndex = -1;
        update();
    }
    QWidget::leaveEvent(event);
}
