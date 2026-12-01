#include "core/nvimclient.h"

#include <QtDebug>

namespace {
// Message types of msgpack-RPC.
enum : int { Request = 0, Response = 1, Notification = 2 };
} // namespace

NvimClient::NvimClient(QObject *parent)
    : QObject(parent)
{
    connect(&m_process, &QProcess::readyReadStandardOutput, this, &NvimClient::readOutput);
    connect(&m_process, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [this](int exitCode, QProcess::ExitStatus) { emit exited(exitCode); });
}

NvimClient::~NvimClient()
{
    if (!isRunning())
        return;
    disconnect(&m_process, nullptr, this, nullptr);
    // Closing stdin makes an embedded nvim exit on its own.
    m_process.closeWriteChannel();
    if (!m_process.waitForFinished(1000)) {
        m_process.kill();
        m_process.waitForFinished();
    }
}

bool NvimClient::start(const QString &program, const QStringList &args, const QString &workingDir)
{
    m_process.setWorkingDirectory(workingDir);
    m_process.start(program, QStringList{QStringLiteral("--embed")} + args);
    return m_process.waitForStarted();
}

void NvimClient::request(const QString &method, const QVariantList &params, Callback callback)
{
    const quint32 id = m_nextId++;
    if (callback)
        m_pending.insert(id, std::move(callback));
    else
        m_pending.insert(id, [method](const QVariant &error, const QVariant &) {
            if (error.isValid())
                qWarning() << "nvim:" << method << "failed:" << error;
        });
    send({Request, id, method, params});
}

void NvimClient::notify(const QString &method, const QVariantList &params)
{
    send({Notification, method, params});
}

void NvimClient::send(const QVariantList &message)
{
    m_process.write(msgpack::encode(message));
}

void NvimClient::readOutput()
{
    m_decoder.feed(m_process.readAllStandardOutput());
    QVariant message;
    while (m_decoder.next(message))
        handleMessage(message.toList());
}

void NvimClient::handleMessage(const QVariantList &message)
{
    switch (message.value(0).toInt()) {
    case Request:
        // Hayai serves no RPC methods. Answer anyway, or nvim blocks waiting for us.
        send({Response, message.value(1), QStringLiteral("Hayai does not handle requests"), QVariant()});
        break;
    case Response:
        if (Callback callback = m_pending.take(message.value(1).toUInt()))
            callback(message.value(2), message.value(3));
        break;
    case Notification:
        emit notification(message.value(1).toString(), message.value(2).toList());
        break;
    }
}
