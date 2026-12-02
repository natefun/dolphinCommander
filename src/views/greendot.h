/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef GREENDOT_H
#define GREENDOT_H

#include <QPainter>
#include <QWidget>

/**
 * OneCommander's small green dot at the upper left of some buttons (the "≡" of the path, the Layout button).
 * Measured from the program: pure green, five pixels across.
 */
class GreenDot : public QWidget
{
public:
    explicit GreenDot(QWidget *button)
        : QWidget(button)
    {
        setObjectName(QStringLiteral("greenDot"));
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
        setFixedSize(7, 7);
        move(1, 1);
        raise();
        show();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 255, 0));
        painter.drawEllipse(QRectF(1, 1, 5, 5));
    }
};

#endif
