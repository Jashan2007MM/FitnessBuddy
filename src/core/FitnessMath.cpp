#include "core/FitnessMath.h"

#include <QtGlobal>
#include <cmath>

namespace fb::math {

double bmi(double weightKg, double heightCm)
{
    if (weightKg <= 0 || heightCm <= 0)
        return 0;
    const double m = heightCm / 100.0;
    return weightKg / (m * m);
}

BmiClass bmiClass(double v)
{
    if (v < 18.5) return BmiClass::Underweight;
    if (v < 25.0) return BmiClass::Normal;
    if (v < 30.0) return BmiClass::Overweight;
    return BmiClass::Obese;
}

QString bmiLabel(BmiClass c)
{
    switch (c) {
    case BmiClass::Underweight: return QStringLiteral("Underweight");
    case BmiClass::Normal: return QStringLiteral("Healthy weight");
    case BmiClass::Overweight: return QStringLiteral("Overweight");
    case BmiClass::Obese: return QStringLiteral("Obesity");
    }
    return {};
}

QString bmiAdvice(BmiClass c)
{
    switch (c) {
    case BmiClass::Underweight:
        return QStringLiteral("Your BMI is below the healthy range. Focus on nutrient-dense meals, "
                              "adequate protein and strength training. Consider speaking with a "
                              "doctor or dietitian if this is unintentional.");
    case BmiClass::Normal:
        return QStringLiteral("You're in the healthy range. Keep up balanced meals, regular "
                              "movement and good hydration to stay there.");
    case BmiClass::Overweight:
        return QStringLiteral("A modest, steady calorie deficit combined with regular activity "
                              "can move you toward the healthy range. Aim for 0.25-0.5 kg per week.");
    case BmiClass::Obese:
        return QStringLiteral("Small, sustainable changes add up. Consider discussing a plan with "
                              "a healthcare professional, and start with walking and portion awareness.");
    }
    return {};
}

std::pair<double, double> healthyWeightRange(double heightCm)
{
    const double m = heightCm / 100.0;
    return { 18.5 * m * m, 24.9 * m * m };
}

double activityFactor(ActivityLevel level)
{
    switch (level) {
    case ActivityLevel::Sedentary: return 1.2;
    case ActivityLevel::Light: return 1.375;
    case ActivityLevel::Moderate: return 1.55;
    case ActivityLevel::Active: return 1.725;
    case ActivityLevel::VeryActive: return 1.9;
    }
    return 1.2;
}

double bmr(Sex sex, double weightKg, double heightCm, int age)
{
    const double base = 10.0 * weightKg + 6.25 * heightCm - 5.0 * age;
    switch (sex) {
    case Sex::Male: return base + 5.0;
    case Sex::Female: return base - 161.0;
    case Sex::Other: return base - 78.0;     // midpoint of the two coefficients
    }
    return base;
}

int minimumCalories(Sex sex)
{
    switch (sex) {
    case Sex::Male: return 1500;
    case Sex::Female: return 1200;
    default: return 1350;
    }
}

CaloriePlan caloriePlan(Sex sex, double weightKg, double heightCm, int age,
                        ActivityLevel level, Goal goal, double paceKgPerWeek)
{
    CaloriePlan p;
    const double b = bmr(sex, weightKg, heightCm, age);
    const double t = b * activityFactor(level);
    p.bmr = qRound(b);
    p.tdee = qRound(t);
    p.minimum = minimumCalories(sex);

    // ~7700 kcal per kg of body weight.
    const double perDay = qBound(0.0, paceKgPerWeek, 1.0) * 7700.0 / 7.0;
    double target = t;
    if (goal == Goal::Lose) target -= perDay;
    else if (goal == Goal::Gain) target += perDay;

    if (target < p.minimum) {
        target = p.minimum;
        p.limitedByFloor = (goal == Goal::Lose);
    }
    p.target = qRound(target / 10.0) * 10;   // tidy numbers: 2143 -> 2140
    if (p.target < p.minimum) p.target = p.minimum;
    p.dailyAdjustment = p.target - p.tdee;

    // Macro split: protein by body weight, fat 25 % of calories, carbs fill the rest.
    const double proteinPerKg = goal == Goal::Lose ? 2.0 : (goal == Goal::Gain ? 1.8 : 1.6);
    const double proteinG = proteinPerKg * weightKg;
    const double fatG = 0.25 * p.target / 9.0;
    double carbsG = (p.target - proteinG * 4.0 - fatG * 9.0) / 4.0;
    if (carbsG < 0) carbsG = 0;
    p.proteinG = qRound(proteinG);
    p.fatG = qRound(fatG);
    p.carbsG = qRound(carbsG);
    return p;
}

CaloriePlan caloriePlan(const Profile &p)
{
    return caloriePlan(p.sex, p.weightKg, p.heightCm, p.age(), p.activity, p.goal, p.weeklyPaceKg);
}

int recommendedWaterMl(double weightKg, ActivityLevel level)
{
    double ml = weightKg * 35.0;
    if (level == ActivityLevel::Active) ml += 250;
    if (level == ActivityLevel::VeryActive) ml += 500;
    const int rounded = qRound(ml / 50.0) * 50;
    return qBound(1500, rounded, 5000);
}

int workoutCalories(double met, double weightKg, int minutes)
{
    return qRound(met * weightKg * (minutes / 60.0));
}

int weeksToTarget(double currentKg, double targetKg, double kgPerWeek)
{
    if (currentKg <= 0 || targetKg <= 0 || kgPerWeek <= 0)
        return -1;
    const double diff = std::fabs(currentKg - targetKg);
    if (diff < 0.05)
        return 0;
    return qCeil(diff / kgPerWeek);
}

} // namespace fb::math
