#include "repo/SettingsRepository.h"

#include "core/AppEvents.h"
#include "core/DatabaseManager.h"

QString SettingsRepository::get(qint64 userId, const QString &key, const QString &fallback)
{
    DbQuery q(QStringLiteral("SELECT value FROM user_settings WHERE user_id = ? AND key = ?"));
    q.bind(userId).bind(key);
    if (q.exec() && q.next())
        return q.str(0);
    return fallback;
}

bool SettingsRepository::set(qint64 userId, const QString &key, const QString &value)
{
    DbQuery q(QStringLiteral(
        "INSERT INTO user_settings (user_id, key, value) VALUES (?,?,?) "
        "ON CONFLICT(user_id, key) DO UPDATE SET value = excluded.value"));
    q.bind(userId).bind(key).bind(value);
    if (!q.exec())
        return false;
    AppEvents::instance().notify(Domain::Settings);
    return true;
}
