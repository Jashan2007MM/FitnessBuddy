#include "core/Catalogs.h"

#include <QStringList>

namespace fb::catalog {

const QList<Food> &foods()
{
    static const QList<Food> list = {
        // name, serving, kcal, protein, carbs, fat
        { "Oatmeal with milk", "1 bowl (250 g)", 190, 8, 30, 4.5 },
        { "Boiled egg", "1 large", 78, 6.3, 0.6, 5.3 },
        { "Scrambled eggs", "2 eggs", 180, 12, 2, 14 },
        { "Banana", "1 medium", 105, 1.3, 27, 0.4 },
        { "Apple", "1 medium", 95, 0.5, 25, 0.3 },
        { "Orange", "1 medium", 62, 1.2, 15, 0.2 },
        { "Whole wheat bread", "1 slice", 81, 4, 14, 1.1 },
        { "Peanut butter", "1 tbsp", 94, 4, 3.2, 8 },
        { "Greek yogurt (plain)", "170 g", 100, 17, 6, 0.7 },
        { "Curd / dahi", "1 cup (245 g)", 149, 8, 11, 8 },
        { "Milk (2%)", "1 cup (240 ml)", 122, 8, 12, 4.8 },
        { "Whey protein shake", "1 scoop", 120, 24, 3, 1.5 },
        { "Almonds", "28 g (about 23)", 164, 6, 6, 14 },
        { "Poha", "1 plate (180 g)", 250, 5, 45, 6 },
        { "Idli", "2 pieces", 116, 4, 24, 0.8 },
        { "Plain dosa", "1 medium", 133, 3, 25, 2.5 },
        { "Upma", "1 bowl (200 g)", 230, 6, 36, 7 },
        { "Roti / chapati", "1 medium", 104, 3.1, 18, 2.5 },
        { "Paratha (plain)", "1 medium", 200, 4, 28, 8 },
        { "Steamed white rice", "1 cup cooked", 205, 4.3, 45, 0.4 },
        { "Brown rice", "1 cup cooked", 216, 5, 45, 1.8 },
        { "Dal (cooked lentils)", "1 cup", 230, 18, 40, 0.8 },
        { "Rajma curry", "1 cup", 245, 12, 38, 5 },
        { "Chole (chickpea curry)", "1 cup", 270, 13, 40, 7 },
        { "Paneer", "100 g", 265, 18, 1.2, 21 },
        { "Paneer butter masala", "1 cup", 380, 14, 12, 30 },
        { "Mixed vegetable sabzi", "1 cup", 120, 3, 14, 6 },
        { "Chicken breast (grilled)", "100 g", 165, 31, 0, 3.6 },
        { "Chicken curry", "1 cup", 300, 25, 8, 18 },
        { "Fish (grilled salmon)", "100 g", 208, 20, 0, 13 },
        { "Tuna salad", "1 cup", 190, 22, 5, 9 },
        { "Mixed green salad", "1 large bowl", 60, 3, 10, 1 },
        { "Pasta (cooked)", "1 cup", 220, 8, 43, 1.3 },
        { "Veg sandwich", "1 sandwich", 290, 9, 40, 10 },
        { "Cheese pizza", "1 slice", 285, 12, 36, 10 },
        { "Cheeseburger", "1 burger", 354, 17, 29, 17 },
        { "French fries", "1 medium serving", 365, 4, 48, 17 },
        { "Biryani (chicken)", "1 plate", 490, 24, 60, 16 },
        { "Avocado", "1/2 fruit", 160, 2, 9, 15 },
        { "Sweet potato (baked)", "1 medium", 112, 2, 26, 0.1 },
        { "Hummus", "2 tbsp", 70, 2, 4, 5 },
        { "Dark chocolate", "28 g", 170, 2, 13, 12 },
        { "Protein bar", "1 bar", 200, 20, 22, 7 },
        { "Fresh orange juice", "1 cup", 112, 1.7, 26, 0.5 },
        { "Masala chai (with sugar)", "1 cup", 90, 2.5, 13, 3 },
        { "Black coffee", "1 cup", 2, 0.3, 0, 0 },
    };
    return list;
}

const QList<WorkoutCategory> &workoutCategories()
{
    static const QList<WorkoutCategory> list = {
        { "Strength", 5.0 },  { "Cardio", 7.0 },   { "HIIT", 8.5 },
        { "Running", 9.8 },   { "Walking", 3.5 },  { "Cycling", 7.5 },
        { "Swimming", 6.0 },  { "Yoga", 3.0 },     { "Stretching", 2.3 },
        { "Sports", 6.5 },    { "Other", 4.0 },
    };
    return list;
}

double metForCategory(const QString &category)
{
    for (const auto &c : workoutCategories())
        if (c.name == category)
            return c.met;
    return 4.0;
}

const QList<WorkoutTemplate> &workoutTemplates()
{
    static const QList<WorkoutTemplate> list = {
        { "Push day", "Strength", 55,
          { { "Bench press", 4, 8, 40 }, { "Overhead press", 3, 10, 25 },
            { "Incline dumbbell press", 3, 10, 16 }, { "Triceps dips", 3, 12, 0 },
            { "Lateral raises", 3, 15, 6 } } },
        { "Pull day", "Strength", 55,
          { { "Deadlift", 4, 6, 60 }, { "Pull-ups", 3, 8, 0 }, { "Barbell row", 3, 10, 35 },
            { "Face pulls", 3, 15, 15 }, { "Biceps curls", 3, 12, 10 } } },
        { "Leg day", "Strength", 60,
          { { "Back squat", 4, 8, 50 }, { "Romanian deadlift", 3, 10, 40 },
            { "Walking lunges", 3, 12, 10 }, { "Leg press", 3, 12, 80 },
            { "Calf raises", 4, 15, 20 } } },
        { "Full body", "Strength", 50,
          { { "Goblet squat", 3, 12, 16 }, { "Push-ups", 3, 15, 0 }, { "Dumbbell row", 3, 12, 14 },
            { "Plank (reps = 30 s)", 3, 1, 0 } } },
        { "30 min run", "Running", 30, {} },
        { "Brisk walk", "Walking", 40, {} },
        { "HIIT circuit", "HIIT", 25,
          { { "Burpees", 4, 12, 0 }, { "Mountain climbers", 4, 30, 0 },
            { "Jump squats", 4, 15, 0 }, { "High knees", 4, 40, 0 } } },
        { "Morning yoga flow", "Yoga", 30, {} },
    };
    return list;
}

const QStringList &exerciseNames()
{
    static const QStringList list = {
        "Back squat", "Front squat", "Goblet squat", "Leg press", "Walking lunges",
        "Romanian deadlift", "Deadlift", "Hip thrust", "Calf raises",
        "Bench press", "Incline dumbbell press", "Push-ups", "Overhead press", "Lateral raises",
        "Triceps dips", "Triceps pushdown", "Pull-ups", "Lat pulldown", "Barbell row",
        "Dumbbell row", "Face pulls", "Biceps curls", "Hammer curls",
        "Plank", "Crunches", "Russian twists", "Leg raises",
        "Burpees", "Mountain climbers", "Jump squats", "High knees", "Jumping jacks",
        "Treadmill run", "Rowing machine", "Cycling", "Jump rope",
    };
    return list;
}

} // namespace fb::catalog
