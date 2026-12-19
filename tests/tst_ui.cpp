// Offscreen end-to-end tests: they drive the real widgets (type into fields, click buttons)
// and check what ends up in the database and on screen.
//
// Set FB_SHOTS=/some/dir to also write a PNG of every page in the light and dark theme.

#include "core/Catalogs.h"
#include "core/DatabaseManager.h"
#include "core/FitnessMath.h"
#include "core/SessionManager.h"
#include "modules/auth/AuthPage.h"
#include "modules/dashboard/DashboardPage.h"
#include "modules/diet/MealDialog.h"
#include "modules/profile/ProfilePage.h"
#include "modules/progress/ProgressPage.h"
#include "modules/shell/AppShell.h"
#include "modules/shell/MainWindow.h"
#include "modules/water/WaterPage.h"
#include "modules/workout/WorkoutDialog.h"
#include "repo/MealRepository.h"
#include "repo/ProfileRepository.h"
#include "repo/SettingsRepository.h"
#include "repo/UserRepository.h"
#include "repo/WaterRepository.h"
#include "repo/WeightRepository.h"
#include "repo/WorkoutRepository.h"
#include "services/SummaryService.h"
#include "ui/ThemeManager.h"
#include "ui/components/Card.h"
#include "ui/components/ListRow.h"
#include "ui/components/MonthCalendar.h"
#include "ui/components/UiUtils.h"

#include <QApplication>
#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QTableWidget>
#include <QDir>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QtTest>

using namespace fb;

namespace {

const QString kPassword = QStringLiteral("Sup3rSecret!x");

QString allText(QWidget *root)
{
    QStringList parts;
    for (QLabel *l : root->findChildren<QLabel *>())
        if (l->isVisibleTo(root))
            parts << l->text();
    return parts.join(QLatin1Char('\n'));
}

template <class T>
T *need(QWidget *root, const char *name)
{
    T *w = root->findChild<T *>(QString::fromLatin1(name));
    if (!w)
        qFatal("widget '%s' not found", name);
    return w;
}

void settle(int ms = 60)
{
    QTest::qWait(ms);
    QCoreApplication::processEvents();
}

} // namespace

class TstUi : public QObject
{
    Q_OBJECT

private:
    MainWindow *win = nullptr;
    qint64 aliceId = 0;
    QString shots = qEnvironmentVariable("FB_SHOTS");

    template <class T>
    T *page(PageId id)
    {
        return qobject_cast<T *>(win->shell()->page(id));
    }

    void registerViaUi(const QString &user, const QString &email)
    {
        AuthPage *a = win->authPage();
        need<QPushButton>(a, "goRegister")->click();
        need<QLineEdit>(a, "registerUsername")->setText(user);
        need<QLineEdit>(a, "registerEmail")->setText(email);
        need<QLineEdit>(a, "registerPassword")->setText(kPassword);
        need<QLineEdit>(a, "registerConfirm")->setText(kPassword);
        need<QPushButton>(a, "registerButton")->click();
    }

    void loginViaUi(const QString &user, const QString &password)
    {
        AuthPage *a = win->authPage();
        need<QLineEdit>(a, "loginUser")->setText(user);
        need<QLineEdit>(a, "loginPassword")->setText(password);
        need<QPushButton>(a, "loginButton")->click();
    }

    void saveShot(const QString &name)
    {
        if (shots.isEmpty())
            return;
        QDir().mkpath(shots);
        win->grab().save(QDir(shots).filePath(name + QStringLiteral(".png")));
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName(QStringLiteral("FitnessBuddyTest"));
        QCoreApplication::setApplicationName(QStringLiteral("FitnessBuddyTest"));
        QSettings().clear();
        ThemeManager::instance().initialize(*static_cast<QApplication *>(QCoreApplication::instance()));
        ThemeManager::instance().setMode(ThemeManager::Mode::Light);
        QVERIFY(DatabaseManager::instance().open(QStringLiteral(":memory:")));
        win = new MainWindow;
        win->resize(1360, 880);
        win->show();
        settle();
    }

    void cleanupTestCase()
    {
        delete win;
        DatabaseManager::instance().close();
    }

