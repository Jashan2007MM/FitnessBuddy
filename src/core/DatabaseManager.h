#pragma once

#include <QDate>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QString>
#include <QVariant>

// Owns the single SQLite connection, creates/migrates the schema and keeps the
// last error message so the UI can show something meaningful.
class DatabaseManager
{
public:
    static DatabaseManager &instance();

    // Default: <AppDataLocation>/fitnessbuddy.db. Pass ":memory:" for tests.
    static QString defaultPath();
    bool open(const QString &path = QString());
    void close();
    bool isOpen() const;
    QString path() const { return m_path; }

    QSqlDatabase db() const;
    QString lastError() const { return m_lastError; }
    void setLastError(const QString &message) { m_lastError = message; }

    static constexpr int kSchemaVersion = 1;

private:
    DatabaseManager() = default;
    bool migrate();
    bool runStatements(const QStringList &statements);

    QString m_path;
    QString m_lastError;
    int m_txDepth = 0;
    bool m_txFailed = false;
    friend class DbTransaction;
};

// RAII transaction. Nesting is allowed: only the outermost one touches SQLite.
// Call commit() on success; leaving scope without it rolls back.
class DbTransaction
{
public:
    DbTransaction();
    ~DbTransaction();
    DbTransaction(const DbTransaction &) = delete;
    DbTransaction &operator=(const DbTransaction &) = delete;

    bool ok() const { return m_ok; }
    bool commit();

private:
    bool m_ok = false;
    bool m_outer = false;
    bool m_done = false;
};

// Thin wrapper around QSqlQuery: positional binding, error capture, ISO dates.
class DbQuery
{
public:
    explicit DbQuery(const QString &sql);

    // Null QStrings are stored as '' (never NULL); use bindNullable() for optional columns.
    DbQuery &bind(const QVariant &value);
    DbQuery &bindNullable(const QString &value);   // null/empty-null QString -> SQL NULL
    bool exec();
    bool next();

    QVariant value(int i) const { return m_q.value(i); }
    QString str(int i) const { return m_q.value(i).toString(); }
    int toInt(int i) const { return m_q.value(i).toInt(); }
    double toDouble(int i) const { return m_q.value(i).toDouble(); }
    qint64 toLongLong(int i) const { return m_q.value(i).toLongLong(); }
    bool toBool(int i) const { return m_q.value(i).toInt() != 0; }
    bool isNull(int i) const { return m_q.value(i).isNull(); }
    QDate date(int i) const { return QDate::fromString(m_q.value(i).toString(), Qt::ISODate); }

    qint64 lastInsertId() const { return m_q.lastInsertId().toLongLong(); }
    int rowsAffected() const { return m_q.numRowsAffected(); }

private:
    QSqlQuery m_q;
    QString m_sql;
    bool m_prepared = false;
};

namespace fb::db {
inline QString iso(const QDate &d) { return d.toString(Qt::ISODate); }
inline QString nowIso() { return QDateTime::currentDateTime().toString(Qt::ISODate); }
} // namespace fb::db
