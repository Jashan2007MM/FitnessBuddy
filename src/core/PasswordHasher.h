#pragma once

#include <QByteArray>
#include <QString>

// Salted PBKDF2-HMAC-SHA256 password hashing (Qt Core only, no extra dependencies).
// Stored format:  pbkdf2_sha256$<iterations>$<salt hex>$<hash hex>
class PasswordHasher
{
public:
    static constexpr int kIterations = 120000;

    static QString hash(const QString &password);
    static bool verify(const QString &password, const QString &stored);
    static bool needsRehash(const QString &stored);

    // Exposed for tests (known-answer vectors).
    static QByteArray pbkdf2(const QByteArray &password, const QByteArray &salt,
                             int iterations, int keyLength);
};
