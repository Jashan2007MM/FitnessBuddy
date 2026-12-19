#pragma once

#include "core/Models.h"

#include <QDialog>

namespace Ui {
class MealDialog;
}

// Add / edit one meal entry. Quick-pick from the built-in food list or type your own values.
class MealDialog : public QDialog
{
    Q_OBJECT
public:
    // `existing` != null -> edit mode (id, user and eaten flag are preserved).
    MealDialog(const QDate &date, fb::MealType type, const fb::Meal *existing, QWidget *parent = nullptr);
    ~MealDialog() override;

    fb::Meal meal() const { return m_meal; }

private:
    void pickFood(int index);
    void applyServings();
    void accept() override;
    void updateInfo();

    Ui::MealDialog *ui;
    fb::Meal m_meal;
    // per-serving values used to scale the totals when servings change
    double m_baseCal = 0, m_baseP = 0, m_baseC = 0, m_baseF = 0;
    bool m_updating = false;
};
