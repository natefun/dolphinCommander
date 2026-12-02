/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "sidessplitter.h"

#include <KLocalizedString>

#include <QBoxLayout>
#include <QIcon>
#include <QPaintEvent>
#include <QPainter>
#include <QSplitterHandle>
#include <QToolButton>

namespace
{
constexpr int HandleWidth = 20;
constexpr int ArrowSize = 14;
constexpr int ButtonHeight = 36;

class SidesSplitterHandle : public QSplitterHandle
{
public:
    SidesSplitterHandle(SidesSplitter *splitter)
        : QSplitterHandle(Qt::Horizontal, splitter)
        , m_splitter(splitter)
    {
        m_layout = new QBoxLayout(QBoxLayout::TopToBottom, this);
        m_layout->setContentsMargins(0, 0, 0, 0);
        m_layout->setSpacing(6);
        m_layout->addStretch();
        m_leftButton = createButton(-1);
        m_rightButton = createButton(1);
        m_layout->addWidget(m_leftButton);
        m_layout->addWidget(m_rightButton);
        m_layout->addStretch();
        updateOrientation();

        connect(splitter, &SidesSplitter::hiddenSidesChanged, this, [this]() {
            updateButtons();
        });
        updateButtons();
    }

protected:
    /** The colors come from the palette at the time of painting, so they follow the theme. */
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event)
        QPainter painter(this);
        painter.fillRect(rect(), palette().color(QPalette::Window));
        painter.setPen(palette().color(QPalette::Mid));
        if (orientation() == Qt::Horizontal) {
            painter.drawLine(0, 0, 0, height() - 1);
            painter.drawLine(width() - 1, 0, width() - 1, height() - 1);
        } else {
            painter.drawLine(0, 0, width() - 1, 0);
            painter.drawLine(0, height() - 1, width() - 1, height() - 1);
        }
    }

public:
    /** Lays the arrows out along the divider: under each other between sides next to each other, side by side between stacked sides. */
    void updateOrientation()
    {
        const bool horizontal = m_splitter->orientation() == Qt::Horizontal;
        setOrientation(m_splitter->orientation());
        m_layout->setDirection(horizontal ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
        m_leftButton->setIcon(QIcon::fromTheme(horizontal ? QStringLiteral("go-previous") : QStringLiteral("go-up")));
        m_rightButton->setIcon(QIcon::fromTheme(horizontal ? QStringLiteral("go-next") : QStringLiteral("go-down")));
        m_leftButton->setFixedSize(horizontal ? QSize(HandleWidth, ButtonHeight) : QSize(ButtonHeight, HandleWidth));
        m_rightButton->setFixedSize(m_leftButton->size());
        updateButtons();
    }

private:
    QToolButton *createButton(int direction)
    {
        auto *button = new QToolButton(this);
        // A button with a face, so that it is easy to see and to hit.
        button->setAutoRaise(false);
        button->setFocusPolicy(Qt::NoFocus);
        button->setIconSize(QSize(ArrowSize, ArrowSize));
        // Without this the button shows the resize cursor of the handle it is on.
        button->setCursor(Qt::PointingHandCursor);
        connect(button, &QToolButton::clicked, this, [this, direction]() {
            m_splitter->moveDivider(direction);
        });
        return button;
    }

    /** An arrow is only there if the divider can still be moved that way. */
    void updateButtons()
    {
        const bool leftHidden = m_splitter->isSideHidden(0);
        const bool rightHidden = m_splitter->isSideHidden(1);
        m_leftButton->setVisible(!leftHidden);
        m_rightButton->setVisible(!rightHidden);
        const bool horizontal = m_splitter->orientation() == Qt::Horizontal;
        m_leftButton->setToolTip(rightHidden ? i18nc("@info:tooltip", "Show both sides")
                                             : (horizontal ? i18nc("@info:tooltip", "Hide the left side") : i18nc("@info:tooltip", "Hide the top side")));
        m_rightButton->setToolTip(leftHidden ? i18nc("@info:tooltip", "Show both sides")
                                             : (horizontal ? i18nc("@info:tooltip", "Hide the right side") : i18nc("@info:tooltip", "Hide the bottom side")));
    }

    SidesSplitter *m_splitter;
    QBoxLayout *m_layout = nullptr;
    QToolButton *m_leftButton = nullptr;
    QToolButton *m_rightButton = nullptr;
};
}

