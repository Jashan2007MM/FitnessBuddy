#pragma once

#include <QList>
#include <QString>

// Built-in reference data so logging a meal or a workout takes a couple of
// clicks. Values are typical/approximate and always editable by the user.
namespace fb::catalog {

struct Food {
    QString name;
    QString serving;     // e.g. "1 cup cooked"
    int calories;
    double protein;
    double carbs;
    double fat;
};

struct WorkoutCategory {
    QString name;
    double met;          // metabolic equivalent, used for the calorie estimate
};

struct TemplateExercise {
    QString name;
    int sets;
    int reps;
    double weightKg;
};

struct WorkoutTemplate {
    QString name;
    QString category;
    int durationMin;
    QList<TemplateExercise> exercises;
};

const QList<Food> &foods();
const QList<WorkoutCategory> &workoutCategories();
double metForCategory(const QString &category);
const QList<WorkoutTemplate> &workoutTemplates();
const QStringList &exerciseNames();

} // namespace fb::catalog
