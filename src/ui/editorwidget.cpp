#include "ui/editorwidget.h"

#include "core/keys.h"
#include "core/nvimclient.h"

#include <QFontMetricsF>
#include <QKeyEvent>
#include <QPainter>
#include <QtMath>

namespace {

struct Colors {
    QColor fg;
    QColor bg;
};

Colors colorsFor(const Screen &screen, int hl)
{
    const Screen::HlAttr attr = screen.hlAttr(hl);
    Colors colors{QColor::fromRgb(QRgb(attr.fg >= 0 ? attr.fg : screen.defaultFg())),
                  QColor::fromRgb(QRgb(attr.bg >= 0 ? attr.bg : screen.defaultBg()))};
    if (attr.reverse)
        std::swap(colors.fg, colors.bg);
    return colors;
}

QFont fontFor(QFont font, const Screen::HlAttr &attr)
{
    font.setBold(attr.bold);
    font.setItalic(attr.italic);
    font.setUnderline(attr.underline || attr.undercurl);
    font.setStrikeOut(attr.strikethrough);
    return font;
}

} // namespace

EditorWidget::EditorWidget(NvimClient *nvim, const QFont &font, QWidget *parent)
    : QWidget(parent)
    , m_nvim(nvim)
    , m_font(font)
{
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setAttribute(Qt::WA_InputMethodEnabled);

    // Snap glyphs to whole-pixel cells so text drawn in runs lines up with the grid.
    m_font.setStyleHint(QFont::Monospace);
    const QFontMetricsF metrics(m_font);
    const qreal advance = metrics.horizontalAdvance(QLatin1Char('M'));
    m_cellWidth = qMax(1, qCeil(advance));
    m_cellHeight = qMax(1, qCeil(metrics.height()));
    m_ascent = metrics.ascent();
    m_font.setLetterSpacing(QFont::AbsoluteSpacing, m_cellWidth - advance);

    connect(nvim, &NvimClient::notification, this, &EditorWidget::onNotification);
}

void EditorWidget::onNotification(const QString &method, const QVariantList &params)
{
    if (method == QLatin1String("redraw") && m_screen.handleRedraw(params))
        update();
}

void EditorWidget::resizeEvent(QResizeEvent *)
{
    const int cols = qMax(1, width() / m_cellWidth);
    const int rows = qMax(1, height() / m_cellHeight);
    if (!m_attached) {
        const QVariantMap options{{QStringLiteral("ext_linegrid"), true}, {QStringLiteral("rgb"), true}};
        m_nvim->request(QStringLiteral("nvim_ui_attach"), {cols, rows, options});
        m_attached = true;
    } else if (cols != m_screen.cols() || rows != m_screen.rows()) {
        m_nvim->request(QStringLiteral("nvim_ui_try_resize"), {cols, rows});
    }
}

void EditorWidget::keyPressEvent(QKeyEvent *event)
{
    const QString input = toNvimInput(event->key(), event->modifiers(), event->text());
    if (input.isEmpty()) {
        QWidget::keyPressEvent(event);
        return;
    }
    m_nvim->notify(QStringLiteral("nvim_input"), {input});
}

void EditorWidget::inputMethodEvent(QInputMethodEvent *event)
{
    // Composed text (dead keys, input methods) arrives here instead of keyPressEvent.
    QString text = event->commitString();
    if (!text.isEmpty())
        m_nvim->notify(QStringLiteral("nvim_input"), {text.replace(QLatin1Char('<'), QLatin1String("<lt>"))});
    event->accept();
}

bool EditorWidget::focusNextPrevChild(bool)
{
    return false; // Tab belongs to nvim, not to Qt's focus chain.
}

void EditorWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), QColor::fromRgb(QRgb(m_screen.defaultBg())));

    // Draw each row as runs of cells sharing a highlight: far fewer drawText calls
    // than per-cell drawing, and font ligatures keep working.
    for (int row = 0; row < m_screen.rows(); ++row) {
        int col = 0;
        while (col < m_screen.cols()) {
            const int start = col;
            const int hl = m_screen.cell(row, col).hl;
            QString text;
            while (col < m_screen.cols() && m_screen.cell(row, col).hl == hl)
                text += m_screen.cell(row, col++).text;

            const Colors colors = colorsFor(m_screen, hl);
            const QRect area(start * m_cellWidth, row * m_cellHeight, (col - start) * m_cellWidth,
                             m_cellHeight);
            painter.fillRect(area, colors.bg);
            painter.setPen(colors.fg);
            painter.setFont(fontFor(m_font, m_screen.hlAttr(hl)));
            painter.drawText(QPointF(area.x(), area.y() + m_ascent), text);
        }
    }
    paintCursor(painter);
}

void EditorWidget::paintCursor(QPainter &painter) const
{
    const int row = m_screen.cursorRow();
    const int col = m_screen.cursorCol();
    if (row < 0 || row >= m_screen.rows() || col < 0 || col >= m_screen.cols())
        return;

    const Screen::Cell &cell = m_screen.cell(row, col);
    const Colors colors = colorsFor(m_screen, cell.hl);
    const QRect area(col * m_cellWidth, row * m_cellHeight, m_cellWidth, m_cellHeight);

    if (!hasFocus()) {
        painter.setPen(colors.fg);
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(area.adjusted(0, 0, -1, -1));
        return;
    }
    switch (m_screen.cursorShape()) {
    case Screen::CursorShape::Block:
        painter.fillRect(area, colors.fg);
        painter.setPen(colors.bg);
        painter.setFont(fontFor(m_font, m_screen.hlAttr(cell.hl)));
        painter.drawText(QPointF(area.x(), area.y() + m_ascent), cell.text);
        break;
    case Screen::CursorShape::Vertical:
        painter.fillRect(QRect(area.x(), area.y(), 2, area.height()), colors.fg);
        break;
    case Screen::CursorShape::Horizontal:
        painter.fillRect(QRect(area.x(), area.bottom() - 1, area.width(), 2), colors.fg);
        break;
    }
}
