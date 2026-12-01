#include "core/msgpack.h"

#include <QtDebug>

#include <bit>
#include <limits>

namespace msgpack {

namespace {

void appendBigEndian(QByteArray &out, quint64 value, int bytes)
{
    for (int i = bytes - 1; i >= 0; --i)
        out.append(char((value >> (8 * i)) & 0xff));
}

void appendTagged(QByteArray &out, uchar tag, quint64 value, int bytes)
{
    out.append(char(tag));
    appendBigEndian(out, value, bytes);
}

// Length header for str/bin/array/map. A zero tag8 means the type has no 8-bit form.
void appendLength(QByteArray &out, quint64 n, uchar tag8, uchar tag16, uchar tag32)
{
    if (tag8 && n <= 0xff)
        appendTagged(out, tag8, n, 1);
    else if (n <= 0xffff)
        appendTagged(out, tag16, n, 2);
    else
        appendTagged(out, tag32, n, 4);
}

void encodeUInt(QByteArray &out, quint64 v)
{
    if (v <= 0x7f)
        out.append(char(v));
    else if (v <= 0xff)
        appendTagged(out, 0xcc, v, 1);
    else if (v <= 0xffff)
        appendTagged(out, 0xcd, v, 2);
    else if (v <= 0xffffffff)
        appendTagged(out, 0xce, v, 4);
    else
        appendTagged(out, 0xcf, v, 8);
}

void encodeInt(QByteArray &out, qint64 v)
{
    if (v >= 0)
        encodeUInt(out, quint64(v));
    else if (v >= -32)
        out.append(char(v));
    else if (v >= std::numeric_limits<qint8>::min())
        appendTagged(out, 0xd0, quint64(v), 1);
    else if (v >= std::numeric_limits<qint16>::min())
        appendTagged(out, 0xd1, quint64(v), 2);
    else if (v >= std::numeric_limits<qint32>::min())
        appendTagged(out, 0xd2, quint64(v), 4);
    else
        appendTagged(out, 0xd3, quint64(v), 8);
}

void encodeTo(QByteArray &out, const QVariant &v)
{
    switch (v.userType()) {
    case QMetaType::UnknownType:
    case QMetaType::Nullptr:
        out.append(char(0xc0));
        return;
    case QMetaType::Bool:
        out.append(char(v.toBool() ? 0xc3 : 0xc2));
        return;
    case QMetaType::Int:
    case QMetaType::LongLong:
        encodeInt(out, v.toLongLong());
        return;
    case QMetaType::UInt:
    case QMetaType::ULongLong:
        encodeUInt(out, v.toULongLong());
        return;
    case QMetaType::Float:
    case QMetaType::Double:
        appendTagged(out, 0xcb, std::bit_cast<quint64>(v.toDouble()), 8);
        return;
    case QMetaType::QString: {
        const QByteArray utf8 = v.toString().toUtf8();
        if (utf8.size() <= 31)
            out.append(char(0xa0 | utf8.size()));
        else
            appendLength(out, utf8.size(), 0xd9, 0xda, 0xdb);
        out.append(utf8);
        return;
    }
    case QMetaType::QByteArray: {
        const QByteArray bytes = v.toByteArray();
        appendLength(out, bytes.size(), 0xc4, 0xc5, 0xc6);
        out.append(bytes);
        return;
    }
    case QMetaType::QVariantList:
    case QMetaType::QStringList: {
        const QVariantList list = v.toList();
        if (list.size() <= 15)
            out.append(char(0x90 | list.size()));
        else
            appendLength(out, list.size(), 0, 0xdc, 0xdd);
        for (const QVariant &item : list)
            encodeTo(out, item);
        return;
    }
    case QMetaType::QVariantMap: {
        const QVariantMap map = v.toMap();
        if (map.size() <= 15)
            out.append(char(0x80 | map.size()));
        else
            appendLength(out, map.size(), 0, 0xde, 0xdf);
        for (auto it = map.cbegin(); it != map.cend(); ++it) {
            encodeTo(out, it.key());
            encodeTo(out, it.value());
        }
        return;
    }
    default:
        qWarning("msgpack: cannot encode QVariant of type %s, sending nil", v.typeName());
        out.append(char(0xc0));
    }
}

// Reads one value starting at `pos`. Every method returns false when the buffer
// ends early; the caller then discards `pos` and retries once more bytes arrive.
struct Reader {
    const QByteArray &buf;
    qsizetype pos;

    bool has(quint64 n) const { return quint64(buf.size() - pos) >= n; }

    bool readUInt(int bytes, quint64 &v)
    {
        if (!has(bytes))
            return false;
        v = 0;
        for (int i = 0; i < bytes; ++i)
            v = (v << 8) | uchar(buf[pos + i]);
        pos += bytes;
        return true;
    }

