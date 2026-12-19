#pragma once

#include <QDate>
#include <QMap>
#include <QWidget>

// Hand-painted month view with per-day activity dots. Used by the History page
// and (inside a popup) by the DateNavigator.
class MonthCalendar : public QWidget
{
    Q_OBJECT
public:
    enum Marker { Meals = 1, Water = 2, Workout = 4, Weight = 8 };

    explicit MonthCalendar(QWidget *parent = nullptr);

    QDate selectedDate() const { return m_selected; }
    QDate month() const { return m_month; }                   // first day of the shown month
    void setSelectedDate(const QDate &d, bool followMonth = true);
    void setMonth(const QDate &anyDayInMonth);
    void setMarkers(const QMap<QDate, int> &markers);

    QSize sizeHint() const override { return { 340, 340 }; }
    QSize minimumSizeHint() const override { return { 280, 300 }; }

signals:
    void dateSelected(const QDate &date);
    void monthChanged(const QDate &firstOfMonth);

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void leaveEvent(QEvent *) override;

private:
    static constexpr int kHeader = 44;
    static constexpr int kWeekdays = 26;
    QDate dateAt(const QPointF &pos) const;
    QRectF cellRect(int index) const;
    QDate gridStart() const;
    QRectF prevRect() const { return QRectF(4, 4, 36, 36); }
    QRectF nextRect() const { return QRectF(width() - 40, 4, 36, 36); }

    QDate m_month;
    QDate m_selected;
    QDate m_hover;
    QMap<QDate, int> m_markers;
};
