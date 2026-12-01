#include "core/keys.h"

namespace {

QString specialKeyName(int key)
{
    switch (key) {
    case Qt::Key_Return:
    case Qt::Key_Enter: return QStringLiteral("CR");
    case Qt::Key_Escape: return QStringLiteral("Esc");
    case Qt::Key_Backspace: return QStringLiteral("BS");
    case Qt::Key_Tab:
    case Qt::Key_Backtab: return QStringLiteral("Tab");
    case Qt::Key_Space: return QStringLiteral("Space");
    case Qt::Key_Delete: return QStringLiteral("Del");
    case Qt::Key_Insert: return QStringLiteral("Insert");
    case Qt::Key_Home: return QStringLiteral("Home");
    case Qt::Key_End: return QStringLiteral("End");
    case Qt::Key_PageUp: return QStringLiteral("PageUp");
    case Qt::Key_PageDown: return QStringLiteral("PageDown");
    case Qt::Key_Up: return QStringLiteral("Up");
    case Qt::Key_Down: return QStringLiteral("Down");
    case Qt::Key_Left: return QStringLiteral("Left");
    case Qt::Key_Right: return QStringLiteral("Right");
    }
    if (key >= Qt::Key_F1 && key <= Qt::Key_F35)
        return QStringLiteral("F%1").arg(key - Qt::Key_F1 + 1);
    return {};
}

QString escapeLessThan(QString text)
{
    return text.replace(QLatin1Char('<'), QLatin1String("<lt>"));
}

} // namespace

QString toNvimInput(int key, Qt::KeyboardModifiers modifiers, const QString &text)
{
    QString prefix;
    if (modifiers & Qt::ControlModifier)
        prefix += QLatin1String("C-");
    if (modifiers & Qt::AltModifier)
        prefix += QLatin1String("M-");
    if (modifiers & Qt::MetaModifier)
        prefix += QLatin1String("D-");
    const bool shift = (modifiers & Qt::ShiftModifier) || key == Qt::Key_Backtab;

    // A plain space is just text; <Space> is only needed with Ctrl/Alt/Super.
    const QString special = specialKeyName(key);
    if (!special.isEmpty() && !(key == Qt::Key_Space && prefix.isEmpty()))
        return QLatin1Char('<') + prefix + (shift ? QLatin1String("S-") : QLatin1String()) + special
            + QLatin1Char('>');

    if (prefix.isEmpty()) {
        // Shift is already applied to `text` ("A", "?").
        if (text.isEmpty() || !text.at(0).isPrint())
            return {};
        return escapeLessThan(text);
    }

    // With Ctrl, `text` is a control character, so use the key code instead.
    QString name;
    if (key >= Qt::Key_A && key <= Qt::Key_Z) {
        name = QChar(key).toLower();
        if (shift)
            prefix += QLatin1String("S-");
    } else if (!text.isEmpty() && text.at(0).isPrint()) {
        name = text;
    } else if (key > 0x20 && key < 0x7f) {
        name = QChar(key);
    } else {
        return {};
    }
    if (name == QLatin1String("<"))
        name = QStringLiteral("lt");
    return QLatin1Char('<') + prefix + name + QLatin1Char('>');
}
