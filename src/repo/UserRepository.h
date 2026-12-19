#pragma once

#include "core/Models.h"

class UserRepository
{
public:
    // Creates the user row and an empty profile row in one transaction.
    static std::optional<qint64> create(const QString &username, const QString &email,
                                        const QString &passwordHash);
    static std::optional<fb::UserRecord> findByLogin(const QString &usernameOrEmail);
    static std::optional<fb::UserRecord> findById(qint64 id);
    static bool usernameTaken(const QString &username);
    static bool emailTaken(const QString &email);
    static bool updatePassword(qint64 userId, const QString &passwordHash);
    static bool remove(qint64 userId);   // cascades to every owned record
};
