#pragma once

#include <QHash>
#include <QString>
#include <QVariant>
#include <QVector>

// Mirror of Neovim's UI state, built from `redraw` notifications (`:help ui-linegrid`).
// Only the default grid is used: Hayai doesn't enable ext_multigrid.
class Screen {
public:
    struct Cell {
        QString text = QStringLiteral(" "); // "" for the right half of a double-width char
        int hl = 0;
    };

    // Colors are 0xRRGGBB, or -1 for "use the default color".
    struct HlAttr {
        int fg = -1;
        int bg = -1;
        bool reverse = false;
        bool bold = false;
        bool italic = false;
        bool underline = false;
        bool undercurl = false;
        bool strikethrough = false;
    };

    enum class CursorShape { Block, Vertical, Horizontal };

    // Applies the params of one `redraw` notification. Returns true when the batch
    // contains `flush`, i.e. the screen is consistent and should be repainted.
    bool handleRedraw(const QVariantList &events);

    int rows() const { return m_rows; }
    int cols() const { return m_cols; }
    const Cell &cell(int row, int col) const { return m_cells[row * m_cols + col]; }

    int cursorRow() const { return m_cursorRow; }
    int cursorCol() const { return m_cursorCol; }
    CursorShape cursorShape() const { return m_cursorShape; }

    HlAttr hlAttr(int id) const { return m_hlAttrs.value(id); }
    int defaultFg() const { return m_defaultFg; }
    int defaultBg() const { return m_defaultBg; }

private:
    void gridResize(int cols, int rows);
    void gridLine(const QVariantList &args);
    void gridScroll(const QVariantList &args);
    void setDefaultColors(const QVariantList &args);
    void setModeInfo(const QVariantList &modes);

    int m_rows = 0;
    int m_cols = 0;
    QVector<Cell> m_cells;
    int m_cursorRow = 0;
    int m_cursorCol = 0;
    CursorShape m_cursorShape = CursorShape::Block;
    QVector<CursorShape> m_modeShapes;
    QHash<int, HlAttr> m_hlAttrs;
    int m_defaultFg = 0xffffff;
    int m_defaultBg = 0x000000;
};
