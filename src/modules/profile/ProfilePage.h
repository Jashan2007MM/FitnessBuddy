#pragma once

#include "core/Models.h"
#include "ui/BasePage.h"

namespace Ui {
class ProfilePage;
}

// Module 3 - user profile and fitness goals.
class ProfilePage : public BasePage
{
    Q_OBJECT
public:
    explicit ProfilePage(QWidget *parent = nullptr);
    ~ProfilePage() override;

    void refresh() override;

private:
    void load();
    bool validate(fb::Profile &out);
    void save();
    void updateDerived();
    void useAutoCalories();
    void useAutoWater();
    fb::Profile collect() const;

    Ui::ProfilePage *ui;
    bool m_loading = false;
};