    // ---------------------------------------------------------------- auth
    void loginScreenValidation()
    {
        AuthPage *a = win->authPage();
        QVERIFY(!win->isShowingApp());
        need<QPushButton>(a, "loginButton")->click();               // empty form
        QVERIFY(!win->isShowingApp());
        QVERIFY(!need<QLabel>(a, "loginUserError")->text().isEmpty());

        need<QLineEdit>(a, "loginUser")->setText(QStringLiteral("nobody"));
        need<QLineEdit>(a, "loginPassword")->setText(QStringLiteral("whatever1"));
        need<QPushButton>(a, "loginButton")->click();
        QVERIFY(!win->isShowingApp());
        const QString msg = need<QLabel>(a, "loginPasswordError")->text() + need<QLabel>(a, "loginError")->text()
                          + need<QLabel>(a, "loginUserError")->text();
        QVERIFY2(!msg.isEmpty(), "a failed login must explain itself");
    }

    void registerValidation()
    {
        AuthPage *a = win->authPage();
        need<QPushButton>(a, "goRegister")->click();
        need<QLineEdit>(a, "registerUsername")->setText(QStringLiteral("al"));
        need<QLineEdit>(a, "registerEmail")->setText(QStringLiteral("not-an-email"));
        need<QLineEdit>(a, "registerPassword")->setText(QStringLiteral("short"));
        need<QLineEdit>(a, "registerConfirm")->setText(QStringLiteral("different"));
        need<QPushButton>(a, "registerButton")->click();
        QVERIFY(!win->isShowingApp());
        QVERIFY(!need<QLabel>(a, "usernameError")->text().isEmpty());
        QCOMPARE(UserRepository::findByLogin(QStringLiteral("al")).has_value(), false);

        // mismatched confirmation is reported on its own field
        need<QLineEdit>(a, "registerUsername")->setText(QStringLiteral("alice"));
        need<QLineEdit>(a, "registerEmail")->setText(QStringLiteral("alice@example.com"));
        need<QLineEdit>(a, "registerPassword")->setText(kPassword);
        need<QLineEdit>(a, "registerConfirm")->setText(kPassword + QLatin1Char('x'));
        need<QPushButton>(a, "registerButton")->click();
        QVERIFY(!win->isShowingApp());
        QVERIFY(!need<QLabel>(a, "confirmError")->text().isEmpty());
    }

    void registerLandsOnProfile()
    {
        AuthPage *a = win->authPage();
        need<QLineEdit>(a, "registerConfirm")->setText(kPassword);
        need<QPushButton>(a, "registerButton")->click();
        settle();
        QVERIFY(win->isShowingApp());
        QVERIFY(SessionManager::instance().isLoggedIn());
        aliceId = SessionManager::instance().userId();
        QCOMPARE(SessionManager::instance().username(), QStringLiteral("alice"));
        // brand-new account has no body data, so the shell opens the profile (onboarding)
        QCOMPARE(win->shell()->currentPage(), PageId::Profile);

        // duplicate registration is rejected
        win->logout();
        registerViaUi(QStringLiteral("alice"), QStringLiteral("other@example.com"));
        QVERIFY(!win->isShowingApp());
        QVERIFY(!need<QLabel>(win->authPage(), "usernameError")->text().isEmpty());

        loginViaUi(QStringLiteral("ALICE"), kPassword);     // user names are case-insensitive
        settle();
        QVERIFY(win->isShowingApp());
        QCOMPARE(SessionManager::instance().userId(), aliceId);
    }

    // ------------------------------------------------------------- profile
    void profileSaveAndValidate()
    {
        auto *p = page<ProfilePage>(PageId::Profile);
        win->shell()->showPage(PageId::Profile);
        settle();

        // invalid birth date in the future is blocked by the control; invalid target is reported inline
        need<QLineEdit>(p, "nameEdit")->setText(QStringLiteral("Alice Archer"));
        need<QComboBox>(p, "sexCombo")->setCurrentIndex(0);
        need<QDateEdit>(p, "birthEdit")->setDate(QDate::currentDate().addYears(-30));
        need<QDoubleSpinBox>(p, "heightSpin")->setValue(168);
        need<QDoubleSpinBox>(p, "weightSpin")->setValue(78);
        need<QComboBox>(p, "goalCombo")->setCurrentIndex(0);               // lose weight
        need<QDoubleSpinBox>(p, "targetWeightSpin")->setValue(85);         // above current: invalid for "lose"
        need<QPushButton>(p, "saveButton")->click();
        QVERIFY(!need<QLabel>(p, "targetError")->text().isEmpty());
        QVERIFY(!ProfileRepository::get(aliceId).hasBodyData());           // nothing saved

        need<QDoubleSpinBox>(p, "targetWeightSpin")->setValue(70);
        need<QPushButton>(p, "saveButton")->click();
        settle();
        const Profile saved = ProfileRepository::get(aliceId);
        QVERIFY(saved.hasBodyData());
        QCOMPARE(saved.fullName, QStringLiteral("Alice Archer"));
        QCOMPARE(saved.goal, Goal::Lose);
        QVERIFY(saved.calorieTarget > 1200);          // filled in automatically
        QCOMPARE(SessionManager::instance().displayName(), QStringLiteral("Alice"));
        QVERIFY(need<QLabel>(win->shell(), "userNameLabel")->text().contains(QStringLiteral("Alice")));
    }

