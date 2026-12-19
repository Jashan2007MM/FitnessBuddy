#pragma once

#include "ui/BasePage.h"

namespace Ui {
class WaterPage;
}

// Module 6 - water intake tracker.
class WaterPage : public BasePage
{
    Q_OBJECT
public:
    explicit WaterPage(QWidget *parent = nullptr);
    ~WaterPage() override;

    void refresh() override;
    void setDate(const QDate &date) override;

private:
    void addAmount(int ml);
    void saveGoal();
    void removeLog(qint64 id);
    void updateWeek();

    Ui::WaterPage *ui;
    QDate m_date;
    int m_goal = 2500;
};
