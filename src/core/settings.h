#pragma once

#include <QJsonObject>
#include <QJsonValue>
#include <QStringList>

// All settings live in one JSON file with flat dotted keys ("editor.fontSize": 14).
// Values from the file override the built-in defaults; anything invalid is reported
// in warnings() and ignored, so a broken file never stops the editor from starting.
class Settings {
public:
    // Every setting that exists, with its default. The type of each default is the
    // only type accepted from the file.
    static QJsonObject defaults();

    static Settings load(const QString &path);

    // Undefined for keys that don't exist.
    QJsonValue value(const QString &key) const { return m_values.value(key); }
    QStringList warnings() const { return m_warnings; }

private:
    QJsonObject m_values;
    QStringList m_warnings;
};
