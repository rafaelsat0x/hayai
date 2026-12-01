#include "core/screen.h"

#include <QTest>

namespace {
// Builds one redraw event: ["name", [args...], [args...], ...]
// Returned as QVariant on purpose: `QVariantList{aQVariantList}` would copy the list
// instead of nesting it.
QVariant redrawEvent(const QString &name, const QList<QVariantList> &calls)
{
    QVariantList e{name};
    for (const QVariantList &args : calls)
        e.append(QVariant(args));
    return e;
}

// One grid_line cell holding only text: ["a"].
QVariant textCell(const QString &text)
{
    return QVariantList{text};
}

QString rowText(const Screen &screen, int row)
{
    QString text;
    for (int col = 0; col < screen.cols(); ++col)
        text += screen.cell(row, col).text;
    return text;
}

// A 5x4 screen whose rows read "a", "b", "c", "d" in column 0.
Screen abcdScreen()
{
    Screen screen;
    screen.handleRedraw({
        redrawEvent("grid_resize", {{1, 5, 4}}),
        redrawEvent("grid_line", {{1, 0, 0, QVariantList{textCell("a")}},
                            {1, 1, 0, QVariantList{textCell("b")}},
                            {1, 2, 0, QVariantList{textCell("c")}},
                            {1, 3, 0, QVariantList{textCell("d")}}}),
    });
    return screen;
}
} // namespace

class TestScreen : public QObject {
    Q_OBJECT

private slots:
    void resizeCreatesBlankGrid()
    {
        Screen screen;
        screen.handleRedraw({redrawEvent("grid_resize", {{1, 10, 3}})});
        QCOMPARE(screen.cols(), 10);
        QCOMPARE(screen.rows(), 3);
        QCOMPARE(rowText(screen, 2), QString(10, QLatin1Char(' ')));
    }

    void gridLineAppliesHighlightAndRepeat()
    {
        Screen screen;
        // Cells are [text, hl_id?, repeat?]; a missing hl_id reuses the previous one.
        const QVariantList cells{QVariantList{"a", 5}, QVariantList{"b"}, QVariantList{"c", 7, 3}};
        screen.handleRedraw({
            redrawEvent("grid_resize", {{1, 8, 1}}),
            redrawEvent("grid_line", {{1, 0, 1, cells, false}}),
        });
        QCOMPARE(rowText(screen, 0), QStringLiteral(" abccc  "));
        QCOMPARE(screen.cell(0, 1).hl, 5);
        QCOMPARE(screen.cell(0, 2).hl, 5);
        QCOMPARE(screen.cell(0, 5).hl, 7);
        QCOMPARE(screen.cell(0, 6).hl, 0);
    }

    void gridLineIgnoresOutOfBounds()
    {
        Screen screen;
        screen.handleRedraw({
            redrawEvent("grid_resize", {{1, 2, 1}}),
            redrawEvent("grid_line", {{1, 0, 1, QVariantList{QVariant(QVariantList{"x", 0, 5})}},
                                {1, 9, 0, QVariantList{textCell("y")}}}),
        });
        QCOMPARE(rowText(screen, 0), QStringLiteral(" x"));
    }

    void scrollUpMovesRowsUp()
    {
        Screen screen = abcdScreen();
        // [grid, top, bot, left, right, rows, cols]
        screen.handleRedraw({redrawEvent("grid_scroll", {{1, 0, 4, 0, 5, 1, 0}})});
        QCOMPARE(screen.cell(0, 0).text, QStringLiteral("b"));
        QCOMPARE(screen.cell(1, 0).text, QStringLiteral("c"));
        QCOMPARE(screen.cell(2, 0).text, QStringLiteral("d"));
        QCOMPARE(screen.cell(3, 0).text, QStringLiteral("d")); // left for nvim to redraw
    }