    bool str(quint64 n, QVariant &out)
    {
        if (!has(n))
            return false;
        out = QString::fromUtf8(buf.constData() + pos, qsizetype(n));
        pos += n;
        return true;
    }

    bool bin(quint64 n, QVariant &out)
    {
        if (!has(n))
            return false;
        out = QByteArray(buf.constData() + pos, qsizetype(n));
        pos += n;
        return true;
    }

    bool array(quint64 n, QVariant &out)
    {
        QVariantList list;
        for (quint64 i = 0; i < n; ++i) {
            QVariant item;
            if (!value(item))
                return false;
            list.append(item);
        }
        out = list;
        return true;
    }

    bool map(quint64 n, QVariant &out)
    {
        QVariantMap result;
        for (quint64 i = 0; i < n; ++i) {
            QVariant key, item;
            if (!value(key) || !value(item))
                return false;
            result.insert(key.toString(), item);
        }
        out = result;
        return true;
    }

    bool ext(quint64 n, QVariant &out)
    {
        if (!has(1 + n))
            return false;
        ++pos; // ext type id: nvim uses it for Buffer/Window/Tabpage, we don't need it
        const QByteArray payload = buf.mid(pos, qsizetype(n));
        pos += n;
        Reader inner{payload, 0};
        QVariant wrapped;
        const bool whole = inner.value(wrapped) && inner.pos == payload.size();
        out = whole ? wrapped : QVariant(payload);
        return true;
    }

    bool value(QVariant &out)
    {
        if (!has(1))
            return false;
        const uchar tag = uchar(buf[pos++]);
        quint64 n = 0;

        if (tag <= 0x7f) {
            out = qint64(tag);
            return true;
        }
        if (tag >= 0xe0) {
            out = qint64(qint8(tag));
            return true;
        }
        if ((tag & 0xf0) == 0x80)
            return map(tag & 0x0f, out);
        if ((tag & 0xf0) == 0x90)
            return array(tag & 0x0f, out);
        if ((tag & 0xe0) == 0xa0)
            return str(tag & 0x1f, out);

        switch (tag) {
        case 0xc0: out = QVariant(); return true;
        case 0xc2: out = false; return true;
        case 0xc3: out = true; return true;
        case 0xc4: return readUInt(1, n) && bin(n, out);
        case 0xc5: return readUInt(2, n) && bin(n, out);
        case 0xc6: return readUInt(4, n) && bin(n, out);
        case 0xc7: return readUInt(1, n) && ext(n, out);
        case 0xc8: return readUInt(2, n) && ext(n, out);
        case 0xc9: return readUInt(4, n) && ext(n, out);
        case 0xca:
            if (!readUInt(4, n))
                return false;
            out = double(std::bit_cast<float>(quint32(n)));
            return true;
        case 0xcb:
            if (!readUInt(8, n))
                return false;
            out = std::bit_cast<double>(n);
            return true;
        case 0xcc: case 0xcd: case 0xce: case 0xcf:
            if (!readUInt(1 << (tag - 0xcc), n))
                return false;
            if (n > quint64(std::numeric_limits<qint64>::max()))
                out = QVariant(n);
            else
                out = qint64(n);
            return true;
        case 0xd0: if (!readUInt(1, n)) return false; out = qint64(qint8(n)); return true;
        case 0xd1: if (!readUInt(2, n)) return false; out = qint64(qint16(n)); return true;
        case 0xd2: if (!readUInt(4, n)) return false; out = qint64(qint32(n)); return true;
        case 0xd3: if (!readUInt(8, n)) return false; out = qint64(n); return true;
        case 0xd4: case 0xd5: case 0xd6: case 0xd7: case 0xd8:
            return ext(1 << (tag - 0xd4), out);
        case 0xd9: return readUInt(1, n) && str(n, out);
        case 0xda: return readUInt(2, n) && str(n, out);
        case 0xdb: return readUInt(4, n) && str(n, out);
        case 0xdc: return readUInt(2, n) && array(n, out);
        case 0xdd: return readUInt(4, n) && array(n, out);
        case 0xde: return readUInt(2, n) && map(n, out);
        case 0xdf: return readUInt(4, n) && map(n, out);
        default: // 0xc1 is reserved and never sent
            out = QVariant();
            return true;
        }
    }
};

} // namespace

QByteArray encode(const QVariant &value)
{
    QByteArray out;
    encodeTo(out, value);
    return out;
}

void Decoder::feed(const QByteArray &data)
{
    m_buffer.remove(0, m_pos);
    m_pos = 0;
    m_buffer.append(data);
}

bool Decoder::next(QVariant &value)
{
    Reader reader{m_buffer, m_pos};
    if (!reader.value(value))
        return false;
    m_pos = reader.pos;
    return true;
}

} // namespace msgpack
