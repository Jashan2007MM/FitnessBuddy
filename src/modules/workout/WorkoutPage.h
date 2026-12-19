#pragma once

#include "ui/BasePage.h"

namespace Ui {
class WorkoutPage;
}

// Module 8 - workout planner and exercise tracking.
class WorkoutPage : public BasePage
{
    Q_OBJECT
public:
    explicit WorkoutPage(QWidget *parent = nullptr);
    ~WorkoutPage() override;

    void refresh() override;
    void setDate(const QDate &date) override;

private:
    void addWorkout(int templateIndex = -1);
    void editWorkout(qint64 id);
    void deleteWorkout(qint64 id);
    void toggleCompleted(qint64 id, bool completed);
    void updateWeek();
    void showExercises();
    double bodyWeight() const;

    Ui::WorkoutPage *ui;
    QDate m_date;
    qint64 m_selectedId = 0;
};
