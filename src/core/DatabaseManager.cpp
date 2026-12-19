#include "core/DatabaseManager.h"

#include <QDir>
#include <QSqlError>
#include <QStandardPaths>
#include <QStringList>

namespace {
const QString kConnection = QStringLiteral("fitnessbuddy");

// Schema version 1. Every user-owned table carries user_id and cascades on
// user deletion, so removing an account removes all of its records.
QStringList schemaV1()
{
    return {
        R"(CREATE TABLE users (
            id            INTEGER PRIMARY KEY AUTOINCREMENT,
            username      TEXT NOT NULL UNIQUE COLLATE NOCASE,
            email         TEXT NOT NULL UNIQUE COLLATE NOCASE,
            password_hash TEXT NOT NULL,
            created_at    TEXT NOT NULL
        ))",
        R"(CREATE TABLE profiles (
            user_id           INTEGER PRIMARY KEY REFERENCES users(id) ON DELETE CASCADE,
            full_name         TEXT NOT NULL DEFAULT '',
            sex               TEXT NOT NULL DEFAULT 'female' CHECK (sex IN ('female','male','other')),
            birth_date        TEXT,
            height_cm         REAL NOT NULL DEFAULT 0,
            weight_kg         REAL NOT NULL DEFAULT 0,
            activity_level    TEXT NOT NULL DEFAULT 'light',
            goal              TEXT NOT NULL DEFAULT 'maintain' CHECK (goal IN ('lose','maintain','gain')),
            target_weight_kg  REAL NOT NULL DEFAULT 0,
            weekly_pace_kg    REAL NOT NULL DEFAULT 0.5,
            calorie_target    INTEGER NOT NULL DEFAULT 0,
            water_target_ml   INTEGER NOT NULL DEFAULT 2500,
            workouts_per_week INTEGER NOT NULL DEFAULT 4,
            updated_at        TEXT
        ))",
        R"(CREATE TABLE weight_entries (
            id         INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id    INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
            entry_date TEXT NOT NULL,
            weight_kg  REAL NOT NULL CHECK (weight_kg > 0),
            note       TEXT NOT NULL DEFAULT '',
            UNIQUE (user_id, entry_date)
        ))",
        R"(CREATE TABLE water_logs (
            id        INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id   INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
            log_date  TEXT NOT NULL,
            amount_ml INTEGER NOT NULL CHECK (amount_ml > 0),
            logged_at TEXT NOT NULL
        ))",
        R"(CREATE TABLE meals (
            id         INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id    INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
            meal_date  TEXT NOT NULL,
            meal_type  TEXT NOT NULL CHECK (meal_type IN ('breakfast','lunch','dinner','snack')),
            name       TEXT NOT NULL,
            servings   REAL NOT NULL DEFAULT 1,
            calories   INTEGER NOT NULL CHECK (calories >= 0),
            protein_g  REAL NOT NULL DEFAULT 0,
            carbs_g    REAL NOT NULL DEFAULT 0,
            fat_g      REAL NOT NULL DEFAULT 0,
            eaten      INTEGER NOT NULL DEFAULT 1,
            created_at TEXT NOT NULL
        ))",
        R"(CREATE TABLE workouts (
            id              INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id         INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
            workout_date    TEXT NOT NULL,
            name            TEXT NOT NULL,
            category        TEXT NOT NULL,
            duration_min    INTEGER NOT NULL CHECK (duration_min > 0),
            calories_burned INTEGER NOT NULL DEFAULT 0,
            notes           TEXT NOT NULL DEFAULT '',
            completed       INTEGER NOT NULL DEFAULT 0,
            completed_at    TEXT,
            created_at      TEXT NOT NULL
        ))",
        R"(CREATE TABLE exercises (
            id         INTEGER PRIMARY KEY AUTOINCREMENT,
            workout_id INTEGER NOT NULL REFERENCES workouts(id) ON DELETE CASCADE,
            position   INTEGER NOT NULL DEFAULT 0,
            name       TEXT NOT NULL,
            sets       INTEGER NOT NULL DEFAULT 3,
            reps       INTEGER NOT NULL DEFAULT 10,
            weight_kg  REAL NOT NULL DEFAULT 0,
            done       INTEGER NOT NULL DEFAULT 0
        ))",
        R"(CREATE TABLE user_settings (
            user_id INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
            key     TEXT NOT NULL,
            value   TEXT NOT NULL,
            PRIMARY KEY (user_id, key)
        ))",
        "CREATE INDEX idx_weight_user_date ON weight_entries(user_id, entry_date)",
        "CREATE INDEX idx_water_user_date  ON water_logs(user_id, log_date)",
        "CREATE INDEX idx_meals_user_date  ON meals(user_id, meal_date)",
        "CREATE INDEX idx_workouts_user_date ON workouts(user_id, workout_date)",
        "CREATE INDEX idx_exercises_workout ON exercises(workout_id)",
    };
}
} // namespace

// ------------------------------------------------------- DatabaseManager ---

DatabaseManager &DatabaseManager::instance()
{
    static DatabaseManager mgr;
    return mgr;
}

QString DatabaseManager::defaultPath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return QDir(dir).filePath(QStringLiteral("fitnessbuddy.db"));
}

