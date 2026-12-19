#pragma once

#include <QString>

// Per-user key/value preferences (theme, accent colour, ...).
class SettingsRepository
{
public:
    static QString get(qint64 userId, const QString &key, const QString &fallback = QString());
    static bool set(qint64 userId, const QString &key, const QString &value);
};
