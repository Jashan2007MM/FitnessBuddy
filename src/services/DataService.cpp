#include "services/DataService.h"

#include "core/AppEvents.h"
#include "core/DatabaseManager.h"
#include "repo/ProfileRepository.h"

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QTextStream>

using namespace fb;

namespace {

// Runs a SELECT and returns every row as a list of string cells.
QList<QStringList> table(const QString &sql, qint64 userId, int columns)
{
    QList<QStringList> rows;
    DbQuery q(sql);
    q.bind(userId);
    if (q.exec()) {
        while (q.next()) {
            QStringList r;
            for (int i = 0; i < columns; ++i)
                r << q.str(i);
            rows.append(r);
        }
    }
    return rows;
}

QJsonArray toJson(const QList<QStringList> &rows, const QStringList &keys)
{
    QJsonArray arr;
    for (const QStringList &r : rows) {
        QJsonObject o;
        for (int i = 0; i < keys.size(); ++i)
            o.insert(keys[i], r[i]);
        arr.append(o);
    }
    return arr;
}

QString csvCell(const QString &s)
{
    QString v = s;
    // Neutralise spreadsheet formula injection from free-text fields.
    if (!v.isEmpty() && QStringLiteral("=+-@").contains(v.at(0)) && v.toDouble() == 0.0 && v != QLatin1String("0"))
        v.prepend(QLatin1Char('\''));
    if (v.contains(QLatin1Char(',')) || v.contains(QLatin1Char('"')) || v.contains(QLatin1Char('\n'))) {
        v.replace(QLatin1Char('"'), QStringLiteral("\"\""));
        return QLatin1Char('"') + v + QLatin1Char('"');
    }
    return v;
}

bool writeFile(const QString &path, const QByteArray &data, QString *error)
{
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        if (error) *error = f.errorString();
        return false;
    }
    f.write(data);
    if (!f.commit()) {
        if (error) *error = f.errorString();
        return false;
    }
    return true;
}

struct Spec {
    const char *file;
    QString sql;
    QStringList columns;
};

QList<Spec> specs()
{
    return {
        { "weight.csv",
          "SELECT entry_date, weight_kg, note FROM weight_entries WHERE user_id = ? ORDER BY entry_date",
          { "date", "weight_kg", "note" } },
        { "water.csv",
          "SELECT log_date, amount_ml, logged_at FROM water_logs WHERE user_id = ? ORDER BY log_date, id",
          { "date", "amount_ml", "logged_at" } },
        { "meals.csv",
          "SELECT meal_date, meal_type, name, servings, calories, protein_g, carbs_g, fat_g, "
          "CASE eaten WHEN 1 THEN 'eaten' ELSE 'planned' END FROM meals WHERE user_id = ? ORDER BY meal_date, id",
          { "date", "meal_type", "name", "servings", "calories", "protein_g", "carbs_g", "fat_g", "status" } },
        { "workouts.csv",
          "SELECT w.workout_date, w.name, w.category, w.duration_min, w.calories_burned, "
          "CASE w.completed WHEN 1 THEN 'completed' ELSE 'planned' END, "
          "COALESCE(e.name,''), COALESCE(e.sets,''), COALESCE(e.reps,''), COALESCE(e.weight_kg,'') "
          "FROM workouts w LEFT JOIN exercises e ON e.workout_id = w.id "
          "WHERE w.user_id = ? ORDER BY w.workout_date, w.id, e.position",
          { "date", "workout", "category", "duration_min", "calories_burned", "status",
            "exercise", "sets", "reps", "weight_kg" } },
    };
}

} // namespace

bool DataService::exportJson(qint64 userId, const QString &filePath, QString *error)
{
    const Profile p = ProfileRepository::get(userId);
    QJsonObject root;
    root.insert("app", "FitnessBuddy");
    root.insert("exported_at", QDateTime::currentDateTime().toString(Qt::ISODate));

    QJsonObject profile;
    profile.insert("full_name", p.fullName);
    profile.insert("sex", toDb(p.sex));
    profile.insert("birth_date", p.birthDate.toString(Qt::ISODate));
    profile.insert("height_cm", p.heightCm);
    profile.insert("weight_kg", p.weightKg);
    profile.insert("activity_level", toDb(p.activity));
    profile.insert("goal", toDb(p.goal));
    profile.insert("target_weight_kg", p.targetWeightKg);
    profile.insert("calorie_target", p.calorieTarget);
    profile.insert("water_target_ml", p.waterTargetMl);
    profile.insert("workouts_per_week", p.workoutsPerWeek);
    root.insert("profile", profile);

    for (const Spec &s : specs()) {
        const QString name = QString::fromLatin1(s.file).section(QLatin1Char('.'), 0, 0);
        root.insert(name, toJson(table(s.sql, userId, s.columns.size()), s.columns));
    }
    return writeFile(filePath, QJsonDocument(root).toJson(QJsonDocument::Indented), error);
}

bool DataService::exportCsv(qint64 userId, const QString &directory, QString *error)
{
    if (!QDir().mkpath(directory)) {
        if (error) *error = QStringLiteral("Could not create the folder.");
        return false;
    }
    for (const Spec &s : specs()) {
        QString text = s.columns.join(QLatin1Char(',')) + QLatin1Char('\n');
        for (const QStringList &row : table(s.sql, userId, s.columns.size())) {
            QStringList cells;
            for (const QString &c : row)
                cells << csvCell(c);
            text += cells.join(QLatin1Char(',')) + QLatin1Char('\n');
        }
        if (!writeFile(QDir(directory).filePath(QString::fromLatin1(s.file)),
                       QByteArray("\xEF\xBB\xBF") + text.toUtf8(), error))   // BOM so Excel reads UTF-8
            return false;
    }
    return true;
}

bool DataService::clearRecords(qint64 userId)
{
    DbTransaction tx;
    if (!tx.ok())
        return false;
    for (const char *t : { "weight_entries", "water_logs", "meals", "workouts" }) {
        DbQuery q(QStringLiteral("DELETE FROM %1 WHERE user_id = ?").arg(QLatin1String(t)));
        q.bind(userId);
        if (!q.exec())
            return false;
    }
    if (!tx.commit())
        return false;
    AppEvents::instance().notify(Domain::All);
    return true;
}