bool DatabaseManager::open(const QString &path)
{
    close();
    m_path = path.isEmpty() ? defaultPath() : path;

    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), kConnection);
    db.setDatabaseName(m_path);
    if (!db.open()) {
        m_lastError = QStringLiteral("Could not open the database at %1: %2")
                          .arg(m_path, db.lastError().text());
        db = QSqlDatabase();                       // release our handle before removing the connection
        QSqlDatabase::removeDatabase(kConnection);
        return false;
    }

    QSqlQuery pragma(db);
    pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"));
    pragma.exec(QStringLiteral("PRAGMA busy_timeout = 3000"));

    if (!migrate()) {
        db.close();
        db = QSqlDatabase();
        QSqlDatabase::removeDatabase(kConnection);
        return false;
    }
    return true;
}

void DatabaseManager::close()
{
    if (QSqlDatabase::contains(kConnection)) {
        {
            QSqlDatabase db = QSqlDatabase::database(kConnection, false);
            if (db.isOpen())
                db.close();
        }
        QSqlDatabase::removeDatabase(kConnection);
    }
    m_txDepth = 0;
    m_txFailed = false;
}

bool DatabaseManager::isOpen() const
{
    return QSqlDatabase::contains(kConnection)
        && QSqlDatabase::database(kConnection, false).isOpen();
}

QSqlDatabase DatabaseManager::db() const
{
    return QSqlDatabase::database(kConnection, false);
}

bool DatabaseManager::runStatements(const QStringList &statements)
{
    QSqlQuery q(db());
    for (const QString &sql : statements) {
        if (!q.exec(sql)) {
            m_lastError = QStringLiteral("Database setup failed: %1").arg(q.lastError().text());
            return false;
        }
    }
    return true;
}

bool DatabaseManager::migrate()
{
    QSqlQuery q(db());
    if (!q.exec(QStringLiteral("PRAGMA user_version")) || !q.next()) {
        m_lastError = QStringLiteral("Could not read the database version.");
        return false;
    }
    const int current = q.value(0).toInt();
    if (current > kSchemaVersion) {
        m_lastError = QStringLiteral("This database was created by a newer version of FitnessBuddy.");
        return false;
    }
    if (current == kSchemaVersion)
        return true;

    DbTransaction tx;
    if (!tx.ok()) {
        m_lastError = QStringLiteral("Could not start the database migration.");
        return false;
    }
    if (current < 1 && !runStatements(schemaV1()))
        return false;
    // Future migrations: if (current < 2) { runStatements(schemaV2()); } ...
    if (!q.exec(QStringLiteral("PRAGMA user_version = %1").arg(kSchemaVersion))) {
        m_lastError = q.lastError().text();
        return false;
    }
    if (!tx.commit()) {
        m_lastError = QStringLiteral("Could not finish the database migration.");
        return false;
    }
    return true;
}

// ---------------------------------------------------------- DbTransaction ---

DbTransaction::DbTransaction()
{
    auto &m = DatabaseManager::instance();
    if (!m.isOpen())
        return;
    if (m.m_txDepth == 0) {
        m_ok = m.db().transaction();
        m_outer = m_ok;
        if (!m_ok)
            m.setLastError(m.db().lastError().text());
        m.m_txFailed = false;
    } else {
        m_ok = true;
    }
    if (m_ok)
        ++m.m_txDepth;
}

bool DbTransaction::commit()
{
    if (!m_ok || m_done)
        return false;
    m_done = true;
    auto &m = DatabaseManager::instance();
    --m.m_txDepth;
    if (!m_outer)
        return !m.m_txFailed;
    bool ok = !m.m_txFailed && m.db().commit();
    if (!ok) {
        m.setLastError(m.db().lastError().text());
        m.db().rollback();
    }
    m.m_txFailed = false;
    return ok;
}

DbTransaction::~DbTransaction()
{
    if (!m_ok || m_done)
        return;
    auto &m = DatabaseManager::instance();
    --m.m_txDepth;
    m.m_txFailed = true;
    if (m_outer) {
        m.db().rollback();
        m.m_txFailed = false;
    }
}

// ---------------------------------------------------------------- DbQuery ---

DbQuery::DbQuery(const QString &sql)
    : m_q(DatabaseManager::instance().db()), m_sql(sql)
{
    m_prepared = m_q.prepare(sql);
    if (!m_prepared)
        DatabaseManager::instance().setLastError(m_q.lastError().text());
}

DbQuery &DbQuery::bind(const QVariant &value)
{
    const int type = value.metaType().id();
    if (type == QMetaType::QDate) {
        const QDate d = value.toDate();
        if (d.isValid())
            m_q.addBindValue(d.toString(Qt::ISODate));
        else
            m_q.addBindValue(QVariant(QMetaType::fromType<QString>()));   // NULL
    } else if (type == QMetaType::QString) {
        QString s = value.toString();
        if (s.isNull())
            s = QStringLiteral("");
        m_q.addBindValue(s);
    } else {
        m_q.addBindValue(value);
    }
    return *this;
}

DbQuery &DbQuery::bindNullable(const QString &value)
{
    if (value.isNull())
        m_q.addBindValue(QVariant(QMetaType::fromType<QString>()));       // NULL
    else
        m_q.addBindValue(value);
    return *this;
}

bool DbQuery::exec()
{
    if (!m_prepared)
        return false;
    if (!m_q.exec()) {
        DatabaseManager::instance().setLastError(m_q.lastError().text());
        return false;
    }
    return true;
}

bool DbQuery::next()
{
    return m_q.next();
}
