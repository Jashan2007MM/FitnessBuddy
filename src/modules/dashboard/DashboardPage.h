#pragma once

#include "ui/BasePage.h"

namespace Ui {
class DashboardPage;
}

// Module 2 - dashboard with personalised statistics.
class DashboardPage : public BasePage
{
    Q_OBJECT
public:
    explicit DashboardPage(QWidget *parent = nullptr);
    ~DashboardPage() override;

    void refresh() override;

private:
    void fillWeightChart(const QDate &today, double targetKg);
    void fillRecent(const QDate &today);

    Ui::DashboardPage *ui;
};
