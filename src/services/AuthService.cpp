#include "services/AuthService.h"

#include "core/DatabaseManager.h"
#include "core/PasswordHasher.h"
#include "core/Validators.h"
#include "repo/UserRepository.h"

#include <QDateTime>
#include <QHash>

namespace {

struct Attempts {
    int failures = 0;
    QDateTime lockedUntil;
};
QHash<QString, Attempts> &attempts()
{
    static QHash<QString, Attempts> map;
    return map;
}

AuthResult fail(const QString &field, const QString &message)
{
    AuthResult r;
    r.field = field;
    r.error = message;
    return r;
}

// Verifying against a dummy hash keeps response time similar whether or not the
// account exists, so the login form doesn't reveal which usernames are registered.
const QString &dummyHash()
{
    static const QString h = PasswordHasher::hash(QStringLiteral("not-a-real-password-1"));
    return h;
}

} // namespace

void AuthService::resetThrottle()
{
    attempts().clear();
}

AuthResult AuthService::registerUser(const QString &username, const QString &email,
                                     const QString &password, const QString &confirm)
{
    if (const QString e = fb::validate::username(username); !e.isEmpty())
        return fail(QStringLiteral("username"), e);
    if (const QString e = fb::validate::email(email); !e.isEmpty())
        return fail(QStringLiteral("email"), e);
    if (const QString e = fb::validate::password(password); !e.isEmpty())
        return fail(QStringLiteral("password"), e);
    if (password != confirm)
        return fail(QStringLiteral("confirm"), QStringLiteral("Passwords don't match."));

    if (UserRepository::usernameTaken(username))
        return fail(QStringLiteral("username"), QStringLiteral("That username is already taken."));
    if (UserRepository::emailTaken(email))
        return fail(QStringLiteral("email"), QStringLiteral("An account with this email already exists."));

    const auto id = UserRepository::create(username, email, PasswordHasher::hash(password));
    if (!id)
        return fail(QString(), QStringLiteral("Could not create the account: %1")
                                   .arg(DatabaseManager::instance().lastError()));

    AuthResult r;
    r.ok = true;
    if (const auto u = UserRepository::findById(*id))
        r.user = *u;
    return r;
}

AuthResult AuthService::login(const QString &usernameOrEmail, const QString &password)
{
    const QString key = usernameOrEmail.trimmed().toLower();
    if (key.isEmpty())
        return fail(QStringLiteral("username"), QStringLiteral("Enter your username or email."));
    if (password.isEmpty())
        return fail(QStringLiteral("password"), QStringLiteral("Enter your password."));

    Attempts &a = attempts()[key];
    const QDateTime now = QDateTime::currentDateTime();
    if (a.lockedUntil.isValid() && now < a.lockedUntil) {
        const qint64 secs = now.secsTo(a.lockedUntil) + 1;
        return fail(QString(), QStringLiteral("Too many failed attempts. Try again in %1 seconds.").arg(secs));
    }
    if (a.lockedUntil.isValid() && now >= a.lockedUntil)
        a = Attempts();

    const auto user = UserRepository::findByLogin(usernameOrEmail);
    const bool ok = user ? PasswordHasher::verify(password, user->passwordHash)
                         : (PasswordHasher::verify(password, dummyHash()), false);
    if (!ok) {
        if (++a.failures >= kMaxAttempts) {
            a.lockedUntil = now.addSecs(kLockSeconds);
            return fail(QString(), QStringLiteral("Too many failed attempts. Try again in %1 seconds.")
                                       .arg(kLockSeconds));
        }
        return fail(QStringLiteral("password"), QStringLiteral("Incorrect username/email or password."));
    }

    attempts().remove(key);
    AuthResult r;
    r.ok = true;
    r.user = *user;
    // Transparently upgrade old hashes to the current iteration count.
    if (PasswordHasher::needsRehash(user->passwordHash))
        UserRepository::updatePassword(user->id, PasswordHasher::hash(password));
    return r;
}

AuthResult AuthService::changePassword(qint64 userId, const QString &current,
                                       const QString &newPassword, const QString &confirm)
{
    const auto user = UserRepository::findById(userId);
    if (!user)
        return fail(QString(), QStringLiteral("Account not found."));
    if (!PasswordHasher::verify(current, user->passwordHash))
        return fail(QStringLiteral("current"), QStringLiteral("Your current password is incorrect."));
    if (const QString e = fb::validate::password(newPassword); !e.isEmpty())
        return fail(QStringLiteral("password"), e);
    if (newPassword == current)
        return fail(QStringLiteral("password"), QStringLiteral("Choose a password you haven't used here before."));
    if (newPassword != confirm)
        return fail(QStringLiteral("confirm"), QStringLiteral("Passwords don't match."));
    if (!UserRepository::updatePassword(userId, PasswordHasher::hash(newPassword)))
        return fail(QString(), QStringLiteral("Could not update the password: %1")
                                   .arg(DatabaseManager::instance().lastError()));
    AuthResult r;
    r.ok = true;
    r.user = *user;
    return r;
}

AuthResult AuthService::deleteAccount(qint64 userId, const QString &password)
{
    const auto user = UserRepository::findById(userId);
    if (!user)
        return fail(QString(), QStringLiteral("Account not found."));
    if (!PasswordHasher::verify(password, user->passwordHash))
        return fail(QStringLiteral("current"), QStringLiteral("Password is incorrect."));
    if (!UserRepository::remove(userId))
        return fail(QString(), QStringLiteral("Could not delete the account: %1")
                                   .arg(DatabaseManager::instance().lastError()));
    AuthResult r;
    r.ok = true;
    return r;
}