    // --------------------------------------------------------------- water
    void waterFlow()
    {
        auto *w = page<WaterPage>(PageId::Water);
        win->shell()->showPage(PageId::Water);
        settle();
        QCOMPARE(WaterRepository::total(aliceId, QDate::currentDate()), 0);
        QVERIFY(need<QWidget>(w, "logEmpty")->isVisibleTo(w));            // empty state shown

        need<QPushButton>(w, "add250")->click();
        need<QPushButton>(w, "add500")->click();
        need<QSpinBox>(w, "customSpin")->setValue(150);
        need<QPushButton>(w, "addCustomButton")->click();
        settle();
        QCOMPARE(WaterRepository::total(aliceId, QDate::currentDate()), 900);
        QVERIFY(!need<QWidget>(w, "logEmpty")->isVisibleTo(w));
        QVERIFY2(allText(w).contains(ui::liters(900)), qPrintable(allText(w)));

        need<QSpinBox>(w, "goalSpin")->setValue(3000);
        need<QPushButton>(w, "saveGoalButton")->click();
        QCOMPARE(ProfileRepository::get(aliceId).waterTargetMl, 3000);
    }

    // ---------------------------------------------------------- diet/meals
    void mealDialogFlow()
    {
        // empty name + zero calories are rejected
        MealDialog bad(QDate::currentDate(), MealType::Lunch, nullptr);
        need<QPushButton>(&bad, "saveButton")->click();
        QVERIFY(bad.result() != QDialog::Accepted);
        QVERIFY(!need<QLabel>(&bad, "nameError")->text().isEmpty());
        QVERIFY(!need<QLabel>(&bad, "caloriesError")->text().isEmpty());

        // quick pick + servings scale the macros
        MealDialog dlg(QDate::currentDate(), MealType::Breakfast, nullptr);
        auto *food = need<QComboBox>(&dlg, "foodCombo");
        QVERIFY(food->count() > 5);
        emit food->activated(1);
        const auto &f = catalog::foods().first();
        QCOMPARE(need<QSpinBox>(&dlg, "caloriesSpin")->value(), f.calories);
        need<QDoubleSpinBox>(&dlg, "servingsSpin")->setValue(2.0);
        QCOMPARE(need<QSpinBox>(&dlg, "caloriesSpin")->value(), f.calories * 2);
        need<QPushButton>(&dlg, "saveButton")->click();
        QCOMPARE(dlg.result(), static_cast<int>(QDialog::Accepted));
        Meal m = dlg.meal();
        m.userId = aliceId;
        QCOMPARE(m.calories, f.calories * 2);
        QVERIFY(MealRepository::add(m).has_value());
        settle();
        QCOMPARE(SummaryService::day(aliceId, QDate::currentDate()).caloriesIn, f.calories * 2);

        // planned (not eaten) food does not count toward totals
        Meal planned;
        planned.userId = aliceId;
        planned.date = QDate::currentDate();
        planned.type = MealType::Dinner;
        planned.name = QStringLiteral("Planned pasta");
        planned.calories = 700;
        planned.protein = 25;
        planned.carbs = 90;
        planned.fat = 20;
        planned.eaten = false;
        const auto id = MealRepository::add(planned);
        QVERIFY(id.has_value());
        QCOMPARE(SummaryService::day(aliceId, QDate::currentDate()).caloriesIn, f.calories * 2);
        QCOMPARE(SummaryService::day(aliceId, QDate::currentDate()).caloriesPlanned, 700);
        QVERIFY(MealRepository::setEaten(aliceId, *id, true));
        QCOMPARE(SummaryService::day(aliceId, QDate::currentDate()).caloriesIn, f.calories * 2 + 700);
    }

