#include "repo/WaterRepository.h"

#include "core/AppEvents.h"
#include "core/DatabaseManager.h"

using namespace fb;

std::optional<qint64> WaterRepository::add(qint64 userId, const QDate &date, int ml)
{
    if (ml <= 0)
        return std::nullopt;
    DbQuery q(QStringLiteral("INSERT INTO water_logs (user_id, log_date, amount_ml, logged_at) VALUES (?,?,?,?)"));
    q.bind(userId).bind(date).bind(ml).bind(fb::db::nowIso());
    if (!q.exec())
        return std::nullopt;
    AppEvents::instance().notify(Domain::Water);
    return q.lastInsertId();
}

bool WaterRepository::remove(qint64 userId, qint64 logId)
{
    DbQuery q(QStringLiteral("DELETE FROM water_logs WHERE id = ? AND user_id = ?"));
    q.bind(logId).bind(userId);
    if (!q.exec() || q.rowsAffected() != 1)
        return false;
    AppEvents::instance().notify(Domain::Water);
    return true;
}

int WaterRepository::total(qint64 userId, const QDate &date)
{
    DbQuery q(QStringLiteral("SELECT COALESCE(SUM(amount_ml),0) FROM water_logs WHERE user_id = ? AND log_date = ?"));
    q.bind(userId).bind(date);
    return (q.exec() && q.next()) ? q.toInt(0) : 0;
}

QList<WaterLog> WaterRepository::logs(qint64 userId, const QDate &date)
{
    QList<WaterLog> out;
    DbQuery q(QStringLiteral(
        "SELECT id, log_date, amount_ml, logged_at FROM water_logs WHERE user_id = ? AND log_date = ? "
        "ORDER BY logged_at DESC, id DESC"));
    q.bind(userId).bind(date);
    if (q.exec()) {
        while (q.next()) {
            WaterLog w;
            w.id = q.toLongLong(0);
            w.date = q.date(1);
            w.ml = q.toInt(2);
            w.loggedAt = QDateTime::fromString(q.str(3), Qt::ISODate);
            out.append(w);
        }
    }
    return out;
}

QMap<QDate, int> WaterRepository::totals(qint64 userId, const QDate &from, const QDate &to)
{
    QMap<QDate, int> out;
    DbQuery q(QStringLiteral(
        "SELECT log_date, SUM(amount_ml) FROM water_logs WHERE user_id = ? AND log_date BETWEEN ? AND ? "
        "GROUP BY log_date"));
    q.bind(userId).bind(from).bind(to);
    if (q.exec())
        while (q.next())
            out.insert(q.date(0), q.toInt(1));
    return out;
}
