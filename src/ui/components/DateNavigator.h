#pragma once

#include <QDate>
#include <QMap>
#include <QWidget>
#include <functional>

class MonthCalendar;
class QFrame;
class QPushButton;

// [<]  Today · Sun 1 Nov  [>]  [Today]  - the date picker used by Water, Diet and Workouts.
class DateNavigator : public QWidget
{
    Q_OBJECT
public:
    explicit DateNavigator(QWidget *parent = nullptr);

    QDate date() const { return m_date; }
    void setDate(const QDate &date);          // does not emit dateChanged
    void setMarkerProvider(std::function<QMap<QDate, int>(const QDate &firstOfMonth)> provider);

signals:
    void dateChanged(const QDate &date);

private:
    void changeTo(const QDate &d);
    void refreshText();
    void togglePopup();

    QDate m_date;
    QPushButton *m_prev;
    QPushButton *m_next;
    QPushButton *m_dateButton;
    QPushButton *m_today;
    QFrame *m_popup = nullptr;
    MonthCalendar *m_calendar = nullptr;
    std::function<QMap<QDate, int>(const QDate &)> m_markers;
};
