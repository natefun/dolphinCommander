/*
 * SPDX-FileCopyrightText: 2007-2011 Peter Penz <peter.penz19@gmail.com>
 * SPDX-FileCopyrightText: 2007 David Faure <faure@kde.org>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "draganddrophelper.h"

#include "commandersettings.h"

#include <QStorageInfo>

#include <KIO/DropJob>
#include <KJobWidgets>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDropEvent>
#include <QFileInfo>
#include <QMimeData>

QHash<QUrl, bool> DragAndDropHelper::m_urlListMatchesUrlCache;

bool DragAndDropHelper::urlListMatchesUrl(const QList<QUrl> &urls, const QUrl &destUrl)
{
    auto iteratorResult = m_urlListMatchesUrlCache.constFind(destUrl);
    if (iteratorResult != m_urlListMatchesUrlCache.constEnd()) {
        return *iteratorResult;
    }

    const bool destUrlMatches = std::find_if(urls.constBegin(),
                                             urls.constEnd(),
                                             [destUrl](const QUrl &url) {
                                                 return url.matches(destUrl, QUrl::StripTrailingSlash);
                                             })
        != urls.constEnd();

    return *m_urlListMatchesUrlCache.insert(destUrl, destUrlMatches);
}

KIO::DropJob *DragAndDropHelper::dropUrls(const QUrl &destUrl, QDropEvent *event, QWidget *window, KIO::DropJobFlags dropjobFlags)
{
    const QMimeData *mimeData = event->mimeData();
    if (isArkDndMimeType(mimeData)) {
        const QString remoteDBusClient = QString::fromUtf8(mimeData->data(arkDndServiceMimeType()));
        const QString remoteDBusPath = QString::fromUtf8(mimeData->data(arkDndPathMimeType()));

        QDBusMessage message = QDBusMessage::createMethodCall(remoteDBusClient,
                                                              remoteDBusPath,
                                                              QStringLiteral("org.kde.ark.DndExtract"),
                                                              QStringLiteral("extractSelectedFilesTo"));
        message.setArguments({destUrl.toDisplayString(QUrl::PreferLocalFile)});
        QDBusConnection::sessionBus().call(message);
    } else {
        if (urlListMatchesUrl(event->mimeData()->urls(), destUrl)) {
            return nullptr;
        }

        // A drop moves the files unless Ctrl is held, which copies them, and never asks. Ctrl+Shift still links.
        Qt::KeyboardModifiers modifiers = event->modifiers();
        Qt::DropAction action = event->dropAction();
        if (!(modifiers & (Qt::ControlModifier | Qt::ShiftModifier | Qt::AltModifier))) {
            action = defaultActionFor(event->mimeData()->urls(), destUrl);
            if (action == Qt::MoveAction) {
                modifiers |= Qt::ShiftModifier;
            } else {
                modifiers |= Qt::ControlModifier;
            }
        } else if ((modifiers & Qt::ControlModifier) && !(modifiers & Qt::ShiftModifier)) {
            action = Qt::CopyAction;
        } else if (modifiers & Qt::ShiftModifier && !(modifiers & Qt::ControlModifier)) {
            action = Qt::MoveAction;
        }
        QDropEvent adjustedEvent(event->position(), event->possibleActions(), event->mimeData(), event->buttons(), modifiers);
        adjustedEvent.setDropAction(action);

        // Drop into a directory or a desktop-file
        KIO::DropJob *job = KIO::drop(&adjustedEvent, destUrl, dropjobFlags);
        KJobWidgets::setWindow(job, window);
        return job;
    }

    return nullptr;
}

Qt::DropAction DragAndDropHelper::defaultActionFor(const QList<QUrl> &sources, const QUrl &destUrl)
{
    if (CommanderSettings::stringValue(QStringLiteral("DragDropBehavior")) != QLatin1String("inconsistent")) {
        return Qt::MoveAction;
    }
    if (!destUrl.isLocalFile()) {
        return Qt::CopyAction;
    }
    const QByteArray destDevice = QStorageInfo(destUrl.toLocalFile()).device();
    for (const QUrl &source : sources) {
        if (!source.isLocalFile() || QStorageInfo(source.toLocalFile()).device() != destDevice) {
            return Qt::CopyAction;
        }
    }
    return Qt::MoveAction;
}

bool DragAndDropHelper::supportsDropping(const KFileItem &destItem)
{
    if ((destItem.isDir() && destItem.isWritable()) || destItem.isDesktopFile()) {
        return true;
    }
    if (!destItem.isFile() || !destItem.isLocalFile() || !destItem.isExecutable()) {
        return false;
    }
    // OneCommander's "File types (executable)": the types of program that a file can be dropped onto, which then runs
    // with it. An empty list lets every program take files.
    const QStringList types =
        CommanderSettings::stringValue(QStringLiteral("ExtensionsExecutable"), QStringLiteral("sh,py")).split(QLatin1Char(','), Qt::SkipEmptyParts);
    if (types.isEmpty()) {
        return true;
    }
    const QString suffix = QFileInfo(destItem.name()).suffix().toLower();
    for (const QString &type : types) {
        if (type.trimmed().toLower() == suffix) {
            return true;
        }
    }
    return false;
}

void DragAndDropHelper::updateDropAction(QDropEvent *event, const QUrl &destUrl)
{
    if (urlListMatchesUrl(event->mimeData()->urls(), destUrl)) {
        event->setDropAction(Qt::IgnoreAction);
        event->ignore();
    }
    KFileItem item(destUrl);
    if (!item.isLocalFile() || supportsDropping(item)) {
        event->setDropAction(event->proposedAction());
        event->accept();
    } else {
        event->setDropAction(Qt::IgnoreAction);
        event->ignore();
    }
}

void DragAndDropHelper::clearUrlListMatchesUrlCache()
{
    DragAndDropHelper::m_urlListMatchesUrlCache.clear();
}

bool DragAndDropHelper::isArkDndMimeType(const QMimeData *mimeData)
{
    return mimeData->hasFormat(arkDndServiceMimeType()) && mimeData->hasFormat(arkDndPathMimeType());
}
