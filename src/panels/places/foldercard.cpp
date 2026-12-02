/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "foldercard.h"

#include <KIO/Global>
#include <KLocalizedString>

#include <QContextMenuEvent>
#include <QIcon>
#include <QMouseEvent>
#include <QPainter>

namespace
{
constexpr int LineHeight = 20; // OneCommander's compact lines
constexpr int TitleHeight = 28;
constexpr int Margin = 8;
}

FolderCard::FolderCard(QWidget *parent)
    : QWidget(parent)
    , m_title(i18nc("@title:group", "History"))
{
    setCursor(Qt::PointingHandCursor);
}

void FolderCard::setTitle(const QString &title)
{
    m_title = title;
    update();
}

QString FolderCard::title() const
{
    return m_title;
}

void FolderCard::setPlusShown(bool shown)
{
    m_plusShown = shown;
    update();
}

void FolderCard::setTitleClickable(bool clickable)
{
    m_titleClickable = clickable;
}

void FolderCard::setMenuShown(bool shown)
{
    m_menuShown = shown;
    update();
}

void FolderCard::setNames(const QStringList &names)
{
    m_names = names;
    update();
}

QRect FolderCard::plusRect() const
{
    return QRect(width() - Margin * 2 - 22, Margin, 22, TitleHeight);
}

QRect FolderCard::menuRect() const
{
    const QRect plus = plusRect();
    return m_plusShown ? plus.translated(-plus.width() - 4, 0) : plus;
}

QString FolderCard::nameAt(int index) const
{
    if (index < m_names.size() && !m_names.at(index).isEmpty()) {
        return m_names.at(index);
    }
    const QUrl &url = m_urls.at(index);
    if (url.scheme() == QLatin1String("trash")) {
        return i18nc("@item the trash folder", "Trash");
    }
    return url.isLocalFile() ? (url.path() == QLatin1String("/") ? QStringLiteral("/") : url.fileName()) : url.toDisplayString(QUrl::PreferLocalFile);
}

void FolderCard::setMaxEntries(int count)
{
    m_maxEntries = count;
}

void FolderCard::setUrls(const QList<QUrl> &urls)
{
    const int before = int(m_urls.size());
    m_urls = urls.mid(0, m_maxEntries);
    if (int(m_urls.size()) != before) {
        updateGeometry();
    }
    setVisible(!m_urls.isEmpty());
    update();
}

QList<QUrl> FolderCard::urls() const
{
    return m_urls;
}

QSize FolderCard::sizeHint() const
{
    return QSize(232, 2 * Margin + TitleHeight + LineHeight * int(m_urls.size()));
}

QRect FolderCard::lineRect(int index) const
{
    return QRect(Margin * 2, Margin + TitleHeight + index * LineHeight, width() - Margin * 4, LineHeight);
}

void FolderCard::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const QPalette &colors = palette();
    const QColor window = colors.color(QPalette::Window);
    const QColor card = window.lightness() < 128
        ? (colors.color(QPalette::Button).lightness() > window.lightness() + 4 ? colors.color(QPalette::Button) : window.lighter(125))
        : window.darker(104);
    painter.setPen(Qt::NoPen);
    painter.setBrush(card);
    painter.drawRoundedRect(rect().adjusted(Margin / 2, Margin / 2, -Margin / 2, -Margin / 2), 8, 8);

    QFont titleFont = font();
    titleFont.setPointSizeF(titleFont.pointSizeF() * 1.25);
    painter.setFont(titleFont);
    painter.setPen(colors.color(QPalette::WindowText));
    painter.drawText(QRect(Margin * 2, Margin, width() - Margin * 4, TitleHeight), Qt::AlignVCenter | Qt::AlignLeft, m_title);
    if (m_plusShown) {
        painter.drawText(plusRect(), Qt::AlignCenter, QStringLiteral("+"));
    }
    if (m_menuShown) {
        painter.setFont(font());
        painter.drawText(menuRect(), Qt::AlignCenter, QStringLiteral("\u22EF")); // OneCommander's "…" button
    }

    painter.setFont(font());
    const QIcon folder = QIcon::fromTheme(QStringLiteral("folder"));
    for (int i = 0; i < m_urls.size(); ++i) {
        const QRect line = lineRect(i);
        const QUrl &url = m_urls.at(i);
        const QString name = nameAt(i);
        // Folders have OneCommander's plain folder icon; the trash and the like keep their own.
        const QIcon icon = url.isLocalFile() ? folder : QIcon::fromTheme(KIO::iconNameForUrl(url), folder);
        icon.paint(&painter, QRect(line.left(), line.top() + (line.height() - 16) / 2, 16, 16));
        painter.setPen(colors.color(QPalette::WindowText));
        painter.drawText(QRect(line.left() + 22, line.top(), line.width() - 22, line.height()),
                         Qt::AlignVCenter | Qt::AlignLeft,
                         painter.fontMetrics().elidedText(name, Qt::ElideMiddle, line.width() - 22));
    }
}

void FolderCard::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        if (m_plusShown && plusRect().contains(event->position().toPoint())) {
            Q_EMIT plusClicked();
            return;
        }
        if (m_menuShown && menuRect().contains(event->position().toPoint())) {
            Q_EMIT menuRequested(mapToGlobal(menuRect().bottomLeft()));
            return;
        }
        if (m_titleClickable && QRect(0, 0, width(), Margin + TitleHeight).contains(event->position().toPoint())) {
            Q_EMIT titleClicked();
            return;
        }
        for (int i = 0; i < m_urls.size(); ++i) {
            if (lineRect(i).contains(event->position().toPoint())) {
                Q_EMIT urlActivated(m_urls.at(i));
                return;
            }
        }
    }
    QWidget::mousePressEvent(event);
}

void FolderCard::contextMenuEvent(QContextMenuEvent *event)
{
    for (int i = 0; i < m_urls.size(); ++i) {
        if (lineRect(i).contains(event->pos())) {
            Q_EMIT urlContextMenuRequested(m_urls.at(i), event->globalPos());
            return;
        }
    }
    if (m_menuShown) {
        Q_EMIT menuRequested(event->globalPos());
        return;
    }
    QWidget::contextMenuEvent(event);
}
