#pragma once

#include "ui/BasePage.h"

namespace Ui {
class BmiPage;
}

// Module 4 - BMI calculator.
class BmiPage : public BasePage
{
    Q_OBJECT
public:
    explicit BmiPage(QWidget *parent = nullptr);
    ~BmiPage() override;

    void refresh() override;

private:
    void recalc();
    void useProfile();
    void logWeight();
    void updateTrend();

    Ui::BmiPage *ui;
    bool m_loading = false;
    bool m_touched = false;     // user typed their own numbers; don't overwrite them on refresh
    double m_profileHeight = 0;
};
