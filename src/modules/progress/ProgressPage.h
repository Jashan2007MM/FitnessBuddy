#pragma once

#include "ui/BasePage.h"

namespace Ui {
class ProgressPage;
}

// Module 9 - progress tracker with weight history and interactive graphs.
class ProgressPage : public BasePage
{
    Q_OBJECT
public:
    explicit ProgressPage(QWidget *parent = nullptr);
    ~ProgressPage() override;

    void refresh() override;

private:
    void saveWeight();
    void removeEntry(qint64 id);
    int rangeDays() const;     // 0 = all

    Ui::ProgressPage *ui;
};