    // ------------------------------------------------------------ workouts
    void workoutDialogFlow()
    {
        WorkoutDialog dlg(QDate::currentDate(), 78.0, nullptr, 0);
        QVERIFY(!need<QLineEdit>(&dlg, "nameEdit")->text().isEmpty());     // template filled the name
        QVERIFY(need<QTableWidget>(&dlg, "exerciseTable")->rowCount() > 0);
        need<QPushButton>(&dlg, "saveButton")->click();
        QCOMPARE(dlg.result(), static_cast<int>(QDialog::Accepted));
        Workout w = dlg.workout();
        QVERIFY(w.caloriesBurned > 0);              // estimate used when the field is left at 0
        QVERIFY(!w.exercises.isEmpty());
        const auto id = WorkoutRepository::add(aliceId, w);
        QVERIFY(id.has_value());
        QCOMPARE(SummaryService::day(aliceId, QDate::currentDate()).workoutsPlanned, 1);
        QCOMPARE(SummaryService::day(aliceId, QDate::currentDate()).workoutsDone, 0);
        QVERIFY(WorkoutRepository::setCompleted(aliceId, *id, true, w.caloriesBurned));
        const DaySummary s = SummaryService::day(aliceId, QDate::currentDate());
        QCOMPARE(s.workoutsDone, 1);
        QCOMPARE(s.caloriesBurned, w.caloriesBurned);
        settle();
    }

    // ------------------------------------------------------------ progress
    void weightFlow()
    {
        auto *pg = page<ProgressPage>(PageId::Progress);
        win->shell()->showPage(PageId::Progress);
        settle();
        for (int i = 20; i >= 0; i -= 4) {          // historical weigh-ins so the charts have content
            QVERIFY(WeightRepository::upsert(aliceId, QDate::currentDate().addDays(-i), 78.0 - (20 - i) * 0.1));
        }
        need<QDoubleSpinBox>(pg, "weightSpin")->setValue(76.4);
        need<QPushButton>(pg, "saveButton")->click();
        settle();
        const auto latest = WeightRepository::latest(aliceId);
        QVERIFY(latest.has_value());
        QCOMPARE(latest->kg, 76.4);
        QCOMPARE(latest->date, QDate::currentDate());
        QCOMPARE(ProfileRepository::get(aliceId).weightKg, 76.4);         // profile weight follows the latest entry

        // logging again on the same day replaces rather than duplicates
        const int before = WeightRepository::all(aliceId).size();
        need<QDoubleSpinBox>(pg, "weightSpin")->setValue(76.1);
        need<QPushButton>(pg, "saveButton")->click();
        QCOMPARE(WeightRepository::all(aliceId).size(), before);
        QCOMPARE(WeightRepository::latest(aliceId)->kg, 76.1);
    }

    // ----------------------------------------------------------- dashboard
    void dashboardUpdatesAutomatically()
    {
        auto *d = page<DashboardPage>(PageId::Dashboard);
        win->shell()->showPage(PageId::Dashboard);
        settle(150);
        const QString before = allText(d);
        QVERIFY2(before.contains(ui::liters(900)), qPrintable(before));
        QVERIFY(before.contains(QStringLiteral("Alice")));

        QVERIFY(WaterRepository::add(aliceId, QDate::currentDate(), 600));    // nobody touches the dashboard
        settle(150);
        const QString after = allText(d);
        QVERIFY2(after.contains(ui::liters(1500)), qPrintable(after));
        QVERIFY(!after.contains(ui::liters(900)) || ui::liters(900) == ui::liters(1500));
    }

    void historyShowsRecords()
    {
        win->shell()->showPage(PageId::History, QDate::currentDate());
        settle(150);
        QWidget *h = win->shell()->page(PageId::History);
        const QString text = allText(h);
        QVERIFY2(text.contains(ui::kcal(SummaryService::day(aliceId, QDate::currentDate()).caloriesIn)), qPrintable(text));
        // a day with nothing shows the empty state
        win->shell()->showPage(PageId::History, QDate::currentDate().addDays(-200));
        settle(100);
        QVERIFY(need<QWidget>(h, "dayEmpty")->isVisibleTo(h));
    }

