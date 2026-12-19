#include "core/PasswordHasher.h"

#include <QCryptographicHash>
#include <QMessageAuthenticationCode>
#include <QRandomGenerator>
#include <QStringList>

namespace {

constexpr int kSaltBytes = 16;
constexpr int kKeyBytes = 32;
const QLatin1String kScheme("pbkdf2_sha256");

bool constantTimeEquals(const QByteArray &a, const QByteArray &b)
{
    if (a.size() != b.size())
        return false;
    unsigned char diff = 0;
    for (int i = 0; i < a.size(); ++i)
        diff |= static_cast<unsigned char>(a[i]) ^ static_cast<unsigned char>(b[i]);
    return diff == 0;
}

QByteArray randomBytes(int n)
{
    QByteArray out(n, Qt::Uninitialized);
    // QRandomGenerator::system() draws from the operating system's CSPRNG.
    for (int i = 0; i < n; ++i)
        out[i] = static_cast<char>(QRandomGenerator::system()->bounded(256));
    return out;
}

} // namespace

QByteArray PasswordHasher::pbkdf2(const QByteArray &password, const QByteArray &salt,
                                  int iterations, int keyLength)
{
    QMessageAuthenticationCode mac(QCryptographicHash::Sha256, password);
    QByteArray result;
    quint32 block = 1;
    while (result.size() < keyLength) {
        QByteArray first = salt;
        first.append(char((block >> 24) & 0xff));
        first.append(char((block >> 16) & 0xff));
        first.append(char((block >> 8) & 0xff));
        first.append(char(block & 0xff));

        mac.reset();
        mac.addData(first);
        QByteArray u = mac.result();
        QByteArray t = u;
        for (int i = 1; i < iterations; ++i) {
            mac.reset();
            mac.addData(u);
            u = mac.result();
            char *tp = t.data();
            const char *up = u.constData();
            for (int j = 0; j < t.size(); ++j)
                tp[j] = char(tp[j] ^ up[j]);
        }
        result.append(t);
        ++block;
    }
    return result.left(keyLength);
}

QString PasswordHasher::hash(const QString &password)
{
    const QByteArray salt = randomBytes(kSaltBytes);
    const QByteArray key = pbkdf2(password.toUtf8(), salt, kIterations, kKeyBytes);
    return QStringLiteral("%1$%2$%3$%4")
        .arg(kScheme)
        .arg(kIterations)
        .arg(QString::fromLatin1(salt.toHex()), QString::fromLatin1(key.toHex()));
}

bool PasswordHasher::verify(const QString &password, const QString &stored)
{
    const QStringList parts = stored.split(QLatin1Char('$'));
    if (parts.size() != 4 || parts[0] != kScheme)
        return false;
    bool ok = false;
    const int iterations = parts[1].toInt(&ok);
    if (!ok || iterations < 1 || iterations > 10000000)
        return false;
    const QByteArray salt = QByteArray::fromHex(parts[2].toLatin1());
    const QByteArray expected = QByteArray::fromHex(parts[3].toLatin1());
    if (salt.isEmpty() || expected.isEmpty())
        return false;
    const QByteArray actual = pbkdf2(password.toUtf8(), salt, iterations, expected.size());
    return constantTimeEquals(actual, expected);
}

bool PasswordHasher::needsRehash(const QString &stored)
{
    const QStringList parts = stored.split(QLatin1Char('$'));
    if (parts.size() != 4 || parts[0] != kScheme)
        return true;
    return parts[1].toInt() < kIterations;
}