    void scrollDownMovesRowsDown()
    {
        Screen screen = abcdScreen();
        screen.handleRedraw({redrawEvent("grid_scroll", {{1, 0, 4, 0, 5, -1, 0}})});
        QCOMPARE(screen.cell(0, 0).text, QStringLiteral("a"));
        QCOMPARE(screen.cell(1, 0).text, QStringLiteral("a"));
        QCOMPARE(screen.cell(2, 0).text, QStringLiteral("b"));
        QCOMPARE(screen.cell(3, 0).text, QStringLiteral("c"));
    }

    void clearBlanksGrid()
    {
        Screen screen = abcdScreen();
        screen.handleRedraw({redrawEvent("grid_clear", {{1}})});
        QCOMPARE(screen.cell(0, 0).text, QStringLiteral(" "));
    }

    void cursorGoto()
    {
        Screen screen = abcdScreen();
        screen.handleRedraw({redrawEvent("grid_cursor_goto", {{1, 2, 3}})});
        QCOMPARE(screen.cursorRow(), 2);
        QCOMPARE(screen.cursorCol(), 3);
    }

    void highlightsAndDefaultColors()
    {
        Screen screen;
        const QVariantMap rgb{{"foreground", 0xff0000}, {"bold", true}, {"reverse", true}};
        screen.handleRedraw({
            redrawEvent("default_colors_set", {{0x111111, 0x222222, 0x333333, 0, 0}}),
            redrawEvent("hl_attr_define", {{3, rgb, QVariantMap{}, QVariantList{}}}),
        });
        QCOMPARE(screen.defaultFg(), 0x111111);
        QCOMPARE(screen.defaultBg(), 0x222222);
        const Screen::HlAttr attr = screen.hlAttr(3);
        QCOMPARE(attr.fg, 0xff0000);
        QCOMPARE(attr.bg, -1);
        QVERIFY(attr.bold);
        QVERIFY(attr.reverse);
        QVERIFY(!attr.italic);
        QCOMPARE(screen.hlAttr(99).fg, -1); // undefined ids use the defaults
    }

    void defaultColorsKeepPreviousWhenUnset()
    {
        Screen screen;
        screen.handleRedraw({redrawEvent("default_colors_set", {{0x111111, 0x222222, 0x333333, 0, 0}})});
        screen.handleRedraw({redrawEvent("default_colors_set", {{-1, -1, -1, 0, 0}})});
        QCOMPARE(screen.defaultFg(), 0x111111);
    }

    void modeChangeSetsCursorShape()
    {
        Screen screen;
        const QVariantList modes{
            QVariantMap{{"name", "normal"}, {"cursor_shape", "block"}},
            QVariantMap{{"name", "insert"}, {"cursor_shape", "vertical"}},
            QVariantMap{{"name", "replace"}, {"cursor_shape", "horizontal"}},
        };
        screen.handleRedraw({redrawEvent("mode_info_set", {{true, modes}})});
        screen.handleRedraw({redrawEvent("mode_change", {{"insert", 1}})});
        QCOMPARE(screen.cursorShape(), Screen::CursorShape::Vertical);
        screen.handleRedraw({redrawEvent("mode_change", {{"replace", 2}})});
        QCOMPARE(screen.cursorShape(), Screen::CursorShape::Horizontal);
        screen.handleRedraw({redrawEvent("mode_change", {{"normal", 0}})});
        QCOMPARE(screen.cursorShape(), Screen::CursorShape::Block);
    }

    void flushEndsAFrame()
    {
        Screen screen;
        QVERIFY(!screen.handleRedraw({redrawEvent("grid_resize", {{1, 2, 2}})}));
        QVERIFY(screen.handleRedraw({redrawEvent("grid_cursor_goto", {{1, 0, 0}}), redrawEvent("flush", {{}})}));
    }

    void ignoresUnknownEvents()
    {
        Screen screen;
        QVERIFY(!screen.handleRedraw({redrawEvent("option_set", {{"guifont", "x"}})}));
    }
};

QTEST_GUILESS_MAIN(TestScreen)
#include "tst_screen.moc"
