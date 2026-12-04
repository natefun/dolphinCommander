/*
 * SPDX-FileCopyrightText: 2011 Peter Penz <peter.penz19@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "kfileitemlistwidget.h"

#include "commandersettings.h"
#include "kfileitemlistview.h"
#include "kfileitemmodel.h"
#include "kitemlistview.h"

#include "dolphin_contentdisplaysettings.h"

#include <KFormat>
#include <KLocalizedString>

#include <QGraphicsScene>
#include <QGraphicsView>
#include <QMimeDatabase>

KFileItemListWidgetInformant::KFileItemListWidgetInformant()
    : KStandardItemListWidgetInformant()
{
}

KFileItemListWidgetInformant::~KFileItemListWidgetInformant() = default;

QString KFileItemListWidgetInformant::itemText(int index, const KItemListView *view) const
{
    Q_ASSERT(qobject_cast<KFileItemModel *>(view->model()));
    KFileItemModel *fileItemModel = static_cast<KFileItemModel *>(view->model());

    const KFileItem item = fileItemModel->fileItem(index);
    return item.text();
}

bool KFileItemListWidgetInformant::itemIsLink(int index, const KItemListView *view) const
{
    Q_ASSERT(qobject_cast<KFileItemModel *>(view->model()));
    KFileItemModel *fileItemModel = static_cast<KFileItemModel *>(view->model());

    const KFileItem item = fileItemModel->fileItem(index);
    return item.isLink();
}

QString KFileItemListWidgetInformant::roleText(const QByteArray &role, const SmallHash &values, ForUsageAs forUsageAs) const
{
    QString text;
    const QVariant roleValue = values.value(role);
    QLocale local;
    KFormat formatter(local);

    // Implementation note: In case if more roles require a custom handling
    // use a hash + switch for a linear runtime.

    // OneCommander's "Date format", "Time format" and "Size format": only what was chosen in the settings window changes the text.
    const QString dateChoice = CommanderSettings::stringValue(QStringLiteral("DateFormat"), QStringLiteral("iso"));
    const QString timeChoice = CommanderSettings::stringValue(QStringLiteral("TimeFormat"), QStringLiteral("24h"));
    const bool oldMegabyte = CommanderSettings::boolValue(QStringLiteral("UseOldDefinitionOfMegabyte"), false);
    const bool sizeInMegabytes = CommanderSettings::stringValue(QStringLiteral("SizeFormat")) == QLatin1String("mb");
    auto formatSize = [formatter, oldMegabyte, sizeInMegabytes, local](KIO::filesize_t size) -> QString {
        if (sizeInMegabytes) {
            return local.toString(double(size) / (oldMegabyte ? 1024.0 * 1024.0 : 1000.0 * 1000.0), 'f', 2);
        }
        // OneCommander's megabyte is 1000 * 1000 bytes (MB), or Windows Explorer's 1024 * 1024 when asked for.
        return formatter.formatByteSize(size, 1, oldMegabyte ? KFormat::JEDECBinaryDialect : KFormat::MetricBinaryDialect);
    };
    auto formatDate = [formatter, local, forUsageAs, dateChoice, timeChoice](const QDateTime &time) -> QString {
        if (dateChoice != QLatin1String("system") || timeChoice != QLatin1String("system")) {
            const QString datePart = dateChoice == QLatin1String("iso") ? time.date().toString(Qt::ISODate)
                : dateChoice == QLatin1String("long")                   ? local.toString(time.date(), QLocale::LongFormat)
                                                                        : local.toString(time.date(), QLocale::ShortFormat);
            const QString timePart = timeChoice == QLatin1String("12h") ? local.toString(time.time(), QStringLiteral("h:mm AP"))
                : timeChoice == QLatin1String("24h")                    ? local.toString(time.time(), QStringLiteral("HH:mm"))
                                                                        : local.toString(time.time(), QLocale::ShortFormat);
            return QString(datePart + QLatin1Char(' ') + timePart);
        }
        if (ContentDisplaySettings::useShortRelativeDates()) {
            return formatter.formatRelativeDateTime(time,
                                                    forUsageAs == KStandardItemListWidgetInformant::ForUsageAs::DisplayedText ? QLocale::ShortFormat
                                                                                                                              : QLocale::LongFormat);
        } else {
            return local.toString(time, forUsageAs == KStandardItemListWidgetInformant::ForUsageAs::DisplayedText ? QLocale::ShortFormat : QLocale::LongFormat);
        }
    };

    if (role == "size") {
        if (values.value("isDir").toBool()) {
            if (!roleValue.isNull() && roleValue != -1) {
                // The item represents a directory.
                if (ContentDisplaySettings::directorySizeMode() == ContentDisplaySettings::EnumDirectorySizeMode::ContentCount
                    || roleValue == -2 /* size is invalid */) {
                    //  Show the number of sub directories instead of the file size of the directory.
                    const int count = values.value("count").toInt();
                    text = i18ncp("@item:intable", "%1 item", "%1 items", count);
                } else {
                    // if we have directory size available
                    const KIO::filesize_t size = roleValue.value<KIO::filesize_t>();
                    text = formatSize(size);
                }
            }
        } else {
            const KIO::filesize_t size = roleValue.value<KIO::filesize_t>();
            text = formatSize(size);
        }
    } else if (role == "modificationtime" || role == "creationtime" || role == "accesstime") {
        bool ok;
        const long long time = roleValue.toLongLong(&ok);
        if (ok && time != -1) {
            const QDateTime dateTime = QDateTime::fromSecsSinceEpoch(time);
            text = formatDate(dateTime);
            if (forUsageAs == KStandardItemListWidgetInformant::ForUsageAs::DisplayedText && KItemListWidget::badgesShown()) {
                text.prepend(KStandardItemListWidget::ageBadgeRoom()); // The age badge is painted there.
            }
        }
    } else if (role == "extension" && values.value("isDir").toBool()) {
        text = QStringLiteral("[DIR]"); // As OneCommander marks folders in that column.
    } else if (role == "deletiontime" || role == "imageDateTime") {
        const QDateTime dateTime = roleValue.toDateTime();
        if (dateTime.isValid()) {
            text = formatDate(dateTime);
        }
    } else if (role == "dimensions") {
        const auto dimensions = roleValue.toSize();
        if (dimensions.isValid()) {
            text = i18nc("width × height", "%1 × %2", dimensions.width(), dimensions.height());
        }
    } else if (role == "permissions") {
        const auto permissions = roleValue.value<QVariantList>();

        switch (ContentDisplaySettings::usePermissionsFormat()) {
        case ContentDisplaySettings::EnumUsePermissionsFormat::SymbolicFormat:
            text = permissions.at(0).toString();
            break;
        case ContentDisplaySettings::EnumUsePermissionsFormat::NumericFormat:
            text = QString::number(permissions.at(1).toInt(), 8);
            break;
        case ContentDisplaySettings::EnumUsePermissionsFormat::CombinedFormat:
            text = QLatin1String("%1 (%2)").arg(permissions.at(0).toString()).arg(permissions.at(1).toInt(), 0, 8);
            break;
        }
    } else {
        text = KStandardItemListWidgetInformant::roleText(role, values, forUsageAs);
    }

    return text;
}

