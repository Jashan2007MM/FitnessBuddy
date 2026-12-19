#include "repo/MealRepository.h"

#include "core/AppEvents.h"
#include "core/DatabaseManager.h"

using namespace fb;

namespace {
const char *kSelect =
    "SELECT id, user_id, meal_date, meal_type, name, servings, calories, protein_g, carbs_g, fat_g, eaten "
    "FROM meals ";

fb::Meal read(DbQuery &q)
{
    fb::Meal m;
    m.id = q.toLongLong(0);
    m.userId = q.toLongLong(1);
    m.date = q.date(2);
    m.type = fb::mealTypeFromDb(q.str(3));
    m.name = q.str(4);
    m.servings = q.toDouble(5);
    m.calories = q.toInt(6);
    m.protein = q.toDouble(7);
    m.carbs = q.toDouble(8);
    m.fat = q.toDouble(9);
    m.eaten = q.toBool(10);
    return m;
}
} // namespace

std::optional<qint64> MealRepository::add(const fb::Meal &m)
{
    DbQuery q(QStringLiteral(
        "INSERT INTO meals (user_id, meal_date, meal_type, name, servings, calories, protein_g, carbs_g, fat_g, eaten, created_at) "
        "VALUES (?,?,?,?,?,?,?,?,?,?,?)"));
    q.bind(m.userId).bind(m.date).bind(fb::toDb(m.type)).bind(m.name.trimmed()).bind(m.servings)
        .bind(m.calories).bind(m.protein).bind(m.carbs).bind(m.fat).bind(m.eaten ? 1 : 0)
        .bind(fb::db::nowIso());
    if (!q.exec())
        return std::nullopt;
    AppEvents::instance().notify(Domain::Meals);
    return q.lastInsertId();
}

bool MealRepository::update(const fb::Meal &m)
{
    DbQuery q(QStringLiteral(
        "UPDATE meals SET meal_date=?, meal_type=?, name=?, servings=?, calories=?, protein_g=?, carbs_g=?, "
        "fat_g=?, eaten=? WHERE id=? AND user_id=?"));
    q.bind(m.date).bind(fb::toDb(m.type)).bind(m.name.trimmed()).bind(m.servings).bind(m.calories)
        .bind(m.protein).bind(m.carbs).bind(m.fat).bind(m.eaten ? 1 : 0).bind(m.id).bind(m.userId);
    if (!q.exec() || q.rowsAffected() != 1)
        return false;
    AppEvents::instance().notify(Domain::Meals);
    return true;
}

bool MealRepository::remove(qint64 userId, qint64 mealId)
{
    DbQuery q(QStringLiteral("DELETE FROM meals WHERE id = ? AND user_id = ?"));
    q.bind(mealId).bind(userId);
    if (!q.exec() || q.rowsAffected() != 1)
        return false;
    AppEvents::instance().notify(Domain::Meals);
    return true;
}

bool MealRepository::setEaten(qint64 userId, qint64 mealId, bool eaten)
{
    DbQuery q(QStringLiteral("UPDATE meals SET eaten = ? WHERE id = ? AND user_id = ?"));
    q.bind(eaten ? 1 : 0).bind(mealId).bind(userId);
    if (!q.exec() || q.rowsAffected() != 1)
        return false;
    AppEvents::instance().notify(Domain::Meals);
    return true;
}

QList<fb::Meal> MealRepository::forDate(qint64 userId, const QDate &date)
{
    QList<fb::Meal> out;
    DbQuery q(QString::fromLatin1(kSelect) + QStringLiteral("WHERE user_id = ? AND meal_date = ? ORDER BY id ASC"));
    q.bind(userId).bind(date);
    if (q.exec())
        while (q.next())
            out.append(read(q));
    return out;
}

std::optional<fb::Meal> MealRepository::get(qint64 userId, qint64 mealId)
{
    DbQuery q(QString::fromLatin1(kSelect) + QStringLiteral("WHERE id = ? AND user_id = ?"));
    q.bind(mealId).bind(userId);
    if (q.exec() && q.next())
        return read(q);
    return std::nullopt;
}

int MealRepository::copyDay(qint64 userId, const QDate &from, const QDate &to, bool asPlanned)
{
    const QList<fb::Meal> source = forDate(userId, from);
    if (source.isEmpty())
        return 0;
    DbTransaction tx;
    if (!tx.ok())
        return -1;
    for (fb::Meal m : source) {
        m.id = 0;
        m.date = to;
        m.eaten = !asPlanned;
        DbQuery q(QStringLiteral(
            "INSERT INTO meals (user_id, meal_date, meal_type, name, servings, calories, protein_g, carbs_g, fat_g, eaten, created_at) "
            "VALUES (?,?,?,?,?,?,?,?,?,?,?)"));
        q.bind(userId).bind(m.date).bind(fb::toDb(m.type)).bind(m.name).bind(m.servings).bind(m.calories)
            .bind(m.protein).bind(m.carbs).bind(m.fat).bind(m.eaten ? 1 : 0).bind(fb::db::nowIso());
        if (!q.exec())
            return -1;
    }
    if (!tx.commit())
        return -1;
    AppEvents::instance().notify(Domain::Meals);
    return source.size();
}
