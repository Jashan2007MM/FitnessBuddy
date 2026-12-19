#include "repo/WeightRepository.h"

#include "core/AppEvents.h"
#include "core/DatabaseManager.h"

using namespace fb;

namespace {
WeightEntry read(DbQuery &q)
{
    WeightEntry e;
    e.id = q.toLongLong(0);
    e.date = q.date(1);
    e.kg = q.toDouble(2);
    e.note = q.str(3);
    return e;
}
const char *kSelect = "SELECT id, entry_date, weight_kg, note FROM weight_entries ";
} // namespace

bool WeightRepository::syncProfileWeight(qint64 userId)
{
    DbQuery q(QStringLiteral(
        "UPDATE profiles SET weight_kg = COALESCE("
        "(SELECT weight_kg FROM weight_entries WHERE user_id = ? ORDER BY entry_date DESC LIMIT 1), weight_kg) "
        "WHERE user_id = ?"));
    q.bind(userId).bind(userId);
    return q.exec();
}

bool WeightRepository::upsert(qint64 userId, const QDate &date, double kg, const QString &note)
{
    DbTransaction tx;
    if (!tx.ok())
        return false;
    DbQuery q(QStringLiteral(
        "INSERT INTO weight_entries (user_id, entry_date, weight_kg, note) VALUES (?,?,?,?) "
        "ON CONFLICT(user_id, entry_date) DO UPDATE SET weight_kg = excluded.weight_kg, note = excluded.note"));
    q.bind(userId).bind(date).bind(kg).bind(note.trimmed());
    if (!q.exec() || !syncProfileWeight(userId) || !tx.commit())
        return false;
    AppEvents::instance().notify(Domain::Weight | Domain::Profile);
    return true;
}

bool WeightRepository::remove(qint64 userId, qint64 entryId)
{
    DbTransaction tx;
    if (!tx.ok())
        return false;
    DbQuery q(QStringLiteral("DELETE FROM weight_entries WHERE id = ? AND user_id = ?"));
    q.bind(entryId).bind(userId);
    if (!q.exec() || q.rowsAffected() != 1 || !syncProfileWeight(userId) || !tx.commit())
        return false;
    AppEvents::instance().notify(Domain::Weight | Domain::Profile);
    return true;
}

QList<WeightEntry> WeightRepository::all(qint64 userId)
{
    QList<WeightEntry> out;
    DbQuery q(QString::fromLatin1(kSelect) + QStringLiteral("WHERE user_id = ? ORDER BY entry_date ASC"));
    q.bind(userId);
    if (q.exec())
        while (q.next())
            out.append(read(q));
    return out;
}

QList<WeightEntry> WeightRepository::range(qint64 userId, const QDate &from, const QDate &to)
{
    QList<WeightEntry> out;
    DbQuery q(QString::fromLatin1(kSelect)
              + QStringLiteral("WHERE user_id = ? AND entry_date BETWEEN ? AND ? ORDER BY entry_date ASC"));
    q.bind(userId).bind(from).bind(to);
    if (q.exec())
        while (q.next())
            out.append(read(q));
    return out;
}

std::optional<WeightEntry> WeightRepository::latest(qint64 userId)
{
    DbQuery q(QString::fromLatin1(kSelect) + QStringLiteral("WHERE user_id = ? ORDER BY entry_date DESC LIMIT 1"));
    q.bind(userId);
    if (q.exec() && q.next())
        return read(q);
    return std::nullopt;
}

std::optional<WeightEntry> WeightRepository::first(qint64 userId)
{
    DbQuery q(QString::fromLatin1(kSelect) + QStringLiteral("WHERE user_id = ? ORDER BY entry_date ASC LIMIT 1"));
    q.bind(userId);
    if (q.exec() && q.next())
        return read(q);
    return std::nullopt;
}
