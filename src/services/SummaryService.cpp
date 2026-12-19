#include "services/SummaryService.h"

#include "core/DatabaseManager.h"

using namespace fb;

QMap<QDate, DaySummary> SummaryService::range(qint64 userId, const QDate &from, const QDate &to)
{
    QMap<QDate, DaySummary> out;
    for (QDate d = from; d <= to; d = d.addDays(1)) {
        DaySummary s;
        s.date = d;
        out.insert(d, s);
    }

    {   // meals
        DbQuery q(QStringLiteral(
            "SELECT meal_date, "
            "SUM(CASE WHEN eaten=1 THEN calories ELSE 0 END), "
            "SUM(CASE WHEN eaten=1 THEN protein_g ELSE 0 END), "
            "SUM(CASE WHEN eaten=1 THEN carbs_g ELSE 0 END), "
            "SUM(CASE WHEN eaten=1 THEN fat_g ELSE 0 END), "
            "SUM(CASE WHEN eaten=0 THEN calories ELSE 0 END), "
            "SUM(CASE WHEN eaten=1 THEN 1 ELSE 0 END) "
            "FROM meals WHERE user_id = ? AND meal_date BETWEEN ? AND ? GROUP BY meal_date"));
        q.bind(userId).bind(from).bind(to);
        if (q.exec()) {
            while (q.next()) {
                const QDate d = q.date(0);
                if (!out.contains(d)) continue;
                DaySummary &s = out[d];
                s.caloriesIn = q.toInt(1);
                s.protein = q.toDouble(2);
                s.carbs = q.toDouble(3);
                s.fat = q.toDouble(4);
                s.caloriesPlanned = q.toInt(5);
                s.mealsEaten = q.toInt(6);
            }
        }
    }
    {   // water
        DbQuery q(QStringLiteral(
            "SELECT log_date, SUM(amount_ml) FROM water_logs "
            "WHERE user_id = ? AND log_date BETWEEN ? AND ? GROUP BY log_date"));
        q.bind(userId).bind(from).bind(to);
        if (q.exec())
            while (q.next())
                if (out.contains(q.date(0)))
                    out[q.date(0)].waterMl = q.toInt(1);
    }
    {   // workouts
        DbQuery q(QStringLiteral(
            "SELECT workout_date, COUNT(*), "
            "SUM(CASE WHEN completed=1 THEN 1 ELSE 0 END), "
            "SUM(CASE WHEN completed=1 THEN duration_min ELSE 0 END), "
            "SUM(CASE WHEN completed=1 THEN calories_burned ELSE 0 END) "
            "FROM workouts WHERE user_id = ? AND workout_date BETWEEN ? AND ? GROUP BY workout_date"));
        q.bind(userId).bind(from).bind(to);
        if (q.exec()) {
            while (q.next()) {
                const QDate d = q.date(0);
                if (!out.contains(d)) continue;
                DaySummary &s = out[d];
                s.workoutsPlanned = q.toInt(1);
                s.workoutsDone = q.toInt(2);
                s.workoutMinutes = q.toInt(3);
                s.caloriesBurned = q.toInt(4);
            }
        }
    }
    {   // weight
        DbQuery q(QStringLiteral(
            "SELECT entry_date, weight_kg FROM weight_entries "
            "WHERE user_id = ? AND entry_date BETWEEN ? AND ?"));
        q.bind(userId).bind(from).bind(to);
        if (q.exec())
            while (q.next())
                if (out.contains(q.date(0)))
                    out[q.date(0)].weightKg = q.toDouble(1);
    }
    return out;
}

DaySummary SummaryService::day(qint64 userId, const QDate &date)
{
    return range(userId, date, date).value(date);
}

QSet<QDate> SummaryService::activeDates(qint64 userId, const QDate &from, const QDate &to)
{
    QSet<QDate> set;
    const auto r = range(userId, from, to);
    for (auto it = r.cbegin(); it != r.cend(); ++it)
        if (it.value().hasActivity() || it.value().workoutsPlanned > 0 || it.value().caloriesPlanned > 0)
            set.insert(it.key());
    return set;
}

int SummaryService::streak(qint64 userId, const QDate &today)
{
    const auto r = range(userId, today.addDays(-400), today);
    QDate d = today;
    if (!r.value(d).hasActivity())
        d = d.addDays(-1);
    int n = 0;
    while (r.contains(d) && r.value(d).hasActivity()) {
        ++n;
        d = d.addDays(-1);
    }
    return n;
}
