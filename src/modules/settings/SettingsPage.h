#pragma once

#include "ui/BasePage.h"

namespace Ui {
class SettingsPage;
}
class QButtonGroup;

// Module 11 - settings and logout.
class SettingsPage : public BasePage
{
    Q_OBJECT
public:
    explicit SettingsPage(QWidget *parent = nullptr);
    ~SettingsPage() override;

    void refresh() override;

signals:
    void logoutRequested();     // user confirmed
    void accountDeleted();

private:
    void buildAccentSwatches();
    void syncThemeControls();
    void applyMode(int mode);
    void changePassword();
    void exportJson();
    void exportCsv();
    void clearData();
    void deleteAccount();
    void confirmLogout();

    Ui::SettingsPage *ui;
    QButtonGroup *m_modeGroup;
};
