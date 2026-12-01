#include "core/msgpack.h"

#include <QTest>

namespace {
// Decoded integers always come back as qint64, so tests build them that way.
QVariant i(qint64 v) { return QVariant(v); }

QVariant decodeOne(const QByteArray &bytes)
{
    msgpack::Decoder decoder;
    decoder.feed(bytes);
    QVariant value;
    if (!decoder.next(value))
        qWarning("incomplete msgpack value");
    return value;
}
} // namespace

class TestMsgpack : public QObject {
    Q_OBJECT

private slots:
    void encodesKnownBytes_data()
    {
        QTest::addColumn<QVariant>("value");
        QTest::addColumn<QByteArray>("bytes");
        QTest::newRow("nil") << QVariant() << QByteArray("\xc0", 1);
        QTest::newRow("true") << QVariant(true) << QByteArray("\xc3");
        QTest::newRow("fixint") << i(5) << QByteArray("\x05");
        QTest::newRow("negative fixint") << i(-1) << QByteArray("\xff");
        QTest::newRow("uint8") << i(200) << QByteArray("\xcc\xc8");
        QTest::newRow("int8") << i(-100) << QByteArray("\xd0\x9c");
        QTest::newRow("fixstr") << QVariant(QStringLiteral("hi")) << QByteArray("\xa2hi");
        QTest::newRow("fixarray") << QVariant(QVariantList{i(1), i(2)}) << QByteArray("\x92\x01\x02");
        QTest::newRow("fixmap") << QVariant(QVariantMap{{"a", i(1)}}) << QByteArray("\x81\xa1" "a\x01");
    }
    void encodesKnownBytes()
    {
        QFETCH(QVariant, value);
        QFETCH(QByteArray, bytes);
        QCOMPARE(msgpack::encode(value), bytes);
    }

    void roundTrips_data()
    {
        QTest::addColumn<QVariant>("value");
        QTest::newRow("nil") << QVariant();
        QTest::newRow("false") << QVariant(false);
        for (qint64 n : {0LL, 127LL, 128LL, 255LL, 256LL, 65535LL, 65536LL, 4294967296LL, -32LL, -33LL,
                         -128LL, -129LL, -40000LL, -2147483649LL})
            QTest::newRow(qPrintable(QString::number(n))) << i(n);
        QTest::newRow("double") << QVariant(1.5);
        QTest::newRow("str 40") << QVariant(QString(40, QLatin1Char('x')));
        QTest::newRow("str 300") << QVariant(QString(300, QLatin1Char('y')));
        QTest::newRow("utf8") << QVariant(QStringLiteral("速い ação"));
        QTest::newRow("bin") << QVariant(QByteArray("\x00\x01\x02", 3));
        QTest::newRow("big array") << QVariant(QVariantList(20, i(7)));
        QTest::newRow("nested") << QVariant(QVariantMap{
            {"list", QVariantList{i(1), QStringLiteral("two"), QVariantList{true}}},
            {"map", QVariantMap{{"k", QVariant()}}},
        });
    }
    void roundTrips()
    {
        QFETCH(QVariant, value);
        QCOMPARE(decodeOne(msgpack::encode(value)), value);
    }

    void decodesFloat32()
    {
        QCOMPARE(decodeOne(QByteArray("\xca\x3f\xc0\x00\x00", 5)), QVariant(1.5));
    }

    void unwrapsExtHandles()
    {
        // Nvim sends a Buffer handle as fixext1 (type 0) holding a msgpack int.
        QCOMPARE(decodeOne(QByteArray("\xd4\x00\x05", 3)), i(5));
    }

    void waitsForIncompleteData()
    {
        const QByteArray bytes = msgpack::encode(QVariantList{QStringLiteral("hello"), i(300)});
        msgpack::Decoder decoder;
        QVariant value;

        decoder.feed(bytes.left(4));
        QVERIFY(!decoder.next(value));

        decoder.feed(bytes.mid(4));
        QVERIFY(decoder.next(value));
        QCOMPARE(value, QVariant(QVariantList{QStringLiteral("hello"), i(300)}));
    }

    void decodesSeveralValuesFromOneFeed()
    {
        msgpack::Decoder decoder;
        decoder.feed(msgpack::encode(i(1)) + msgpack::encode(i(2)));
        QVariant a, b, c;
        QVERIFY(decoder.next(a));
        QVERIFY(decoder.next(b));
        QVERIFY(!decoder.next(c));
        QCOMPARE(a, i(1));
        QCOMPARE(b, i(2));
    }
};

QTEST_GUILESS_MAIN(TestMsgpack)
#include "tst_msgpack.moc"