    // ------------------------------------------------------------ settings
    void themeSettingPersists()
    {
        win->shell()->showPage(PageId::Settings);
        settle();
        QWidget *s = win->shell()->page(PageId::Settings);
        need<QPushButton>(s, "themeDark")->click();
        QVERIFY(ThemeManager::instance().isDark());
        QCOMPARE(SettingsRepository::get(aliceId, QStringLiteral("theme.mode")), QStringLiteral("dark"));
        need<QPushButton>(s, "themeLight")->click();
        QVERIFY(!ThemeManager::instance().isDark());
    }

    void passwordChange()
    {
        QWidget *s = win->shell()->page(PageId::Settings);
        need<QLineEdit>(s, "currentPwEdit")->setText(QStringLiteral("wrong-password1"));
        need<QLineEdit>(s, "newPwEdit")->setText(QStringLiteral("An0therSecret!"));
        need<QLineEdit>(s, "confirmPwEdit")->setText(QStringLiteral("An0therSecret!"));
        need<QPushButton>(s, "changePwButton")->click();
        QVERIFY(!need<QLabel>(s, "currentPwError")->text().isEmpty());

        need<QLineEdit>(s, "currentPwEdit")->setText(kPassword);
        need<QPushButton>(s, "changePwButton")->click();
        QVERIFY(need<QLineEdit>(s, "currentPwEdit")->text().isEmpty());     // cleared after success
        // change it back for the following tests
        need<QLineEdit>(s, "currentPwEdit")->setText(QStringLiteral("An0therSecret!"));
        need<QLineEdit>(s, "newPwEdit")->setText(kPassword);
        need<QLineEdit>(s, "confirmPwEdit")->setText(kPassword);
        need<QPushButton>(s, "changePwButton")->click();
        QVERIFY(need<QLabel>(s, "currentPwError")->text().isEmpty());
    }

    // --------------------------------------------------- isolation/restart
    void usersAreIsolated()
    {
        const int aliceMeals = MealRepository::forDate(aliceId, QDate::currentDate()).size();
        QVERIFY(aliceMeals > 0);

        win->logout();
        QVERIFY(!win->isShowingApp());
        QVERIFY(!SessionManager::instance().isLoggedIn());
        QVERIFY(win->shell() == nullptr);
        settle();

        registerViaUi(QStringLiteral("bob"), QStringLiteral("bob@example.com"));
        settle();
        QVERIFY(win->isShowingApp());
        const qint64 bobId = SessionManager::instance().userId();
        QVERIFY(bobId != aliceId);

        // Bob sees an empty world
        QCOMPARE(WaterRepository::total(bobId, QDate::currentDate()), 0);
        QVERIFY(MealRepository::forDate(bobId, QDate::currentDate()).isEmpty());
        QVERIFY(WorkoutRepository::forDate(bobId, QDate::currentDate()).isEmpty());
        QVERIFY(WeightRepository::all(bobId).isEmpty());
        win->shell()->showPage(PageId::Dashboard);
        settle(150);
        QWidget *dash = win->shell()->page(PageId::Dashboard);
        const QString text = allText(dash);
        QVERIFY(!text.contains(QStringLiteral("Alice")));
        QVERIFY(text.contains(QStringLiteral("bob"), Qt::CaseInsensitive));
        QCOMPARE(need<QTableWidget>(dash, "recentTable")->item(0, 1)->text(), QStringLiteral("-"));

        // Bob cannot touch Alice's rows even by id
        const auto aliceMeal = MealRepository::forDate(aliceId, QDate::currentDate()).first();
        QVERIFY(!MealRepository::get(bobId, aliceMeal.id).has_value());
        QVERIFY(!MealRepository::remove(bobId, aliceMeal.id));
        QCOMPARE(MealRepository::forDate(aliceId, QDate::currentDate()).size(), aliceMeals);

        win->logout();
        loginViaUi(QStringLiteral("alice"), QStringLiteral("not-the-password1"));
        QVERIFY(!win->isShowingApp());
        loginViaUi(QStringLiteral("alice"), kPassword);
        settle();
        QVERIFY(win->isShowingApp());
        QCOMPARE(SessionManager::instance().userId(), aliceId);
        QCOMPARE(MealRepository::forDate(aliceId, QDate::currentDate()).size(), aliceMeals);   // data persisted
        QCOMPARE(win->shell()->currentPage(), PageId::Dashboard);                                // profile complete -> dashboard
    }

