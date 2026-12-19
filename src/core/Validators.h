#pragma once

#include <QDate>
#include <QString>

// Every validator returns an empty string when the value is valid, otherwise a
// short, user-facing message.
namespace fb::validate {

QString username(const QString &value);
QString email(const QString &value);
QString password(const QString &value);
QString fullName(const QString &value);

// 0 (very weak) .. 4 (strong), used by the registration strength meter.
int passwordStrength(const QString &value);
QString passwordStrengthLabel(int strength);

QString numberInRange(const QString &what, double value, double min, double max,
                      const QString &unit = QString());
QString birthDate(const QDate &date);
QString requiredText(const QString &what, const QString &value, int maxLen = 80);

} // namespace fb::validate
