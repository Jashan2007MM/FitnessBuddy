#pragma once

#include "core/Models.h"

#include <QMap>

class WaterRepository
{
public:
    static std::optional<qint64> add(qint64 userId, const QDate &date, int ml);
    static bool remove(qint64 userId, qint64 logId);
    static int total(qint64 userId, const QDate &date);
    static QList<fb::WaterLog> logs(qint64 userId, const QDate &date);          // newest first
    static QMap<QDate, int> totals(qint64 userId, const QDate &from, const QDate &to);
};
