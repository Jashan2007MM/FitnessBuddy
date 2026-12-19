#pragma once
// Plain data types shared by the repositories, services and the UI.
// No Qt Widgets and no SQL in here.

#include <QDate>
#include <QDateTime>
#include <QList>
#include <QString>
#include <optional>

namespace fb {

// ---------------------------------------------------------------- enums ---

enum class Sex { Female, Male, Other };
enum class ActivityLevel { Sedentary, Light, Moderate, Active, VeryActive };
enum class Goal { Lose, Maintain, Gain };
enum class MealType { Breakfast, Lunch, Dinner, Snack };

inline QString toDb(Sex s)
{
    switch (s) {
    case Sex::Male: return QStringLiteral("male");
    case Sex::Other: return QStringLiteral("other");
    default: return QStringLiteral("female");
    }
}
inline Sex sexFromDb(const QString &s)
{
    if (s == QLatin1String("male")) return Sex::Male;
    if (s == QLatin1String("other")) return Sex::Other;
    return Sex::Female;
}
inline QString label(Sex s)
{
    switch (s) {
    case Sex::Male: return QStringLiteral("Male");
    case Sex::Other: return QStringLiteral("Prefer not to say");
    default: return QStringLiteral("Female");
    }
}

inline QString toDb(ActivityLevel a)
{
    switch (a) {
    case ActivityLevel::Sedentary: return QStringLiteral("sedentary");
    case ActivityLevel::Moderate: return QStringLiteral("moderate");
    case ActivityLevel::Active: return QStringLiteral("active");
    case ActivityLevel::VeryActive: return QStringLiteral("very_active");
    default: return QStringLiteral("light");
    }
}
inline ActivityLevel activityFromDb(const QString &s)
{
    if (s == QLatin1String("sedentary")) return ActivityLevel::Sedentary;
    if (s == QLatin1String("moderate")) return ActivityLevel::Moderate;
    if (s == QLatin1String("active")) return ActivityLevel::Active;
    if (s == QLatin1String("very_active")) return ActivityLevel::VeryActive;
    return ActivityLevel::Light;
}
inline QString label(ActivityLevel a)
{
    switch (a) {
    case ActivityLevel::Sedentary: return QStringLiteral("Sedentary - little or no exercise");
    case ActivityLevel::Light: return QStringLiteral("Lightly active - 1-3 days/week");
    case ActivityLevel::Moderate: return QStringLiteral("Moderately active - 3-5 days/week");
    case ActivityLevel::Active: return QStringLiteral("Very active - 6-7 days/week");
    case ActivityLevel::VeryActive: return QStringLiteral("Extra active - physical job or 2x training");
    }
    return {};
}

inline QString toDb(Goal g)
{
    switch (g) {
    case Goal::Lose: return QStringLiteral("lose");
    case Goal::Gain: return QStringLiteral("gain");
    default: return QStringLiteral("maintain");
    }
}
inline Goal goalFromDb(const QString &s)
{
    if (s == QLatin1String("lose")) return Goal::Lose;
    if (s == QLatin1String("gain")) return Goal::Gain;
    return Goal::Maintain;
}
inline QString label(Goal g)
{
    switch (g) {
    case Goal::Lose: return QStringLiteral("Lose weight");
    case Goal::Gain: return QStringLiteral("Build muscle / gain weight");
    default: return QStringLiteral("Maintain weight");
    }
}

inline QString toDb(MealType t)
{
    switch (t) {
    case MealType::Lunch: return QStringLiteral("lunch");
    case MealType::Dinner: return QStringLiteral("dinner");
    case MealType::Snack: return QStringLiteral("snack");
    default: return QStringLiteral("breakfast");
    }
}
inline MealType mealTypeFromDb(const QString &s)
{
    if (s == QLatin1String("lunch")) return MealType::Lunch;
    if (s == QLatin1String("dinner")) return MealType::Dinner;
    if (s == QLatin1String("snack")) return MealType::Snack;
    return MealType::Breakfast;
}
inline QString label(MealType t)
{
    switch (t) {
    case MealType::Lunch: return QStringLiteral("Lunch");
    case MealType::Dinner: return QStringLiteral("Dinner");
    case MealType::Snack: return QStringLiteral("Snacks");
    default: return QStringLiteral("Breakfast");
    }
}

// -------------------------------------------------------------- records ---

struct UserRecord {
    qint64 id = 0;
    QString username;
    QString email;
    QString passwordHash;
    QDateTime createdAt;
};

struct Profile {
    qint64 userId = 0;
    QString fullName;
    Sex sex = Sex::Female;
    QDate birthDate;
    double heightCm = 0;
    double weightKg = 0;
    ActivityLevel activity = ActivityLevel::Light;
    Goal goal = Goal::Maintain;
    double targetWeightKg = 0;
    double weeklyPaceKg = 0.5;
    int calorieTarget = 0;      // 0 = not set yet
    int waterTargetMl = 2500;
    int workoutsPerWeek = 4;

    bool hasBodyData() const { return heightCm > 0 && weightKg > 0 && birthDate.isValid(); }
    int age(const QDate &on = QDate::currentDate()) const
    {
        if (!birthDate.isValid()) return 0;
        int a = on.year() - birthDate.year();
        if (on.month() < birthDate.month()
            || (on.month() == birthDate.month() && on.day() < birthDate.day()))
            --a;
        return a;
    }
    QString shownName(const QString &fallback) const
    {
        const QString first = fullName.trimmed().section(QLatin1Char(' '), 0, 0);
        return first.isEmpty() ? fallback : first;
    }
};

struct WeightEntry {
    qint64 id = 0;
    QDate date;
    double kg = 0;
    QString note;
};

struct WaterLog {
    qint64 id = 0;
    QDate date;
    int ml = 0;
    QDateTime loggedAt;
};

struct Meal {
    qint64 id = 0;
    qint64 userId = 0;
    QDate date;
    MealType type = MealType::Breakfast;
    QString name;
    double servings = 1.0;
    int calories = 0;      // totals for the whole entry (already multiplied by servings)
    double protein = 0;
    double carbs = 0;
    double fat = 0;
    bool eaten = true;     // false = planned only
};

struct Exercise {
    qint64 id = 0;
    QString name;
    int sets = 3;
    int reps = 10;
    double weightKg = 0;
    bool done = false;
};

struct Workout {
    qint64 id = 0;
    QDate date;
    QString name;
    QString category;
    int durationMin = 30;
    int caloriesBurned = 0;
    QString notes;
    bool completed = false;
    QList<Exercise> exercises;
};

struct DaySummary {
    QDate date;
    int caloriesIn = 0;          // eaten only
    double protein = 0;
    double carbs = 0;
    double fat = 0;
    int caloriesPlanned = 0;     // planned but not yet eaten
    int mealsEaten = 0;
    int waterMl = 0;
    int workoutsPlanned = 0;     // all workouts scheduled that day
    int workoutsDone = 0;
    int workoutMinutes = 0;      // completed only
    int caloriesBurned = 0;      // completed only
    std::optional<double> weightKg;

    bool hasActivity() const
    {
        return mealsEaten > 0 || waterMl > 0 || workoutsDone > 0 || weightKg.has_value();
    }
};

} // namespace fb
