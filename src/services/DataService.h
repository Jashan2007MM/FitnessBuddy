#pragma once

#include <QString>

// Data portability and clean-up for the signed-in user.
class DataService
{
public:
    // Single JSON file with profile, weights, water, meals and workouts. The
    // password hash is never exported.
    static bool exportJson(qint64 userId, const QString &filePath, QString *error = nullptr);
    // One CSV per table inside `directory` (created if needed).
    static bool exportCsv(qint64 userId, const QString &directory, QString *error = nullptr);
    // Deletes weights, water, meals and workouts. Account and profile stay.
    static bool clearRecords(qint64 userId);
};
