#pragma once

#include "core/Models.h"
#include "ui/BasePage.h"

namespace Ui {
class DietPage;
}

// Module 7 - diet planner and meal tracking.
class DietPage : public BasePage
{
    Q_OBJECT
public:
    explicit DietPage(QWidget *parent = nullptr);
    ~DietPage() override;

    void refresh() override;
    void setDate(const QDate &date) override;

private:
    void addMeal(fb::MealType type);
    void editMeal(qint64 id);
    void deleteMeal(qint64 id);
    void toggleEaten(qint64 id, bool eaten);
    void copyPrevious();

    Ui::DietPage *ui;
    QDate m_date;
};