    // -------------------------------------------------------------- layout
    void sidebarCollapsesWhenNarrow()
    {
        QWidget *sidebar = need<QWidget>(win->shell(), "Sidebar");
        win->resize(1360, 880);
        settle();
        QCOMPARE(sidebar->width(), 236);
        win->resize(940, 700);
        settle();
        QVERIFY2(sidebar->width() < 100, qPrintable(QString::number(sidebar->width())));
        win->resize(1360, 880);
        settle();
        QCOMPARE(sidebar->width(), 236);
    }

    void noPageOverflowsHorizontally()
    {
        // every page must fit inside a 960 px window without a horizontal scroll bar
        win->resize(960, 700);
        settle(100);
        const PageId all[] = { PageId::Dashboard, PageId::Profile, PageId::Bmi, PageId::Calories, PageId::Water,
                               PageId::Diet, PageId::Workouts, PageId::Progress, PageId::History, PageId::Settings };
        for (PageId id : all) {
            win->shell()->showPage(id);
            settle(120);
            BasePage *p = win->shell()->page(id);
            QVERIFY(p != nullptr);
            QVERIFY2(p->minimumSizeHint().width() <= p->width() + 1,
                     qPrintable(QStringLiteral("page %1: min %2 > width %3").arg(static_cast<int>(id)).arg(p->minimumSizeHint().width()).arg(p->width())));
            // nothing may be squashed below the height it needs (this once hid list rows and overlapped the calendar)
            const QList<QWidget *> all = p->findChildren<QWidget *>();
            for (QWidget *w : all) {
                if (!w->isVisibleTo(p) || !(qobject_cast<Card *>(w) || qobject_cast<ListRow *>(w) || qobject_cast<MonthCalendar *>(w)))
                    continue;
                QVERIFY2(w->height() + 1 >= w->minimumSizeHint().height(),
                         qPrintable(QStringLiteral("page %1: %2 '%3' is %4 px tall but needs %5")
                                        .arg(static_cast<int>(id)).arg(QString::fromLatin1(w->metaObject()->className()), w->objectName())
                                        .arg(w->height()).arg(w->minimumSizeHint().height())));
            }
        }
        win->resize(1360, 880);
        settle();
    }


    void screenshotsOfEveryPage()
    {
        if (shots.isEmpty())
            QSKIP("set FB_SHOTS=<dir> to write screenshots");
        // richer demo data so the charts and lists have something to show
        for (int i = 1; i <= 6; ++i) {
            const QDate d = QDate::currentDate().addDays(-i);
            WaterRepository::add(aliceId, d, 1500 + i * 150);
            Meal m;
            m.userId = aliceId;
            m.date = d;
            m.type = MealType::Lunch;
            m.name = QStringLiteral("Chicken & rice");
            m.calories = 1500 + i * 90;
            m.protein = 90;
            m.carbs = 180;
            m.fat = 40;
            MealRepository::add(m);
        }
        const PageId all[] = { PageId::Dashboard, PageId::Profile, PageId::Bmi, PageId::Calories, PageId::Water,
                               PageId::Diet, PageId::Workouts, PageId::Progress, PageId::History, PageId::Settings };
        const char *names[] = { "dashboard", "profile", "bmi", "calories", "water", "diet", "workouts", "progress", "history", "settings" };
        for (ThemeManager::Mode mode : { ThemeManager::Mode::Light, ThemeManager::Mode::Dark }) {
            ThemeManager::instance().setMode(mode);
            const QString suffix = mode == ThemeManager::Mode::Light ? QStringLiteral("light") : QStringLiteral("dark");
            win->resize(1360, 1500);
            for (int i = 0; i < 10; ++i) {
                win->shell()->showPage(all[i]);
                settle(900);                       // let chart animations finish
                saveShot(QStringLiteral("%1-%2").arg(QString::fromLatin1(names[i]), suffix));
            }
        }
        ThemeManager::instance().setMode(ThemeManager::Mode::Light);
        win->logout();
        settle(200);
        saveShot(QStringLiteral("login-light"));
        ThemeManager::instance().setMode(ThemeManager::Mode::Dark);
        settle(200);
        saveShot(QStringLiteral("login-dark"));
        need<QPushButton>(win->authPage(), "goRegister")->click();
        settle(200);
        saveShot(QStringLiteral("register-dark"));
        ThemeManager::instance().setMode(ThemeManager::Mode::Light);
    }
};

QTEST_MAIN(TstUi)
#include "tst_ui.moc"