QFont KFileItemListWidgetInformant::customizedFontForLinks(const QFont &baseFont) const
{
    // OneCommander shows links in the plain font; the arrow on the icon tells them apart.
    return baseFont;
}

KFileItemListWidget::KFileItemListWidget(KItemListWidgetInformant *informant, QGraphicsItem *parent)
    : KStandardItemListWidget(informant, parent)
{
}

KFileItemListWidget::~KFileItemListWidget() = default;

KItemListWidgetInformant *KFileItemListWidget::createInformant()
{
    return new KFileItemListWidgetInformant();
}

bool KFileItemListWidget::isRoleRightAligned(const QByteArray &role) const
{
    return role == "size" || role == "permissions";
}

bool KFileItemListWidget::isHidden() const
{
    return data().value("isHidden").toBool();
}

QFont KFileItemListWidget::customizedFont(const QFont &baseFont) const
{
    // OneCommander shows links in the plain font; the arrow on the icon tells them apart.
    return baseFont;
}

int KFileItemListWidget::selectionLength(const QString &text) const
{
    // If item is a directory, use the whole text length for
    // selection (ignore all points)
    if (data().value("isDir").toBool()) {
        return numberOfUnicodeCharactersIn(text);
    }

    int indexOfExtension = text.length();

    QMimeDatabase db;
    const QString extension = db.suffixForFileName(text);
    if (extension.isEmpty()) {
        // For an unknown extension just exclude the extension after
        // the last dot. This does not work for multiple extensions like
        // *.tar.gz but usually this is anyhow a known extension.
        indexOfExtension = text.lastIndexOf(QLatin1Char('.'));

        // if there either is no dot, or the last dot is the first or last char, treat as no extension.
        if (indexOfExtension < 1 || indexOfExtension == text.length() - 1) {
            indexOfExtension = text.length();
        }
    } else {
        indexOfExtension -= extension.length() + 1;
    }

    return numberOfUnicodeCharactersIn(text.left(indexOfExtension));
}

void KFileItemListWidget::hoverSequenceStarted()
{
    KFileItemListView *view = listView();

    if (!view) {
        return;
    }

    const QUrl itemUrl = data().value("url").toUrl();

    view->setHoverSequenceState(itemUrl, 0);
}

void KFileItemListWidget::forceUpdate()
{
    updateAdditionalInfoTextColor();
    // icon layout does not include the icons in the item selection rectangle
    // so its icon does not need updating
    if (listView()->itemLayout() != KStandardItemListView::ItemLayout::IconsLayout) {
        invalidateIconCache();
    }
    update();
}

void KFileItemListWidget::hoverSequenceIndexChanged(int sequenceIndex)
{
    KFileItemListView *view = listView();

    if (!view || !data().value("supportsSequencing").toBool()) {
        return;
    }

    const QUrl itemUrl = data().value("url").toUrl();

    view->setHoverSequenceState(itemUrl, sequenceIndex);

    // Force-update the displayed icon
    invalidateIconCache();
    update();
}

void KFileItemListWidget::hoverSequenceEnded()
{
    KFileItemListView *view = listView();

    if (!view) {
        return;
    }

    view->setHoverSequenceState(QUrl(), 0);
}

KFileItemListView *KFileItemListWidget::listView()
{
    return dynamic_cast<KFileItemListView *>(parentItem());
}

#include "moc_kfileitemlistwidget.cpp"
