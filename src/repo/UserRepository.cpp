#include "repo/UserRepository.h"

#include "core/DatabaseManager.h"

using namespace fb;

namespace {
UserRecord readUser(DbQuery &q)
{
    UserRecord u;
    u.id = q.toLongLong(0);
    u.username = q.str(1);
    u.email = q.str(2);
    u.passwordHash = q.str(3);
    u.createdAt = QDateTime::fromString(q.str(4), Qt::ISODate);
    return u;
}
const char *kSelect = "SELECT id, username, email, password_hash, created_at FROM users ";
} // namespace

std::optional<qint64> UserRepository::create(const QString &username, const QString &email,
                                             const QString &passwordHash)
{
    DbTransaction tx;
    if (!tx.ok())
        return std::nullopt;

    DbQuery q(QStringLiteral("INSERT INTO users (username, email, password_hash, created_at) VALUES (?,?,?,?)"));
    q.bind(username.trimmed()).bind(email.trimmed()).bind(passwordHash).bind(fb::db::nowIso());
    if (!q.exec())
        return std::nullopt;
    const qint64 id = q.lastInsertId();

    DbQuery p(QStringLiteral("INSERT INTO profiles (user_id, full_name, updated_at) VALUES (?,?,?)"));
    p.bind(id).bind(QString()).bind(fb::db::nowIso());
    if (!p.exec() || !tx.commit())
        return std::nullopt;
    return id;
}

std::optional<UserRecord> UserRepository::findByLogin(const QString &usernameOrEmail)
{
    DbQuery q(QString::fromLatin1(kSelect) + QStringLiteral("WHERE username = ? OR email = ? LIMIT 1"));
    const QString v = usernameOrEmail.trimmed();
    q.bind(v).bind(v);
    if (q.exec() && q.next())
        return readUser(q);
    return std::nullopt;
}

std::optional<UserRecord> UserRepository::findById(qint64 id)
{
    DbQuery q(QString::fromLatin1(kSelect) + QStringLiteral("WHERE id = ?"));
    q.bind(id);
    if (q.exec() && q.next())
        return readUser(q);
    return std::nullopt;
}

bool UserRepository::usernameTaken(const QString &username)
{
    DbQuery q(QStringLiteral("SELECT 1 FROM users WHERE username = ?"));
    q.bind(username.trimmed());
    return q.exec() && q.next();
}

bool UserRepository::emailTaken(const QString &email)
{
    DbQuery q(QStringLiteral("SELECT 1 FROM users WHERE email = ?"));
    q.bind(email.trimmed());
    return q.exec() && q.next();
}

bool UserRepository::updatePassword(qint64 userId, const QString &passwordHash)
{
    DbQuery q(QStringLiteral("UPDATE users SET password_hash = ? WHERE id = ?"));
    q.bind(passwordHash).bind(userId);
    return q.exec() && q.rowsAffected() == 1;
}

bool UserRepository::remove(qint64 userId)
{
    DbQuery q(QStringLiteral("DELETE FROM users WHERE id = ?"));
    q.bind(userId);
    return q.exec() && q.rowsAffected() == 1;
}
