#pragma once

#include "core/msgpack.h"

#include <QHash>
#include <QObject>
#include <QProcess>

#include <functional>

// Runs `nvim --embed` and speaks msgpack-RPC with it over stdin/stdout (`:help rpc`).
class NvimClient : public QObject {
    Q_OBJECT

public:
    // `error` is invalid (nil) on success; otherwise nvim's [type, message] pair.
    using Callback = std::function<void(const QVariant &error, const QVariant &result)>;

    explicit NvimClient(QObject *parent = nullptr);
    ~NvimClient() override;

    // Starts `program --embed args...` in `workingDir` (empty: the current directory).
    bool start(const QString &program, const QStringList &args, const QString &workingDir = {});
    bool isRunning() const { return m_process.state() != QProcess::NotRunning; }

    // Errors of requests without a callback are logged.
    void request(const QString &method, const QVariantList &params, Callback callback = {});
    void notify(const QString &method, const QVariantList &params);

signals:
    void notification(const QString &method, const QVariantList &params);
    void exited(int exitCode);

private:
    void send(const QVariantList &message);
    void readOutput();
    void handleMessage(const QVariantList &message);

    QProcess m_process;
    msgpack::Decoder m_decoder;
    quint32 m_nextId = 0;
    QHash<quint32, Callback> m_pending;
};
