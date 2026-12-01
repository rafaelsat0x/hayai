#include "core/settings.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

class TestSettings : public QObject {
    Q_OBJECT

    QTemporaryDir m_dir;

    QString writeFile(const QByteArray &contents)
    {
        const QString path = m_dir.filePath(QStringLiteral("settings.json"));
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
            qFatal("cannot write %s", qPrintable(path));
        file.write(contents);
        return path;
    }

private slots:
    void missingFileGivesDefaults()
    {
        const Settings settings = Settings::load(m_dir.filePath(QStringLiteral("missing.json")));
        QCOMPARE(settings.value("editor.fontSize"), Settings::defaults().value("editor.fontSize"));
        QVERIFY(settings.warnings().isEmpty());
    }

    void userValueOverridesDefault()
    {
        const Settings settings = Settings::load(writeFile(R"({"editor.fontSize": 16})"));
        QCOMPARE(settings.value("editor.fontSize").toInt(), 16);
        QCOMPARE(settings.value("editor.fontFamily"), Settings::defaults().value("editor.fontFamily"));
        QVERIFY(settings.warnings().isEmpty());
    }

    void invalidJsonFallsBackToDefaults()
    {
        const Settings settings = Settings::load(writeFile("{ nope"));
        QCOMPARE(settings.value("editor.fontSize"), Settings::defaults().value("editor.fontSize"));
        QCOMPARE(settings.warnings().size(), 1);
    }

    void nonObjectRootIsRejected()
    {
        const Settings settings = Settings::load(writeFile("[1, 2]"));
        QCOMPARE(settings.warnings().size(), 1);
    }

    void wrongTypeIsIgnored()
    {
        const Settings settings = Settings::load(writeFile(R"({"editor.fontSize": "big"})"));
        QCOMPARE(settings.value("editor.fontSize"), Settings::defaults().value("editor.fontSize"));
        QCOMPARE(settings.warnings().size(), 1);
        QVERIFY(settings.warnings().first().contains(QStringLiteral("editor.fontSize")));
    }

    void unknownKeyIsIgnored()
    {
        const Settings settings = Settings::load(writeFile(R"({"editor.fontSzie": 3})"));
        QVERIFY(settings.value("editor.fontSzie").isUndefined());
        QCOMPARE(settings.warnings().size(), 1);
        QVERIFY(settings.warnings().first().contains(QStringLiteral("editor.fontSzie")));
    }
};

QTEST_GUILESS_MAIN(TestSettings)
#include "tst_settings.moc"
