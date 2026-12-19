#pragma once

#include "core/Models.h"

class MealRepository
{
public:
    static std::optional<qint64> add(const fb::Meal &meal);        // uses meal.userId
    static bool update(const fb::Meal &meal);                      // matches id AND meal.userId
    static bool remove(qint64 userId, qint64 mealId);
    static bool setEaten(qint64 userId, qint64 mealId, bool eaten);
    static QList<fb::Meal> forDate(qint64 userId, const QDate &date);
    static std::optional<fb::Meal> get(qint64 userId, qint64 mealId);
    // Copies every meal of `from` to `to` (as planned or eaten). Returns count or -1.
    static int copyDay(qint64 userId, const QDate &from, const QDate &to, bool asPlanned);
};
