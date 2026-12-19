#pragma once

#include "ui/BasePage.h"

namespace Ui {
class CaloriePage;
}

// Module 5 - daily calorie calculator.
class CaloriePage : public BasePage
{
    Q_OBJECT
public:
    explicit CaloriePage(QWidget *parent = nullptr);
    ~CaloriePage() override;

    void refresh() override;

private:
    void recalc();
    void useProfile();
    void applyToProfile();

    Ui::CaloriePage *ui;
    bool m_loading = false;
    bool m_touched = false;
};
