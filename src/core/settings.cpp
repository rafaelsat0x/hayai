#include "core/settings.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonParseError>

QJsonObject Settings::defaults()
{
    return {
        {QStringLiteral("editor.fontFamily"), QStringLiteral("monospace")},
        {QStringLiteral("editor.fontSize"), 12},
        {QStringLiteral("fileTree.width"), 260},
        {QStringLiteral("fileTree.showHidden"), false},
        {QStringLiteral("nvim.path"), QStringLiteral("nvim")},
        {QStringLiteral("keymap.focusTree"), QStringLiteral("Alt+H")},
        {QStringLiteral("keymap.focusEditor"), QStringLiteral("Alt+L")},
        {QStringLiteral("keymap.toggleTree"), QStringLiteral("Alt+B")},
    };
}

Settings Settings::load(const QString &path)
{
    Settings settings;
    settings.m_values = defaults();

    QFile file(path);
    if (!file.exists())
        return settings;
    if (!file.open(QIODevice::ReadOnly)) {
        settings.m_warnings << QStringLiteral("%1: cannot read file").arg(path);
        return settings;
    }

    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError) {
        settings.m_warnings << QStringLiteral("%1: invalid JSON at offset %2: %3")
                                   .arg(path)
                                   .arg(error.offset)
                                   .arg(error.errorString());
        return settings;
    }
    if (!doc.isObject()) {
        settings.m_warnings << QStringLiteral("%1: expected a JSON object").arg(path);
        return settings;
    }

    const QJsonObject user = doc.object();
    for (auto it = user.constBegin(); it != user.constEnd(); ++it) {
        const QJsonValue fallback = settings.m_values.value(it.key());
        if (fallback.isUndefined()) {
            settings.m_warnings << QStringLiteral("%1: unknown setting \"%2\"").arg(path, it.key());
            continue;
        }
        if (it.value().type() != fallback.type()) {
            settings.m_warnings << QStringLiteral("%1: \"%2\" has the wrong type, using the default")
                                       .arg(path, it.key());
            continue;
        }
        settings.m_values.insert(it.key(), it.value());
    }
    return settings;
}
