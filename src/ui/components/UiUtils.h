#pragma once

#include <QString>
#include <QVariant>

class QLabel;
class QLayout;
class QWidget;

// Small helpers shared by every page.
namespace ui {

void clearLayout(QLayout *layout);                        // deletes all items + their widgets
void repolish(QWidget *w);                                // re-apply the style sheet after a property change
void setProp(QWidget *w, const char *name, const QVariant &value);
void setTone(QLabel *label, const QString &tone);         // "success" | "warning" | "danger" | "info" | "accent" | "neutral"
void setInvalid(QWidget *w, bool invalid);                // red outline on inputs
void setError(QLabel *label, const QString &message);     // shows/hides an inline error label
void makeScrollAreasTransparent(QWidget *root);

QLabel *label(const QString &text, const char *role = nullptr, QWidget *parent = nullptr);

// Locale-independent formatting so numbers look identical everywhere ("1,420").
QString num(double value, int decimals = 0);
QString kcal(double value);
QString ml(int value);
QString liters(int ml);
QString kg(double value, int decimals = 1);
QString dateLong(const QDate &d);                         // "Sunday, 1 November 2026"
QString dateShort(const QDate &d);                        // "1 Nov"
QString dayLabel(const QDate &d);                         // "Today", "Yesterday", "Tomorrow" or "Mon 26 Oct"

} // namespace ui
