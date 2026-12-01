#include "core/keys.h"

#include <QTest>

class TestKeys : public QObject {
    Q_OBJECT

private slots:
    void translates_data()
    {
        QTest::addColumn<int>("key");
        QTest::addColumn<int>("modifiers");
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("expected");

        const int none = Qt::NoModifier, ctrl = Qt::ControlModifier, alt = Qt::AltModifier,
                  shift = Qt::ShiftModifier;
        QTest::newRow("letter") << int(Qt::Key_A) << none << "a" << "a";
        QTest::newRow("shifted letter") << int(Qt::Key_A) << shift << "A" << "A";
        QTest::newRow("less-than") << int(Qt::Key_Less) << shift << "<" << "<lt>";
        QTest::newRow("space") << int(Qt::Key_Space) << none << " " << " ";
        QTest::newRow("return") << int(Qt::Key_Return) << none << "\r" << "<CR>";
        QTest::newRow("escape") << int(Qt::Key_Escape) << none << "\x1b" << "<Esc>";
        QTest::newRow("shift return") << int(Qt::Key_Return) << shift << "\r" << "<S-CR>";
        QTest::newRow("backtab") << int(Qt::Key_Backtab) << shift << "" << "<S-Tab>";
        QTest::newRow("F5") << int(Qt::Key_F5) << none << "" << "<F5>";
        QTest::newRow("ctrl a") << int(Qt::Key_A) << ctrl << "\x01" << "<C-a>";
        QTest::newRow("ctrl shift a") << int(Qt::Key_A) << (ctrl | shift) << "\x01" << "<C-S-a>";
        QTest::newRow("ctrl [") << int(Qt::Key_BracketLeft) << ctrl << "\x1b" << "<C-[>";
        QTest::newRow("ctrl space") << int(Qt::Key_Space) << ctrl << "" << "<C-Space>";
        QTest::newRow("ctrl left") << int(Qt::Key_Left) << ctrl << "" << "<C-Left>";
        QTest::newRow("alt x") << int(Qt::Key_X) << alt << "x" << "<M-x>";
        QTest::newRow("lone shift") << int(Qt::Key_Shift) << shift << "" << "";
        QTest::newRow("lone ctrl") << int(Qt::Key_Control) << ctrl << "" << "";
    }
    void translates()
    {
        QFETCH(int, key);
        QFETCH(int, modifiers);
        QFETCH(QString, text);
        QFETCH(QString, expected);
        QCOMPARE(toNvimInput(key, Qt::KeyboardModifiers(modifiers), text), expected);
    }
};

QTEST_GUILESS_MAIN(TestKeys)
#include "tst_keys.moc"
