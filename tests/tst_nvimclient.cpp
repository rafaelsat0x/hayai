// Integration tests against a real `nvim --embed --clean`.
#include "core/nvimclient.h"
#include "core/screen.h"

#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

namespace {
const QStringList cleanArgs{QStringLiteral("--clean")};

struct Reply {
    bool done = false;
    QVariant error;
    QVariant result;
};

NvimClient::Callback capture(Reply &reply)
{
    return [&reply](const QVariant &error, const QVariant &result) {
        reply = {true, error, result};
    };
}

QString rowText(const Screen &screen, int row)
{
    QString text;
    for (int col = 0; col < screen.cols(); ++col)
        text += screen.cell(row, col).text;
    return text;
}
} // namespace

class TestNvimClient : public QObject {
    Q_OBJECT

private slots:
    void initTestCase()
    {
        if (QStandardPaths::findExecutable(QStringLiteral("nvim")).isEmpty())
            QSKIP("nvim is not installed");
    }

    void startFailsForMissingProgram()
    {
        NvimClient nvim;
        QVERIFY(!nvim.start(QStringLiteral("/nonexistent/nvim"), {}));
    }

    void requestReturnsResult()
    {
        NvimClient nvim;
        QVERIFY(nvim.start(QStringLiteral("nvim"), cleanArgs));
        Reply reply;
        nvim.request(QStringLiteral("nvim_eval"), {QStringLiteral("1 + 2")}, capture(reply));
        QTRY_VERIFY(reply.done);
        QVERIFY(!reply.error.isValid());
        QCOMPARE(reply.result.toInt(), 3);
    }

    void requestReportsErrors()
    {
        NvimClient nvim;
        QVERIFY(nvim.start(QStringLiteral("nvim"), cleanArgs));
        Reply reply;
        nvim.request(QStringLiteral("nvim_does_not_exist"), {}, capture(reply));
        QTRY_VERIFY(reply.done);
        QVERIFY(reply.error.isValid());
    }

    void requestsFromNvimGetAnErrorReply()
    {
        // If we didn't answer nvim's own requests, rpcrequest() would block nvim forever.
        NvimClient nvim;
        QVERIFY(nvim.start(QStringLiteral("nvim"), cleanArgs));
        Reply info;
        nvim.request(QStringLiteral("nvim_get_api_info"), {}, capture(info));
        QTRY_VERIFY(info.done);
        const QVariant channel = info.result.toList().value(0);

        Reply reply;
        nvim.request(QStringLiteral("nvim_exec_lua"),
                     {QStringLiteral("return pcall(vim.rpcrequest, ..., 'anything')"), QVariantList{channel}},
                     capture(reply));
        QTRY_VERIFY(reply.done);
        QVERIFY(!reply.error.isValid());
        QCOMPARE(reply.result, QVariant(false));
    }

    void uiAttachDrawsTypedText()
    {
        NvimClient nvim;
        Screen screen;
        bool flushed = false;
        connect(&nvim, &NvimClient::notification, this,
                [&](const QString &method, const QVariantList &params) {
                    if (method == QLatin1String("redraw") && screen.handleRedraw(params))
                        flushed = true;
                });
        QVERIFY(nvim.start(QStringLiteral("nvim"), cleanArgs));

        const QVariantMap options{{"ext_linegrid", true}, {"rgb", true}};
        nvim.request(QStringLiteral("nvim_ui_attach"), {20, 5, options});
        QTRY_VERIFY(flushed);
        QCOMPARE(screen.cols(), 20);
        QCOMPARE(screen.rows(), 5);

        nvim.notify(QStringLiteral("nvim_input"), {QStringLiteral("ihello<Esc>")});
        QTRY_COMPARE(rowText(screen, 0).left(5), QStringLiteral("hello"));
    }

    void exitedIsEmittedWhenNvimQuits()
    {
        NvimClient nvim;
        QSignalSpy exited(&nvim, &NvimClient::exited);
        QVERIFY(nvim.start(QStringLiteral("nvim"), cleanArgs));
        QVERIFY(nvim.isRunning());
        nvim.notify(QStringLiteral("nvim_command"), {QStringLiteral("qa!")});
        QTRY_COMPARE(exited.count(), 1);
        QVERIFY(!nvim.isRunning());
    }
};

QTEST_GUILESS_MAIN(TestNvimClient)
#include "tst_nvimclient.moc"
