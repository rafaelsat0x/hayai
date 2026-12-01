#pragma once

#include <QByteArray>
#include <QVariant>

// Minimal MessagePack codec for talking to Neovim (https://msgpack.org/).
//
// Mapping: nil <-> invalid QVariant, bool, integers -> qint64 (quint64 when too big),
// floats -> double, str <-> QString, bin <-> QByteArray, array <-> QVariantList,
// map <-> QVariantMap. Ext values (nvim Buffer/Window/Tabpage handles) decode to the
// value they wrap, which the nvim API accepts back as a plain integer.
namespace msgpack {

QByteArray encode(const QVariant &value);

// Incremental decoder: feed bytes as they arrive from the pipe, then pull whole values.
class Decoder {
public:
    void feed(const QByteArray &data);
    // Returns false (leaving `value` unspecified) until a complete value is buffered.
    bool next(QVariant &value);

private:
    QByteArray m_buffer;
    qsizetype m_pos = 0;
};

} // namespace msgpack
