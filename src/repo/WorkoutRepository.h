#pragma once

#include "core/Models.h"

class WorkoutRepository
{
public:
    static std::optional<qint64> add(qint64 userId, const fb::Workout &workout);   // with exercises
    static bool update(qint64 userId, const fb::Workout &workout);                 // replaces exercises
    static bool remove(qint64 userId, qint64 workoutId);
    // Marks a workout done/undone. Passing caloriesBurned >= 0 also stores it.
    static bool setCompleted(qint64 userId, qint64 workoutId, bool completed, int caloriesBurned = -1);
    static bool setExerciseDone(qint64 userId, qint64 exerciseId, bool done);
    static QList<fb::Workout> forDate(qint64 userId, const QDate &date);
    static std::optional<fb::Workout> get(qint64 userId, qint64 workoutId);

private:
    static bool insertExercises(qint64 workoutId, const QList<fb::Exercise> &list);
    static QList<fb::Exercise> exercisesOf(qint64 workoutId);
};
