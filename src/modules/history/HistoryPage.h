#pragma once

#include "ui/BasePage.h"

namespace Ui {
class HistoryPage;
}

// Module 10 - daily history with date-wise records.
class HistoryPage : public BasePage
{
    Q_OBJECT
public:
    explicit HistoryPage(QWidget *parent = nullptr);
    ~HistoryPage() override;

    void refresh() override;
    void setDate(const QDate &date) override;

private:
    void loadMarkers();
    void showDay();
    void fillRecent();

    Ui::HistoryPage *ui;
    QDate m_date;
};
