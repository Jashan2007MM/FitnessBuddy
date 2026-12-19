#include "repo/WorkoutRepository.h"

#include "core/AppEvents.h"
#include "core/DatabaseManager.h"

using namespace fb;

namespace {
const char *kSelect =
    "SELECT id, workout_date, name, category, duration_min, calories_burned, notes, completed FROM workouts ";

fb::Workout read(DbQuery &q)
{
    fb::Workout w;
    w.id = q.toLongLong(0);
    w.date = q.date(1);
    w.name = q.str(2);
    w.category = q.str(3);
    w.durationMin = q.toInt(4);
    w.caloriesBurned = q.toInt(5);
    w.notes = q.str(6);
    w.completed = q.toBool(7);
    return w;
}
} // namespace

bool WorkoutRepository::insertExercises(qint64 workoutId, const QList<fb::Exercise> &list)
{
    int pos = 0;
    for (const fb::Exercise &e : list) {
        if (e.name.trimmed().isEmpty())
            continue;
        DbQuery q(QStringLiteral(
            "INSERT INTO exercises (workout_id, position, name, sets, reps, weight_kg, done) VALUES (?,?,?,?,?,?,?)"));
        q.bind(workoutId).bind(pos++).bind(e.name.trimmed()).bind(e.sets).bind(e.reps)
            .bind(e.weightKg).bind(e.done ? 1 : 0);
        if (!q.exec())
            return false;
    }
    return true;
}

QList<fb::Exercise> WorkoutRepository::exercisesOf(qint64 workoutId)
{
    QList<fb::Exercise> out;
    DbQuery q(QStringLiteral(
        "SELECT id, name, sets, reps, weight_kg, done FROM exercises WHERE workout_id = ? ORDER BY position, id"));
    q.bind(workoutId);
    if (q.exec()) {
        while (q.next()) {
            fb::Exercise e;
            e.id = q.toLongLong(0);
            e.name = q.str(1);
            e.sets = q.toInt(2);
            e.reps = q.toInt(3);
            e.weightKg = q.toDouble(4);
            e.done = q.toBool(5);
            out.append(e);
        }
    }
    return out;
}

std::optional<qint64> WorkoutRepository::add(qint64 userId, const fb::Workout &w)
{
    DbTransaction tx;
    if (!tx.ok())
        return std::nullopt;
    DbQuery q(QStringLiteral(
        "INSERT INTO workouts (user_id, workout_date, name, category, duration_min, calories_burned, notes, completed, completed_at, created_at) "
        "VALUES (?,?,?,?,?,?,?,?,?,?)"));
    q.bind(userId).bind(w.date).bind(w.name.trimmed()).bind(w.category).bind(w.durationMin)
        .bind(w.caloriesBurned).bind(w.notes.trimmed()).bind(w.completed ? 1 : 0)
        .bindNullable(w.completed ? fb::db::nowIso() : QString())
        .bind(fb::db::nowIso());
    if (!q.exec())
        return std::nullopt;
    const qint64 id = q.lastInsertId();
    if (!insertExercises(id, w.exercises) || !tx.commit())
        return std::nullopt;
    AppEvents::instance().notify(Domain::Workouts);
    return id;
}

bool WorkoutRepository::update(qint64 userId, const fb::Workout &w)
{
    DbTransaction tx;
    if (!tx.ok())
        return false;
    DbQuery q(QStringLiteral(
        "UPDATE workouts SET workout_date=?, name=?, category=?, duration_min=?, calories_burned=?, notes=? "
        "WHERE id=? AND user_id=?"));
    q.bind(w.date).bind(w.name.trimmed()).bind(w.category).bind(w.durationMin).bind(w.caloriesBurned)
        .bind(w.notes.trimmed()).bind(w.id).bind(userId);
    if (!q.exec() || q.rowsAffected() != 1)
        return false;
    DbQuery del(QStringLiteral("DELETE FROM exercises WHERE workout_id = ?"));
    del.bind(w.id);
    if (!del.exec() || !insertExercises(w.id, w.exercises) || !tx.commit())
        return false;
    AppEvents::instance().notify(Domain::Workouts);
    return true;
}

bool WorkoutRepository::remove(qint64 userId, qint64 workoutId)
{
    DbQuery q(QStringLiteral("DELETE FROM workouts WHERE id = ? AND user_id = ?"));
    q.bind(workoutId).bind(userId);
    if (!q.exec() || q.rowsAffected() != 1)
        return false;
    AppEvents::instance().notify(Domain::Workouts);
    return true;
}

bool WorkoutRepository::setCompleted(qint64 userId, qint64 workoutId, bool completed, int caloriesBurned)
{
    DbTransaction tx;
    if (!tx.ok())
        return false;
    DbQuery q(QStringLiteral(
        "UPDATE workouts SET completed = ?, completed_at = ?, "
        "calories_burned = CASE WHEN ? >= 0 THEN ? ELSE calories_burned END WHERE id = ? AND user_id = ?"));
    q.bind(completed ? 1 : 0)
        .bindNullable(completed ? fb::db::nowIso() : QString())
        .bind(caloriesBurned).bind(caloriesBurned).bind(workoutId).bind(userId);
    if (!q.exec() || q.rowsAffected() != 1)
        return false;
    // Ticking a whole workout ticks every exercise; un-ticking clears them.
    DbQuery ex(QStringLiteral("UPDATE exercises SET done = ? WHERE workout_id = ?"));
    ex.bind(completed ? 1 : 0).bind(workoutId);
    if (!ex.exec() || !tx.commit())
        return false;
    AppEvents::instance().notify(Domain::Workouts);
    return true;
}

bool WorkoutRepository::setExerciseDone(qint64 userId, qint64 exerciseId, bool done)
{
    DbQuery q(QStringLiteral(
        "UPDATE exercises SET done = ? WHERE id = ? AND workout_id IN (SELECT id FROM workouts WHERE user_id = ?)"));
    q.bind(done ? 1 : 0).bind(exerciseId).bind(userId);
    if (!q.exec() || q.rowsAffected() != 1)
        return false;
    AppEvents::instance().notify(Domain::Workouts);
    return true;
}

QList<fb::Workout> WorkoutRepository::forDate(qint64 userId, const QDate &date)
{
    QList<fb::Workout> out;
    {
        DbQuery q(QString::fromLatin1(kSelect) + QStringLiteral("WHERE user_id = ? AND workout_date = ? ORDER BY id ASC"));
        q.bind(userId).bind(date);
        if (q.exec())
            while (q.next())
                out.append(read(q));
    }
    for (fb::Workout &w : out)
        w.exercises = exercisesOf(w.id);
    return out;
}

std::optional<fb::Workout> WorkoutRepository::get(qint64 userId, qint64 workoutId)
{
    DbQuery q(QString::fromLatin1(kSelect) + QStringLiteral("WHERE id = ? AND user_id = ?"));
    q.bind(workoutId).bind(userId);
    if (!q.exec() || !q.next())
        return std::nullopt;
    fb::Workout w = read(q);
    w.exercises = exercisesOf(w.id);
    return w;
}
