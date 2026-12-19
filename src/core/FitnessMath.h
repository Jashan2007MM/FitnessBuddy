#pragma once

#include "core/Models.h"

#include <QString>
#include <utility>

// Pure functions - every calculator in the app goes through here so the
// Dashboard, BMI page, Calorie page and Profile always agree.
namespace fb::math {

enum class BmiClass { Underweight, Normal, Overweight, Obese };

double bmi(double weightKg, double heightCm);
BmiClass bmiClass(double bmi);
QString bmiLabel(BmiClass c);
QString bmiAdvice(BmiClass c);
std::pair<double, double> healthyWeightRange(double heightCm);   // BMI 18.5 .. 24.9

double bmr(Sex sex, double weightKg, double heightCm, int age);  // Mifflin-St Jeor
double activityFactor(ActivityLevel level);

struct CaloriePlan {
    int bmr = 0;
    int tdee = 0;
    int target = 0;
    int dailyAdjustment = 0;     // target - tdee after the safety floor
    bool limitedByFloor = false; // true when the minimum-calorie safeguard kicked in
    int minimum = 0;
    int proteinG = 0;
    int carbsG = 0;
    int fatG = 0;
};

int minimumCalories(Sex sex);
CaloriePlan caloriePlan(Sex sex, double weightKg, double heightCm, int age,
                        ActivityLevel level, Goal goal, double paceKgPerWeek);
CaloriePlan caloriePlan(const Profile &p);

int recommendedWaterMl(double weightKg, ActivityLevel level);
int workoutCalories(double met, double weightKg, int minutes);

// Linear weight-loss estimate used on the Progress page, e.g. "about 12 weeks".
// Returns -1 when it cannot be estimated.
int weeksToTarget(double currentKg, double targetKg, double kgPerWeek);

} // namespace fb::math
