#pragma once

#include "core/Models.h"

struct AuthResult {
    bool ok = false;
    QString error;     // user-facing message
    QString field;     // "username" | "email" | "password" | "confirm" | "current" | "" (general)
    fb::UserRecord user;
};

class AuthService
{
public:
    static AuthResult registerUser(const QString &username, const QString &email,
                                   const QString &password, const QString &confirm);
    static AuthResult login(const QString &usernameOrEmail, const QString &password);
    static AuthResult changePassword(qint64 userId, const QString &current,
                                     const QString &newPassword, const QString &confirm);
    // Deletes the account and every record it owns after re-checking the password.
    static AuthResult deleteAccount(qint64 userId, const QString &password);

    // Login throttling: 5 wrong attempts lock that login for 30 seconds.
    static constexpr int kMaxAttempts = 5;
    static constexpr int kLockSeconds = 30;
    static void resetThrottle();
};