SidesSplitter::SidesSplitter(QWidget *parent)
    : QSplitter(Qt::Horizontal, parent)
{
    setHandleWidth(HandleWidth);
    setChildrenCollapsible(true);
    // The handle is only created by QSplitter when a widget is added. Whether a side is hidden
    // can change by dragging the handle too, so this is where all changes are noticed.
    connect(this, &QSplitter::splitterMoved, this, &SidesSplitter::updateHiddenSides);
}

QSplitterHandle *SidesSplitter::createHandle()
{
    return new SidesSplitterHandle(this);
}

bool SidesSplitter::isSideHidden(int index) const
{
    const QList<int> widths = sizes();
    if (index < 0 || index >= 2 || widths.size() < 2) {
        return false;
    }
    // Before the first layout all sizes are 0, which does not mean that a side is hidden.
    if (widths.at(0) + widths.at(1) <= 0) {
        return false;
    }
    return widths.at(index) == 0;
}

void SidesSplitter::updateHiddenSides()
{
    const bool leftHidden = isSideHidden(0);
    const bool rightHidden = isSideHidden(1);
    if (leftHidden != m_leftWasHidden || rightHidden != m_rightWasHidden) {
        m_leftWasHidden = leftHidden;
        m_rightWasHidden = rightHidden;
        Q_EMIT hiddenSidesChanged();
    }
}

void SidesSplitter::resizeEvent(QResizeEvent *event)
{
    QSplitter::resizeEvent(event);
    updateHiddenSides();
}

void SidesSplitter::showEvent(QShowEvent *event)
{
    QSplitter::showEvent(event);
    updateHiddenSides();
}

bool SidesSplitter::isStacked() const
{
    return orientation() == Qt::Vertical;
}

void SidesSplitter::setStacked(bool stacked)
{
    if (stacked == isStacked()) {
        return;
    }
    // The sizes are kept as shares of the room, so a side that was hidden stays hidden.
    const QList<int> before = sizes();
    const int total = before.size() == 2 ? before.at(0) + before.at(1) : 0;
    setOrientation(stacked ? Qt::Vertical : Qt::Horizontal);
    for (int i = 1; i < count(); ++i) {
        static_cast<SidesSplitterHandle *>(handle(i))->updateOrientation();
    }
    m_widthsBeforeHiding.clear();
    if (total > 0) {
        const int room = length();
        setSizes({room * before.at(0) / total, room - room * before.at(0) / total});
    }
    updateHiddenSides();
}

int SidesSplitter::length() const
{
    return (isStacked() ? height() : width()) - handleWidth();
}

void SidesSplitter::showBothSides()
{
    if (!isSideHidden(0) && !isSideHidden(1)) {
        return;
    }
    QList<int> widths = m_widthsBeforeHiding;
    if (widths.size() != 2 || widths.at(0) <= 0 || widths.at(1) <= 0) {
        const int half = length() / 2;
        widths = {half, half};
    }
    setSizes(widths);
    m_leftWasHidden = false;
    m_rightWasHidden = false;
    Q_EMIT hiddenSidesChanged();
}

void SidesSplitter::moveDivider(int direction)
{
    const bool leftHidden = isSideHidden(0);
    const bool rightHidden = isSideHidden(1);

    if ((direction < 0 && rightHidden) || (direction > 0 && leftHidden)) {
        showBothSides();
        return;
    }
    if (leftHidden || rightHidden) {
        return;
    }

    m_widthsBeforeHiding = sizes();
    const int total = length();
    setSizes(direction < 0 ? QList<int>{0, total} : QList<int>{total, 0});
    m_leftWasHidden = isSideHidden(0);
    m_rightWasHidden = isSideHidden(1);
    Q_EMIT hiddenSidesChanged();
}
