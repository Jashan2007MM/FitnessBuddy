#pragma once

#include "core/Models.h"

class WeightRepository
{
public:
    // One entry per day: logging again on the same date replaces it. The profile's
    // "current weight" is kept in sync with the most recent entry.
    static bool upsert(qint64 userId, const QDate &date, double kg, const QString &note = QString());
    static bool remove(qint64 userId, qint64 entryId);
    static QList<fb::WeightEntry> all(qint64 userId);                    // oldest first
    static QList<fb::WeightEntry> range(qint64 userId, const QDate &from, const QDate &to);
    static std::optional<fb::WeightEntry> latest(qint64 userId);
    static std::optional<fb::WeightEntry> first(qint64 userId);

private:
    static bool syncProfileWeight(qint64 userId);
};
