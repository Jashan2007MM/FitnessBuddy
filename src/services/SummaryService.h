#pragma once

#include "core/Models.h"

#include <QMap>
#include <QSet>

// Read-only aggregation used by the Dashboard, History and Progress pages.
class SummaryService
{
public:
    static fb::DaySummary day(qint64 userId, const QDate &date);
    // Contains an entry for EVERY date in [from, to] (zeros where nothing was logged),
    // which makes charting trivial.
    static QMap<QDate, fb::DaySummary> range(qint64 userId, const QDate &from, const QDate &to);
    static QSet<QDate> activeDates(qint64 userId, const QDate &from, const QDate &to);
    // Consecutive days with any logged activity, ending today (or yesterday if
    // today is still empty, so a streak isn't lost before the day is over).
    static int streak(qint64 userId, const QDate &today = QDate::currentDate());
};
