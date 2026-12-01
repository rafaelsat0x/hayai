#include "core/screen.h"

namespace {

Screen::HlAttr parseHlAttr(const QVariantMap &rgb)
{
    Screen::HlAttr attr;
    attr.fg = rgb.value(QStringLiteral("foreground"), -1).toInt();
    attr.bg = rgb.value(QStringLiteral("background"), -1).toInt();
    attr.reverse = rgb.value(QStringLiteral("reverse")).toBool();
    attr.bold = rgb.value(QStringLiteral("bold")).toBool();
    attr.italic = rgb.value(QStringLiteral("italic")).toBool();
    attr.underline = rgb.value(QStringLiteral("underline")).toBool();
    attr.undercurl = rgb.value(QStringLiteral("undercurl")).toBool();
    attr.strikethrough = rgb.value(QStringLiteral("strikethrough")).toBool();
    return attr;
}

} // namespace

bool Screen::handleRedraw(const QVariantList &events)
{
    bool flushed = false;
    // Each event is ["name", [args...], [args...], ...]: one name, many calls.
    for (const QVariant &event : events) {
        const QVariantList e = event.toList();
        const QString name = e.value(0).toString();
        if (name == QLatin1String("flush")) {
            flushed = true;
            continue;
        }
        for (qsizetype i = 1; i < e.size(); ++i) {
            const QVariantList args = e.at(i).toList();
            if (name == QLatin1String("grid_line"))
                gridLine(args);
            else if (name == QLatin1String("grid_resize"))
                gridResize(args.value(1).toInt(), args.value(2).toInt());
            else if (name == QLatin1String("grid_clear"))
                m_cells.fill(Cell());
            else if (name == QLatin1String("grid_scroll"))
                gridScroll(args);
            else if (name == QLatin1String("grid_cursor_goto")) {
                m_cursorRow = args.value(1).toInt();
                m_cursorCol = args.value(2).toInt();
            } else if (name == QLatin1String("hl_attr_define"))
                m_hlAttrs.insert(args.value(0).toInt(), parseHlAttr(args.value(1).toMap()));
            else if (name == QLatin1String("default_colors_set"))
                setDefaultColors(args);
            else if (name == QLatin1String("mode_info_set"))
                setModeInfo(args.value(1).toList());
            else if (name == QLatin1String("mode_change"))
                m_cursorShape = m_modeShapes.value(args.value(1).toInt(), CursorShape::Block);
        }
    }
    return flushed;
}

void Screen::gridResize(int cols, int rows)
{
    m_cols = qMax(0, cols);
    m_rows = qMax(0, rows);
    m_cells = QVector<Cell>(m_rows * m_cols);
}

void Screen::gridLine(const QVariantList &args)
{
    // [grid, row, col_start, cells, wrap]; each cell is [text, hl_id?, repeat?].
    const int row = args.value(1).toInt();
    if (row < 0 || row >= m_rows)
        return;
    int col = args.value(2).toInt();
    int hl = 0;
    for (const QVariant &c : args.value(3).toList()) {
        const QVariantList cell = c.toList();
        const QString text = cell.value(0).toString();
        if (cell.size() > 1)
            hl = cell.at(1).toInt();
        const int repeat = cell.size() > 2 ? cell.at(2).toInt() : 1;
        for (int i = 0; i < repeat && col < m_cols; ++i, ++col) {
            if (col >= 0)
                m_cells[row * m_cols + col] = Cell{text, hl};
        }
    }
}

void Screen::gridScroll(const QVariantList &args)
{
    // [grid, top, bot, left, right, rows, cols]: move the region [top, bot) x [left, right)
    // up by `rows` (down if negative). Rows uncovered by the move are redrawn by nvim later.
    const int top = qMax(0, args.value(1).toInt());
    const int bot = qMin(m_rows, args.value(2).toInt());
    const int left = qMax(0, args.value(3).toInt());
    const int right = qMin(m_cols, args.value(4).toInt());
    const int rows = args.value(5).toInt();

    auto copyRow = [&](int from, int to) {
        for (int col = left; col < right; ++col)
            m_cells[to * m_cols + col] = m_cells[from * m_cols + col];
    };
    if (rows > 0) {
        for (int row = top; row < bot - rows; ++row)
            copyRow(row + rows, row);
    } else if (rows < 0) {
        for (int row = bot - 1; row >= top - rows; --row)
            copyRow(row + rows, row);
    }
}

void Screen::setDefaultColors(const QVariantList &args)
{
    // -1 means "not set": keep what we had.
    if (const int fg = args.value(0, -1).toInt(); fg >= 0)
        m_defaultFg = fg;
    if (const int bg = args.value(1, -1).toInt(); bg >= 0)
        m_defaultBg = bg;
}

void Screen::setModeInfo(const QVariantList &modes)
{
    m_modeShapes.clear();
    for (const QVariant &mode : modes) {
        const QString shape = mode.toMap().value(QStringLiteral("cursor_shape")).toString();
        if (shape == QLatin1String("vertical"))
            m_modeShapes.append(CursorShape::Vertical);
        else if (shape == QLatin1String("horizontal"))
            m_modeShapes.append(CursorShape::Horizontal);
        else
            m_modeShapes.append(CursorShape::Block);
    }
}
