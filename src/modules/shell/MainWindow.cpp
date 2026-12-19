#include "modules/shell/MainWindow.h"

#include "core/SessionManager.h"
#include "modules/auth/AuthPage.h"
#include "modules/bmi/BmiPage.h"
#include "modules/calorie/CaloriePage.h"
#include "modules/dashboard/DashboardPage.h"
#include "modules/diet/DietPage.h"
#include "modules/history/HistoryPage.h"
#include "modules/profile/ProfilePage.h"
#include "modules/progress/ProgressPage.h"
#include "modules/settings/SettingsPage.h"
#include "modules/shell/AppShell.h"
#include "modules/water/WaterPage.h"
#include "modules/workout/WorkoutPage.h"
#include "repo/ProfileRepository.h"
#include "ui/IconProvider.h"
#include "ui/ThemeManager.h"
#include "ui/components/Toast.h"

#include <QCloseEvent>
#include <QGuiApplication>
#include <QScreen>
#include <QSettings>
#include <QStackedWidget>

using namespace fb;

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), m_root(new QStackedWidget(this)), m_auth(new AuthPage(this))
{
    setWindowTitle(QStringLiteral("FitnessBuddy"));
    setWindowIcon(QIcon(IconProvider::brandLogo(128)));
    setMinimumSize(880, 620);
    setCentralWidget(m_root);
    m_root->addWidget(m_auth);
    connect(m_auth, &AuthPage::authenticated, this, &MainWindow::onAuthenticated);

    QSettings s;
    if (s.contains(QStringLiteral("window/geometry")))
        restoreGeometry(s.value(QStringLiteral("window/geometry")).toByteArray());
    else
        resize(1280, 820);
}

bool MainWindow::isShowingApp() const
{
    return m_shell && m_root->currentWidget() == m_shell;
}

void MainWindow::onAuthenticated(const UserRecord &user, bool isNewAccount)
{
    SessionManager::instance().login(user);
    ThemeManager::instance().loadForUser(user.id);
    const Profile p = ProfileRepository::get(user.id);
    SessionManager::instance().setDisplayName(p.shownName(user.username));
    buildShell(isNewAccount);
}

void MainWindow::buildShell(bool isNewAccount)
{
    m_shell = new AppShell(this);
    m_shell->registerPage(PageId::Dashboard, new DashboardPage);
    m_shell->registerPage(PageId::Profile, new ProfilePage);
    m_shell->registerPage(PageId::Bmi, new BmiPage);
    m_shell->registerPage(PageId::Calories, new CaloriePage);
    m_shell->registerPage(PageId::Water, new WaterPage);
    m_shell->registerPage(PageId::Diet, new DietPage);
    m_shell->registerPage(PageId::Workouts, new WorkoutPage);
    m_shell->registerPage(PageId::Progress, new ProgressPage);
    m_shell->registerPage(PageId::History, new HistoryPage);
    auto *settings = new SettingsPage;
    m_shell->registerPage(PageId::Settings, settings);

    connect(m_shell, &AppShell::logoutRequested, this, &MainWindow::logout);
    connect(settings, &SettingsPage::logoutRequested, m_shell, &AppShell::logoutRequested);
    connect(settings, &SettingsPage::accountDeleted, this, &MainWindow::logout);

    m_root->addWidget(m_shell);
    m_root->setCurrentWidget(m_shell);
    const bool needsProfile = !ProfileRepository::get(SessionManager::instance().userId()).hasBodyData();
    m_shell->startAt(needsProfile);
    if (needsProfile)
        Toast::show(m_shell, isNewAccount ? QStringLiteral("Welcome! Tell us about yourself to personalise FitnessBuddy.")
                                          : QStringLiteral("Complete your profile to get accurate targets."),
                    Toast::Kind::Info);
}

void MainWindow::logout()
{
    SessionManager::instance().logout();
    m_root->setCurrentWidget(m_auth);
    if (m_shell) {
        m_root->removeWidget(m_shell);
        m_shell->hide();
        m_shell->deleteLater();     // may be mid-signal (button click inside the shell)
        m_shell = nullptr;
    }
    m_auth->reset();
}

void MainWindow::closeEvent(QCloseEvent *e)
{
    QSettings().setValue(QStringLiteral("window/geometry"), saveGeometry());
    QMainWindow::closeEvent(e);
}
