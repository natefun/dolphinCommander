/*
 * SPDX-FileCopyrightText: 2012 Peter Penz <peter.penz19@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "kitemlistroleeditor.h"
#include <QApplication>
#include <QTimer>

#include <QRegularExpression>

#include "commandersettings.h"

#include <QFileInfo>

#include <KIO/Global>

KItemListRoleEditor::KItemListRoleEditor(QWidget *parent)
    : KTextEdit(parent)
    , m_role()
    , m_blockFinishedSignal(false)
{
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setAcceptRichText(false);
    enableFindReplace(false);
    document()->setDocumentMargin(0);
    setCheckSpellingEnabled(false);

    if (parent) {
        parent->installEventFilter(this);
    }

    connect(this, &KItemListRoleEditor::textChanged, this, &KItemListRoleEditor::autoAdjustSize);
}

KItemListRoleEditor::~KItemListRoleEditor() = default;

void KItemListRoleEditor::setRole(const QByteArray &role)
{
    m_role = role;
}

QByteArray KItemListRoleEditor::role() const
{
    return m_role;
}

void KItemListRoleEditor::setAllowUpDownKeyChainEdit(bool allowChainEdit)
{
    m_allowUpDownKeyChainEdit = allowChainEdit;
}

bool KItemListRoleEditor::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == parentWidget() && event->type() == QEvent::Resize) {
        emitRoleEditingFinished();
    }

    return KTextEdit::eventFilter(watched, event);
}

bool KItemListRoleEditor::event(QEvent *event)
{
    if (event->type() == QEvent::FocusOut) {
        QFocusEvent *focusEvent = static_cast<QFocusEvent *>(event);
        // A menu or another window takes the keyboard focus for as long as it is up, and the name
        // stays under edit until the user turns to something else in this window. On a touchscreen
        // the on-screen keyboard is such a window, and it appears the moment the name is tapped.
        // (See Bug 470238)
        const bool focusWentToAnotherWindow = focusEvent->reason() == Qt::PopupFocusReason || focusEvent->reason() == Qt::ActiveWindowFocusReason;
        if (!focusWentToAnotherWindow) {
            // OneCommander's "Clicking outside during rename operation should: rename / cancel rename".
            if (CommanderSettings::stringValue(QStringLiteral("RenameOnLostFocus"), QStringLiteral("cancel")) == QLatin1String("cancel")) {
                m_blockFinishedSignal = true;
                Q_EMIT roleEditingCanceled(m_role, KIO::encodeFileName(toPlainText()));
                m_blockFinishedSignal = false;
            } else {
                emitRoleEditingFinished();
            }
        }
    }
    return KTextEdit::event(event);
}

void KItemListRoleEditor::setFinishedSignalBlocked(bool blocked)
{
    m_blockFinishedSignal = blocked;
}

void KItemListRoleEditor::keyPressEvent(QKeyEvent *event)
{
    if ((event->modifiers() & Qt::AltModifier) && (event->key() == Qt::Key_Tab || event->key() == Qt::Key_Backtab)) {
        event->ignore();
        return;
    }

    switch (event->key()) {
    case Qt::Key_Escape:
        // Emitting the signal roleEditingCanceled might result
        // in losing the focus. Per default losing the focus emits
        // a roleEditingFinished signal (see KItemListRoleEditor::event),
        // which is not wanted in this case.
        m_blockFinishedSignal = true;
        Q_EMIT roleEditingCanceled(m_role, KIO::encodeFileName(toPlainText()));
        m_blockFinishedSignal = false;
        event->accept();
        return;
    case Qt::Key_Enter:
    case Qt::Key_Return:
        emitRoleEditingFinished();
        event->accept();
        return;
    case Qt::Key_Tab:
    case Qt::Key_Down:
        if (m_allowUpDownKeyChainEdit || event->key() == Qt::Key_Tab) {
            emitRoleEditingFinished(EditNext);
            event->accept();
            return;
        }
        break;
    case Qt::Key_Backtab:
    case Qt::Key_Up:
        if (m_allowUpDownKeyChainEdit || event->key() == Qt::Key_Backtab) {
            emitRoleEditingFinished(EditPrevious);
            event->accept();
            return;
        }
        break;
    case Qt::Key_Left:
    case Qt::Key_Right: {
        QTextCursor cursor = textCursor();
        if (event->modifiers() == Qt::NoModifier && cursor.hasSelection()) {
            if (event->key() == Qt::Key_Left) {
                cursor.setPosition(cursor.selectionStart());
            } else {
                cursor.setPosition(cursor.selectionEnd());
            }
            cursor.clearSelection();
            setTextCursor(cursor);
            event->accept();
            return;
        }
        break;
    }
    case Qt::Key_Home:
    case Qt::Key_End: {
        if (event->modifiers() == Qt::NoModifier || event->modifiers() == Qt::ShiftModifier) {
            const QTextCursor::MoveOperation op = event->key() == Qt::Key_Home ? QTextCursor::Start : QTextCursor::End;
            const QTextCursor::MoveMode mode = event->modifiers() == Qt::NoModifier ? QTextCursor::MoveAnchor : QTextCursor::KeepAnchor;
            QTextCursor cursor = textCursor();
            cursor.movePosition(op, mode);
            setTextCursor(cursor);
            event->accept();
            return;
        }
        break;
    }
    default:
        break;
    }

    KTextEdit::keyPressEvent(event);
}

void KItemListRoleEditor::autoAdjustSize()
{
    const qreal frameBorder = 2 * frameWidth();

    const auto originalSize = size();
    auto newSize = originalSize;

    // A name that does not wrap, as in the compact view, gets wider while it is typed, up to the edge
    // of the view. A name that wraps gets taller instead.
    if (document()->defaultTextOption().wrapMode() == QTextOption::NoWrap) {
        const qreal requiredWidth = document()->idealWidth();
        const qreal availableWidth = size().width() - frameBorder;
        if (requiredWidth > availableWidth) {
            qreal newWidth = requiredWidth + frameBorder;
            if (parentWidget() && pos().x() + newWidth > parentWidget()->width()) {
                newWidth = parentWidget()->width() - pos().x();
            }
            newSize.setWidth(newWidth);
        }
    }

    const qreal requiredHeight = document()->size().height();
    const qreal availableHeight = size().height() - frameBorder;
    if (requiredHeight > availableHeight) {
        qreal newHeight = requiredHeight + frameBorder;
        if (parentWidget() && pos().y() + newHeight > parentWidget()->height()) {
            newHeight = parentWidget()->height() - pos().y();
        }
        newSize.setHeight(newHeight);
    }

    if (originalSize != newSize) {
        resize(newSize);
    }
    // reset the document width to the widget width
    // to allow alignment to be properly rendered
    document()->setTextWidth(newSize.width());
}

void KItemListRoleEditor::emitRoleEditingFinished(EditResultDirection direction)
{
    QString name = toPlainText();
    // OneCommander's "Limit file name length for maximum compatibility with other software" and "Maximum file name length":
    // a longer name is cut short, and keeps its extension.
    if (m_role == "text" && CommanderSettings::boolValue(QStringLiteral("LimitFileNameLength"), true)) {
        const int maximum = qMax(8, CommanderSettings::intValue(QStringLiteral("MaximumFilenameLength"), 255));
        if (name.size() > maximum) {
            const QString extension = QFileInfo(name).suffix();
            const int extensionSize = extension.isEmpty() || extension.size() + 2 > maximum ? 0 : int(extension.size()) + 1;
            name = name.left(maximum - extensionSize) + (extensionSize > 0 ? QLatin1Char('.') + extension : QString());
        }
    }
    QVariant ret;
    ret.setValue(EditResult{KIO::encodeFileName(name), direction});

    if (!m_blockFinishedSignal) {
        Q_EMIT roleEditingFinished(m_role, ret);
    }
}

#include "moc_kitemlistroleeditor.cpp"

QStringList KItemListRoleEditor::renameSuggestions(const QString &name, const QDate &today)
{
    const int dot = name.lastIndexOf(QLatin1Char('.'));
    const bool hasExtension = dot > 0;
    const QString base = hasExtension ? name.left(dot) : name;
    const QString extension = hasExtension ? name.mid(dot) : QString();
    // The words, whatever separates them.
    const QStringList words = base.split(QRegularExpression(QStringLiteral("[ _\\-]+")), Qt::SkipEmptyParts);
    QStringList title;
    for (const QString &word : words) {
        title << word.left(1).toUpper() + word.mid(1).toLower();
    }
    const QStringList bases = {title.join(QLatin1Char(' ')),
                               base.toLower(),
                               base.toUpper(),
                               words.join(QLatin1Char(' ')),
                               words.join(QLatin1Char('_')),
                               words.join(QLatin1Char('-')),
                               today.toString(Qt::ISODate) + QLatin1Char(' ') + base};
    QStringList suggestions;
    for (const QString &candidate : bases) {
        const QString full = candidate + extension;
        if (!candidate.isEmpty() && full != name && !suggestions.contains(full)) {
            suggestions << full;
        }
    }
    return suggestions;
}
