#include "ui/components/UiUtils.h"

#include <QDate>
#include <QLabel>
#include <QLayout>
#include <QLocale>
#include <QRegularExpression>
#include <QScrollArea>
#include <QStyle>
#include <QWidget>

namespace ui {

void clearLayout(QLayout *layout)
{
    if (!layout)
        return;
    while (QLayoutItem *item = layout->takeAt(0)) {
        if (QWidget *w = item->widget()) {
            w->hide();
            w->deleteLater();
        }
        if (QLayout *child = item->layout())
            clearLayout(child);
        delete item;
    }
}

void repolish(QWidget *w)
{
    w->style()->unpolish(w);
    w->style()->polish(w);
    w->update();
}

void setProp(QWidget *w, const char *name, const QVariant &value)
{
    if (w->property(name) == value)
        return;
    w->setProperty(name, value);
    repolish(w);
}

void setTone(QLabel *label, const QString &tone)
{
    setProp(label, "tone", tone);
}

void setInvalid(QWidget *w, bool invalid)
{
    setProp(w, "invalid", invalid);
}

void setError(QLabel *label, const QString &message)
{
    label->setText(message);
    label->setVisible(!message.isEmpty());
}

void makeScrollAreasTransparent(QWidget *root)
{
    const auto areas = root->findChildren<QScrollArea *>();
    for (QScrollArea *a : areas) {
        a->setFrameShape(QFrame::NoFrame);
        a->viewport()->setAutoFillBackground(false);
        if (a->widget())
            a->widget()->setAutoFillBackground(false);
    }
}

QLabel *label(const QString &text, const char *role, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    if (role)
        l->setProperty("role", QString::fromLatin1(role));
    return l;
}

QString num(double value, int decimals)
{
    return QLocale(QLocale::English).toString(value, 'f', decimals);
}

QString kcal(double value)
{
    return num(value, 0) + QStringLiteral(" kcal");
}

QString ml(int value)
{
    return num(value, 0) + QStringLiteral(" ml");
}

QString liters(int mlValue)
{
    return QLocale(QLocale::English).toString(mlValue / 1000.0, 'f', 2).remove(QRegularExpression(QStringLiteral("0+$")))
               .remove(QRegularExpression(QStringLiteral("\\.$")))
        + QStringLiteral(" L");
}

QString kg(double value, int decimals)
{
    return num(value, decimals) + QStringLiteral(" kg");
}

QString dateLong(const QDate &d)
{
    return QLocale(QLocale::English).toString(d, QStringLiteral("dddd, d MMMM yyyy"));
}

QString dateShort(const QDate &d)
{
    return QLocale(QLocale::English).toString(d, QStringLiteral("d MMM"));
}

QString dayLabel(const QDate &d)
{
    const QDate today = QDate::currentDate();
    if (d == today) return QStringLiteral("Today");
    if (d == today.addDays(-1)) return QStringLiteral("Yesterday");
    if (d == today.addDays(1)) return QStringLiteral("Tomorrow");
    return QLocale(QLocale::English).toString(d, QStringLiteral("ddd d MMM"));
}

} // namespace ui
