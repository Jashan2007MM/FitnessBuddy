#include "core/Validators.h"

#include <QRegularExpression>

namespace fb::validate {

QString username(const QString &value)
{
    const QString v = value.trimmed();
    if (v.isEmpty())
        return QStringLiteral("Please choose a username.");
    if (v.size() < 3 || v.size() > 24)
        return QStringLiteral("Username must be 3-24 characters long.");
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9_.]+$"));
    if (!re.match(v).hasMatch())
        return QStringLiteral("Use only letters, numbers, dots and underscores.");
    return {};
}

QString email(const QString &value)
{
    const QString v = value.trimmed();
    if (v.isEmpty())
        return QStringLiteral("Please enter your email address.");
    static const QRegularExpression re(
        QStringLiteral("^[A-Za-z0-9._%+\\-]+@[A-Za-z0-9\\-]+(\\.[A-Za-z0-9\\-]+)*\\.[A-Za-z]{2,}$"));
    if (v.size() > 254 || !re.match(v).hasMatch())
        return QStringLiteral("That doesn't look like a valid email address.");
    return {};
}

QString password(const QString &value)
{
    if (value.isEmpty())
        return QStringLiteral("Please enter a password.");
    if (value.size() < 8)
        return QStringLiteral("Password must be at least 8 characters.");
    if (value.size() > 128)
        return QStringLiteral("Password is too long (max 128 characters).");
    bool letter = false, digit = false;
    for (const QChar c : value) {
        letter = letter || c.isLetter();
        digit = digit || c.isDigit();
    }
    if (!letter || !digit)
        return QStringLiteral("Include at least one letter and one number.");
    return {};
}

QString fullName(const QString &value)
{
    if (value.trimmed().size() > 60)
        return QStringLiteral("Name is too long (max 60 characters).");
    return {};
}

int passwordStrength(const QString &value)
{
    if (value.isEmpty())
        return 0;
    int score = 0;
    bool lower = false, upper = false, digit = false, symbol = false;
    for (const QChar c : value) {
        lower = lower || c.isLower();
        upper = upper || c.isUpper();
        digit = digit || c.isDigit();
        symbol = symbol || (!c.isLetterOrNumber());
    }
    if (value.size() >= 8) ++score;
    if (value.size() >= 12) ++score;
    if (lower && upper) ++score;
    if (digit && (symbol || value.size() >= 10)) ++score;
    if (value.size() < 8) score = qMin(score, 1);
    return qBound(0, score, 4);
}

QString passwordStrengthLabel(int strength)
{
    switch (strength) {
    case 0: return QStringLiteral("Too weak");
    case 1: return QStringLiteral("Weak");
    case 2: return QStringLiteral("Okay");
    case 3: return QStringLiteral("Good");
    default: return QStringLiteral("Strong");
    }
}

QString numberInRange(const QString &what, double value, double min, double max, const QString &unit)
{
    if (value < min || value > max) {
        const QString u = unit.isEmpty() ? QString() : QLatin1Char(' ') + unit;
        return QStringLiteral("%1 must be between %2%4 and %3%4.")
            .arg(what)
            .arg(min, 0, 'g', 6)
            .arg(max, 0, 'g', 6)
            .arg(u);
    }
    return {};
}

QString birthDate(const QDate &date)
{
    if (!date.isValid())
        return QStringLiteral("Please enter your date of birth.");
    const int age = QDate::currentDate().year() - date.year();
    if (date > QDate::currentDate())
        return QStringLiteral("Date of birth can't be in the future.");
    if (age < 13)
        return QStringLiteral("FitnessBuddy is for people aged 13 and over.");
    if (age > 120)
        return QStringLiteral("Please check the date of birth.");
    return {};
}

QString requiredText(const QString &what, const QString &value, int maxLen)
{
    const QString v = value.trimmed();
    if (v.isEmpty())
        return QStringLiteral("%1 can't be empty.").arg(what);
    if (v.size() > maxLen)
        return QStringLiteral("%1 is too long (max %2 characters).").arg(what).arg(maxLen);
    return {};
}

} // namespace fb::validate
