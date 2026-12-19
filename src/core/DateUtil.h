#pragma once

#include <QDate>

namespace fb::dateutil {

// Weeks run Monday..Sunday.
inline QDate weekStart(const QDate &d) { return d.addDays(-(d.dayOfWeek() - 1)); }
inline QDate weekEnd(const QDate &d) { return weekStart(d).addDays(6); }

} // namespace fb::dateutil
