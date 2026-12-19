// Headless tests for everything below the UI: hashing, validation, maths,
// database, repositories, user isolation, persistence, services.

#include "core/AppEvents.h"
#include "core/DatabaseManager.h"
#include "core/DateUtil.h"
#include "core/FitnessMath.h"
#include "core/PasswordHasher.h"
#include "core/Validators.h"
#include "repo/MealRepository.h"
#include "repo/ProfileRepository.h"
#include "repo/SettingsRepository.h"
#include "repo/UserRepository.h"
#include "repo/WaterRepository.h"
#include "repo/WeightRepository.h"
#include "repo/WorkoutRepository.h"
#include "services/AuthService.h"
#include "services/DataService.h"
#include "services/SummaryService.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

using namespace fb;

class TestCore : public QObject
{
    Q_OBJECT

private:
    qint64 makeUser(const QString &name)
    {
        const AuthResult r = AuthService::registerUser(name, name + "@example.com", "Passw0rd!x", "Passw0rd!x");
        return r.ok ? r.user.id : 0;
    }

private slots:
    void init()
    {
        AuthService::resetThrottle();
        QVERIFY(DatabaseManager::instance().open(QStringLiteral(":memory:")));
    }
    void cleanup() { DatabaseManager::instance().close(); }

    // ------------------------------------------------------------ hashing
    void pbkdf2_knownAnswers()
    {
        QCOMPARE(PasswordHasher::pbkdf2("password", "salt", 1, 32).toHex(),
                 QByteArray("120fb6cffcf8b32c43e7225256c4f837a86548c92ccc35480805987cb70be17b"));
        QCOMPARE(PasswordHasher::pbkdf2("password", "salt", 4096, 32).toHex(),
                 QByteArray("c5e478d59288c841aa530db6845c4c8d962893a001ce4e11a4963873aa98134a"));
        // multi-block output (40 bytes)
        QCOMPARE(PasswordHasher::pbkdf2("passwordPASSWORDpassword",
                                        "saltSALTsaltSALTsaltSALTsaltSALTsalt", 4096, 40).toHex(),
                 QByteArray("348c89dbcbd32b2f32d814b8116e84cf2b17347ebc1800181c4e2a1fb8dd53e1c635518c7dac47e9"));
    }
    void hash_verifyAndSalting()
    {
        const QString h1 = PasswordHasher::hash("correct horse 9");
        const QString h2 = PasswordHasher::hash("correct horse 9");
        QVERIFY(h1.startsWith("pbkdf2_sha256$"));
        QVERIFY2(h1 != h2, "salt must differ between hashes");
        QVERIFY(!h1.contains("correct horse"));
        QVERIFY(PasswordHasher::verify("correct horse 9", h1));
        QVERIFY(PasswordHasher::verify("correct horse 9", h2));
        QVERIFY(!PasswordHasher::verify("correct horse 8", h1));
        QVERIFY(!PasswordHasher::verify("", h1));
        QVERIFY(!PasswordHasher::verify("x", "garbage"));
        QVERIFY(!PasswordHasher::verify("x", "pbkdf2_sha256$abc$00$00"));
        QVERIFY(!PasswordHasher::needsRehash(h1));
        QVERIFY(PasswordHasher::needsRehash("pbkdf2_sha256$1000$aa$bb"));
        QVERIFY(PasswordHasher::verify(QString::fromUtf8("pässwörd-日本語1"),
                                       PasswordHasher::hash(QString::fromUtf8("pässwörd-日本語1"))));
    }

    // --------------------------------------------------------- validation
    void validators()
    {
        QVERIFY(validate::username("ab").size());
        QVERIFY(validate::username("bad name").size());
        QVERIFY(validate::username("a;drop").size());
        QVERIFY(validate::username("jashan_k.07").isEmpty());
        QVERIFY(validate::email("nope").size());
        QVERIFY(validate::email("a@b").size());
        QVERIFY(validate::email("jash.an+fit@mail.example.com").isEmpty());
        QVERIFY(validate::password("short1").size());
        QVERIFY(validate::password("onlyletters").size());
        QVERIFY(validate::password("12345678").size());
        QVERIFY(validate::password("goodpass1").isEmpty());
        QVERIFY(validate::passwordStrength("goodpass1") < validate::passwordStrength("Str0ng!Passw0rd#"));
        QVERIFY(validate::birthDate(QDate::currentDate().addDays(1)).size());
        QVERIFY(validate::birthDate(QDate::currentDate().addYears(-5)).size());
        QVERIFY(validate::birthDate(QDate::currentDate().addYears(-30)).isEmpty());
        QVERIFY(validate::numberInRange("Height", 300, 80, 250, "cm").contains("between"));
        QVERIFY(validate::numberInRange("Height", 170, 80, 250, "cm").isEmpty());
    }

    // --------------------------------------------------------------- maths
    void maths()
    {
        QCOMPARE(qRound(math::bmi(70, 175) * 100), 2286);
        QCOMPARE(math::bmi(0, 175), 0.0);
        QCOMPARE(int(math::bmiClass(17.0)), int(math::BmiClass::Underweight));
        QCOMPARE(int(math::bmiClass(18.5)), int(math::BmiClass::Normal));
        QCOMPARE(int(math::bmiClass(24.99)), int(math::BmiClass::Normal));
        QCOMPARE(int(math::bmiClass(25.0)), int(math::BmiClass::Overweight));
        QCOMPARE(int(math::bmiClass(31.0)), int(math::BmiClass::Obese));
        const auto r = math::healthyWeightRange(180);
        QVERIFY(qAbs(r.first - 59.94) < 0.01 && qAbs(r.second - 80.68) < 0.01);

        QCOMPARE(qRound(math::bmr(Sex::Male, 80, 180, 30)), 1780);
        QCOMPARE(qRound(math::bmr(Sex::Female, 60, 165, 25)), 1345);

        const auto lose = math::caloriePlan(Sex::Male, 80, 180, 30, ActivityLevel::Moderate, Goal::Lose, 0.5);
        QCOMPARE(lose.tdee, qRound(1780 * 1.55));
        QVERIFY(lose.target < lose.tdee && lose.dailyAdjustment < -400);
        QVERIFY(!lose.limitedByFloor);
        const auto gain = math::caloriePlan(Sex::Male, 80, 180, 30, ActivityLevel::Moderate, Goal::Gain, 0.25);
        QVERIFY(gain.target > gain.tdee);
        const auto keep = math::caloriePlan(Sex::Male, 80, 180, 30, ActivityLevel::Moderate, Goal::Maintain, 0.5);
        QVERIFY(qAbs(keep.target - keep.tdee) <= 5);
        // Safety floor: a very aggressive deficit for a small, sedentary person must not go below the minimum.
        const auto floor = math::caloriePlan(Sex::Female, 48, 155, 40, ActivityLevel::Sedentary, Goal::Lose, 1.0);
        QCOMPARE(floor.target, 1200);
        QVERIFY(floor.limitedByFloor);
        // macros roughly add up to the target
        const int kcal = lose.proteinG * 4 + lose.carbsG * 4 + lose.fatG * 9;
        QVERIFY(qAbs(kcal - lose.target) < 30);

        QCOMPARE(math::recommendedWaterMl(70, ActivityLevel::Light), 2450);
        QCOMPARE(math::recommendedWaterMl(20, ActivityLevel::Light), 1500);   // lower clamp
        QCOMPARE(math::workoutCalories(8.0, 75, 30), 300);
        QCOMPARE(math::weeksToTarget(80, 70, 0.5), 20);
        QCOMPARE(math::weeksToTarget(80, 80, 0.5), 0);
        QCOMPARE(math::weeksToTarget(80, 70, 0), -1);
        QCOMPARE(dateutil::weekStart(QDate(2026, 11, 1)), QDate(2026, 10, 26));   // Sunday -> previous Monday
    }

    // ------------------------------------------------------ auth service
    void auth_registerAndLogin()
    {
        QVERIFY(!AuthService::registerUser("ab", "a@b.co", "Passw0rd!x", "Passw0rd!x").ok);
        QCOMPARE(AuthService::registerUser("ab", "a@b.co", "Passw0rd!x", "Passw0rd!x").field, QString("username"));
        QCOMPARE(AuthService::registerUser("valid_name", "bad", "Passw0rd!x", "Passw0rd!x").field, QString("email"));
        QCOMPARE(AuthService::registerUser("valid_name", "v@x.com", "weak", "weak").field, QString("password"));
        QCOMPARE(AuthService::registerUser("valid_name", "v@x.com", "Passw0rd!x", "different1").field, QString("confirm"));

        const AuthResult reg = AuthService::registerUser("Jashan", "Jashan@Example.com", "Passw0rd!x", "Passw0rd!x");
        QVERIFY2(reg.ok, qPrintable(reg.error));
        QVERIFY(reg.user.id > 0);
        QVERIFY(!reg.user.passwordHash.contains("Passw0rd"));

        // duplicates are case-insensitive
        QCOMPARE(AuthService::registerUser("jashan", "other@example.com", "Passw0rd!x", "Passw0rd!x").field, QString("username"));
        QCOMPARE(AuthService::registerUser("other", "JASHAN@example.com", "Passw0rd!x", "Passw0rd!x").field, QString("email"));

        QVERIFY(AuthService::login("Jashan", "Passw0rd!x").ok);
        QVERIFY(AuthService::login("jashan", "Passw0rd!x").ok);
        QVERIFY(AuthService::login("jashan@example.com", "Passw0rd!x").ok);
        QVERIFY(!AuthService::login("jashan", "wrong").ok);
        QVERIFY(!AuthService::login("ghost", "Passw0rd!x").ok);
        // same message for unknown user and wrong password
        QCOMPARE(AuthService::login("ghost", "x").error, AuthService::login("jashan", "x").error);
        // registration created an empty profile row
        QCOMPARE(ProfileRepository::get(reg.user.id).userId, reg.user.id);
    }
    void auth_lockout()
    {
        QVERIFY(makeUser("lockme") > 0);
        for (int i = 0; i < AuthService::kMaxAttempts - 1; ++i)
            QVERIFY(!AuthService::login("lockme", "nope").error.contains("Too many"));
        QVERIFY(AuthService::login("lockme", "nope").error.contains("Too many"));
        // even the right password is refused while locked
        QVERIFY(!AuthService::login("lockme", "Passw0rd!x").ok);
        AuthService::resetThrottle();
        QVERIFY(AuthService::login("lockme", "Passw0rd!x").ok);
    }
    void auth_changePasswordAndDelete()
    {
        const qint64 id = makeUser("pwuser");
        QVERIFY(!AuthService::changePassword(id, "wrongcurrent1", "NewPassw0rd", "NewPassw0rd").ok);
        QVERIFY(!AuthService::changePassword(id, "Passw0rd!x", "short", "short").ok);
        QVERIFY(!AuthService::changePassword(id, "Passw0rd!x", "NewPassw0rd", "Mismatch123").ok);
        QVERIFY(AuthService::changePassword(id, "Passw0rd!x", "NewPassw0rd", "NewPassw0rd").ok);
        QVERIFY(!AuthService::login("pwuser", "Passw0rd!x").ok);
        QVERIFY(AuthService::login("pwuser", "NewPassw0rd").ok);

        QVERIFY(!AuthService::deleteAccount(id, "wrong").ok);
        QVERIFY(UserRepository::findById(id).has_value());
        QVERIFY(AuthService::deleteAccount(id, "NewPassw0rd").ok);
        QVERIFY(!UserRepository::findById(id).has_value());
    }

    // ------------------------------------------------ profile + weight sync
    void profile_roundTrip()
    {
        const qint64 id = makeUser("prof");
        Profile p = ProfileRepository::get(id);
        p.fullName = "Jashan Kumar";
        p.sex = Sex::Male;
        p.birthDate = QDate(2007, 3, 14);
        p.heightCm = 178.5;
        p.weightKg = 72.4;
        p.activity = ActivityLevel::Active;
        p.goal = Goal::Gain;
        p.targetWeightKg = 78;
        p.calorieTarget = 2800;
        p.waterTargetMl = 3200;
        p.workoutsPerWeek = 5;
        QVERIFY(ProfileRepository::save(p));
        const Profile q = ProfileRepository::get(id);
        QCOMPARE(q.fullName, QString("Jashan Kumar"));
        QCOMPARE(int(q.sex), int(Sex::Male));
        QCOMPARE(q.birthDate, QDate(2007, 3, 14));
        QCOMPARE(q.heightCm, 178.5);
        QCOMPARE(int(q.goal), int(Goal::Gain));
        QCOMPARE(q.calorieTarget, 2800);
        QCOMPARE(q.workoutsPerWeek, 5);
        QVERIFY(q.hasBodyData());
        QCOMPARE(q.shownName("x"), QString("Jashan"));
    }
    void weight_upsertSyncsProfile()
    {
        const qint64 id = makeUser("weigher");
        QVERIFY(WeightRepository::upsert(id, QDate(2026, 10, 1), 80.0));
        QVERIFY(WeightRepository::upsert(id, QDate(2026, 10, 8), 79.2, "good week"));
        QCOMPARE(ProfileRepository::get(id).weightKg, 79.2);
        // same day replaces rather than duplicates
        QVERIFY(WeightRepository::upsert(id, QDate(2026, 10, 8), 79.0));
        QCOMPARE(WeightRepository::all(id).size(), 2);
        QCOMPARE(WeightRepository::latest(id)->kg, 79.0);
        QCOMPARE(WeightRepository::first(id)->kg, 80.0);
        // back-dated entry doesn't override the latest weight
        QVERIFY(WeightRepository::upsert(id, QDate(2026, 9, 1), 82.0));
        QCOMPARE(ProfileRepository::get(id).weightKg, 79.0);
        // deleting the latest reverts the profile to the previous one
        QVERIFY(WeightRepository::remove(id, WeightRepository::latest(id)->id));
        QCOMPARE(ProfileRepository::get(id).weightKg, 80.0);
        QCOMPARE(WeightRepository::range(id, QDate(2026, 9, 15), QDate(2026, 10, 31)).size(), 1);
        QVERIFY(!WeightRepository::remove(id, 99999));
    }

    // ------------------------------------------------------ water / meals
    void water_basics()
    {
        const qint64 id = makeUser("hydro");
        const QDate d(2026, 11, 1);
        QVERIFY(WaterRepository::add(id, d, 250));
        const auto second = WaterRepository::add(id, d, 500);
        QVERIFY(second);
        QVERIFY(WaterRepository::add(id, d.addDays(-1), 1000));
        QVERIFY(!WaterRepository::add(id, d, 0));
        QCOMPARE(WaterRepository::total(id, d), 750);
        QCOMPARE(WaterRepository::logs(id, d).size(), 2);
        QCOMPARE(WaterRepository::totals(id, d.addDays(-3), d).value(d.addDays(-1)), 1000);
        QVERIFY(WaterRepository::remove(id, *second));
        QCOMPARE(WaterRepository::total(id, d), 250);
    }
    void meals_crudAndCopy()
    {
        const qint64 id = makeUser("eater");
        const QDate d(2026, 11, 1);
        Meal m;
        m.userId = id; m.date = d; m.type = MealType::Lunch; m.name = "Dal + rice";
        m.servings = 1.5; m.calories = 640; m.protein = 25; m.carbs = 110; m.fat = 8; m.eaten = true;
        const auto mid = MealRepository::add(m);
        QVERIFY(mid);
        m.id = *mid; m.name = "Dal + roti"; m.calories = 600;
        QVERIFY(MealRepository::update(m));
        QCOMPARE(MealRepository::get(id, *mid)->name, QString("Dal + roti"));
        QVERIFY(MealRepository::setEaten(id, *mid, false));
        QCOMPARE(SummaryService::day(id, d).caloriesIn, 0);
        QCOMPARE(SummaryService::day(id, d).caloriesPlanned, 600);
        QVERIFY(MealRepository::setEaten(id, *mid, true));
        QCOMPARE(SummaryService::day(id, d).caloriesIn, 600);

        QCOMPARE(MealRepository::copyDay(id, d, d.addDays(1), true), 1);
        QCOMPARE(MealRepository::copyDay(id, d.addDays(5), d.addDays(6), true), 0);   // nothing to copy
        const auto copied = MealRepository::forDate(id, d.addDays(1));
        QCOMPARE(copied.size(), 1);
        QVERIFY(!copied[0].eaten);
        QVERIFY(MealRepository::remove(id, *mid));
        QVERIFY(!MealRepository::remove(id, *mid));
    }

    // ------------------------------------------------------------ workouts
    void workouts_lifecycle()
    {
        const qint64 id = makeUser("lifter");
        const QDate d(2026, 11, 1);
        Workout w;
        w.date = d; w.name = "Push day"; w.category = "Strength"; w.durationMin = 50; w.caloriesBurned = 300;
        w.exercises = { { 0, "Bench press", 4, 8, 40, false }, { 0, "Dips", 3, 12, 0, false }, { 0, "  ", 1, 1, 0, false } };
        const auto wid = WorkoutRepository::add(id, w);
        QVERIFY(wid);
        auto got = WorkoutRepository::get(id, *wid);
        QVERIFY(got);
        QCOMPARE(got->exercises.size(), 2);                       // blank-named exercise dropped
        QCOMPARE(got->exercises[0].name, QString("Bench press"));
        QVERIFY(!got->completed);
        QCOMPARE(SummaryService::day(id, d).workoutsPlanned, 1);
        QCOMPARE(SummaryService::day(id, d).workoutsDone, 0);

        QVERIFY(WorkoutRepository::setExerciseDone(id, got->exercises[0].id, true));
        QVERIFY(WorkoutRepository::get(id, *wid)->exercises[0].done);

        QVERIFY(WorkoutRepository::setCompleted(id, *wid, true, 320));
        got = WorkoutRepository::get(id, *wid);
        QVERIFY(got->completed);
        QCOMPARE(got->caloriesBurned, 320);
        QVERIFY(got->exercises[0].done && got->exercises[1].done);
        const DaySummary s = SummaryService::day(id, d);
        QCOMPARE(s.workoutsDone, 1);
        QCOMPARE(s.workoutMinutes, 50);
        QCOMPARE(s.caloriesBurned, 320);

        got->name = "Push day v2";
        got->exercises = { { 0, "OHP", 3, 10, 25, false } };
        QVERIFY(WorkoutRepository::update(id, *got));
        QCOMPARE(WorkoutRepository::get(id, *wid)->exercises.size(), 1);

        QVERIFY(WorkoutRepository::setCompleted(id, *wid, false));
        QCOMPARE(WorkoutRepository::get(id, *wid)->caloriesBurned, 320);   // -1 keeps the stored value
        QCOMPARE(SummaryService::day(id, d).workoutsDone, 0);

        QVERIFY(WorkoutRepository::remove(id, *wid));
        QCOMPARE(WorkoutRepository::forDate(id, d).size(), 0);
        // orphaned exercises are gone (cascade)
        DbQuery q("SELECT COUNT(*) FROM exercises");
        QVERIFY(q.exec() && q.next());
        QCOMPARE(q.toInt(0), 0);
    }

    // ----------------------------------------------- the isolation guarantee
    void users_cannotTouchEachOthersRecords()
    {
        const qint64 a = makeUser("alice");
        const qint64 b = makeUser("bobby");
        QVERIFY(a > 0 && b > 0 && a != b);
        const QDate d(2026, 11, 1);

        Meal m; m.userId = a; m.date = d; m.name = "Alice lunch"; m.calories = 500;
        const auto mealId = *MealRepository::add(m);
        const auto waterId = *WaterRepository::add(a, d, 300);
        QVERIFY(WeightRepository::upsert(a, d, 61.0));
        const auto weightId = WeightRepository::latest(a)->id;
        Workout w; w.date = d; w.name = "Alice run"; w.category = "Running"; w.durationMin = 30;
        w.exercises = { { 0, "Treadmill run", 1, 1, 0, false } };
        const auto workoutId = *WorkoutRepository::add(a, w);
        const auto exerciseId = WorkoutRepository::get(a, workoutId)->exercises[0].id;

        // Bob can't read ...
        QVERIFY(!MealRepository::get(b, mealId));
        QVERIFY(!WorkoutRepository::get(b, workoutId));
        QCOMPARE(MealRepository::forDate(b, d).size(), 0);
        QCOMPARE(WaterRepository::total(b, d), 0);
        QCOMPARE(WeightRepository::all(b).size(), 0);
        QCOMPARE(SummaryService::day(b, d).caloriesIn, 0);
        // ... modify ...
        Meal hijack = m; hijack.id = mealId; hijack.userId = b; hijack.name = "pwned";
        QVERIFY(!MealRepository::update(hijack));
        QVERIFY(!MealRepository::setEaten(b, mealId, false));
        QVERIFY(!WorkoutRepository::setCompleted(b, workoutId, true));
        QVERIFY(!WorkoutRepository::setExerciseDone(b, exerciseId, true));
        Workout wh = *WorkoutRepository::get(a, workoutId); wh.name = "pwned";
        QVERIFY(!WorkoutRepository::update(b, wh));
        // ... or delete.
        QVERIFY(!MealRepository::remove(b, mealId));
        QVERIFY(!WaterRepository::remove(b, waterId));
        QVERIFY(!WeightRepository::remove(b, weightId));
        QVERIFY(!WorkoutRepository::remove(b, workoutId));
        // Bob cannot copy Alice's day into his own either
        QCOMPARE(MealRepository::copyDay(b, d, d.addDays(1), true), 0);

        // Everything of Alice's is untouched.
        QCOMPARE(MealRepository::get(a, mealId)->name, QString("Alice lunch"));
        QVERIFY(WorkoutRepository::get(a, workoutId));
        QVERIFY(!WorkoutRepository::get(a, workoutId)->completed);
        QVERIFY(!WorkoutRepository::get(a, workoutId)->exercises[0].done);
        QCOMPARE(WaterRepository::total(a, d), 300);
        QCOMPARE(WeightRepository::all(a).size(), 1);

        // Settings and profiles are per user too.
        QVERIFY(SettingsRepository::set(a, "theme", "dark"));
        QCOMPARE(SettingsRepository::get(b, "theme", "light"), QString("light"));
        QCOMPARE(SettingsRepository::get(a, "theme", "light"), QString("dark"));
        QVERIFY(SettingsRepository::set(a, "theme", "light"));
        QCOMPARE(SettingsRepository::get(a, "theme"), QString("light"));

        // Deleting Alice's account removes only her rows.
        QVERIFY(WeightRepository::upsert(b, d, 90.0));
        QVERIFY(UserRepository::remove(a));
        for (const char *t : { "meals", "water_logs", "weight_entries", "workouts", "exercises", "profiles", "user_settings" }) {
            DbQuery q(QStringLiteral("SELECT COUNT(*) FROM %1").arg(QLatin1String(t)));
            QVERIFY(q.exec() && q.next());
            if (QLatin1String(t) == "weight_entries" || QLatin1String(t) == "profiles")
                QCOMPARE(q.toInt(0), 1);            // Bob's rows remain
            else
                QCOMPARE(q.toInt(0), 0);
        }
    }

    // ----------------------------------------------------------- summaries
    void summary_rangeAndStreak()
    {
        const qint64 id = makeUser("streaky");
        const QDate today(2026, 11, 1);
        QCOMPARE(SummaryService::streak(id, today), 0);
        for (int i = 1; i <= 3; ++i)                        // yesterday and two days before
            QVERIFY(WaterRepository::add(id, today.addDays(-i), 500));
        QCOMPARE(SummaryService::streak(id, today), 3);     // today still empty: streak kept
        QVERIFY(WaterRepository::add(id, today, 250));
        QCOMPARE(SummaryService::streak(id, today), 4);
        QVERIFY(WaterRepository::add(id, today.addDays(-5), 250));    // gap at -4 breaks the chain
        QCOMPARE(SummaryService::streak(id, today), 4);

        const auto r = SummaryService::range(id, today.addDays(-6), today);
        QCOMPARE(r.size(), 7);
        QCOMPARE(r.value(today.addDays(-6)).waterMl, 0);
        QCOMPARE(r.value(today.addDays(-5)).waterMl, 250);
        QVERIFY(SummaryService::activeDates(id, today.addDays(-6), today).contains(today));
        QVERIFY(!SummaryService::activeDates(id, today.addDays(-6), today).contains(today.addDays(-4)));
    }

    // -------------------------------------------------------- transactions
    void transaction_rollsBackWithoutCommit()
    {
        const qint64 id = makeUser("txuser");
        {
            DbTransaction tx;
            QVERIFY(tx.ok());
            QVERIFY(DbQuery("INSERT INTO water_logs (user_id, log_date, amount_ml, logged_at) VALUES (1,'2026-01-01',100,'x')").exec());
        }   // no commit
        DbQuery q("SELECT COUNT(*) FROM water_logs");
        QVERIFY(q.exec() && q.next());
        QCOMPARE(q.toInt(0), 0);
        {
            DbTransaction outer;
            {
                DbTransaction inner;     // nested - must not break the outer transaction
                QVERIFY(inner.ok() && inner.commit());
            }
            QVERIFY(outer.commit());
        }
        // a failing statement inside a transaction leaves nothing behind
        Workout w; w.date = QDate(2026, 11, 1); w.name = "Bad"; w.category = "x"; w.durationMin = 0;  // violates CHECK
        QVERIFY(!WorkoutRepository::add(id, w));
        DbQuery c("SELECT COUNT(*) FROM workouts");
        QVERIFY(c.exec() && c.next());
        QCOMPARE(c.toInt(0), 0);
        QVERIFY(!DatabaseManager::instance().lastError().isEmpty());
    }

    // --------------------------------------------------------- persistence
    void data_survivesRestart()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("fitnessbuddy.db");
        auto &db = DatabaseManager::instance();
        db.close();
        QVERIFY(db.open(path));

        const qint64 id = makeUser("persist");
        QVERIFY(WaterRepository::add(id, QDate(2026, 11, 1), 600));
        QVERIFY(WeightRepository::upsert(id, QDate(2026, 11, 1), 70.5));
        Meal m; m.userId = id; m.date = QDate(2026, 11, 1); m.name = "Oats"; m.calories = 300;
        QVERIFY(MealRepository::add(m));
        db.close();                                           // "quit the app"

        QVERIFY(db.open(path));                               // "start the app again"
        const auto user = UserRepository::findByLogin("persist");
        QVERIFY(user);
        QCOMPARE(user->id, id);
        QVERIFY(AuthService::login("persist", "Passw0rd!x").ok);
        QCOMPARE(WaterRepository::total(id, QDate(2026, 11, 1)), 600);
        QCOMPARE(WeightRepository::latest(id)->kg, 70.5);
        QCOMPARE(MealRepository::forDate(id, QDate(2026, 11, 1)).size(), 1);
        // re-opening an up-to-date file must not re-run the schema
        QCOMPARE(UserRepository::findById(id)->username, QString("persist"));
    }
    void database_openFailureIsReported()
    {
        auto &db = DatabaseManager::instance();
        db.close();
        QVERIFY(!db.open("/definitely/not/a/real/dir/x.db"));
        QVERIFY(!db.lastError().isEmpty());
        QVERIFY(!db.isOpen());
    }

    // ------------------------------------------------------------ services
    void events_areEmitted()
    {
        const qint64 id = makeUser("events");
        QSignalSpy spy(&AppEvents::instance(), &AppEvents::dataChanged);
        WaterRepository::add(id, QDate::currentDate(), 250);
        QCOMPARE(spy.count(), 1);
        QVERIFY(spy.last().at(0).toUInt() & Domain::Water);
        WeightRepository::upsert(id, QDate::currentDate(), 70);
        QVERIFY(spy.last().at(0).toUInt() & Domain::Weight);
        Meal m; m.userId = id; m.date = QDate::currentDate(); m.name = "x"; m.calories = 1;
        MealRepository::add(m);
        QVERIFY(spy.last().at(0).toUInt() & Domain::Meals);
        const int before = spy.count();
        MealRepository::remove(id + 100, 1);          // failed write: no event
        QCOMPARE(spy.count(), before);
    }
    void export_jsonAndCsv()
    {
        const qint64 id = makeUser("exporter");
        const QDate d(2026, 11, 1);
        WaterRepository::add(id, d, 250);
        WeightRepository::upsert(id, d, 70.5, "=cmd|' /C calc'!A0");
        Meal m; m.userId = id; m.date = d; m.name = "Rice, \"special\"\nbowl"; m.calories = 400;
        MealRepository::add(m);
        Workout w; w.date = d; w.name = "Run"; w.category = "Running"; w.durationMin = 20;
        w.exercises = { { 0, "Treadmill run", 1, 1, 0, false } };
        WorkoutRepository::add(id, w);

        QTemporaryDir dir;
        QString err;
        QVERIFY2(DataService::exportJson(id, dir.filePath("out.json"), &err), qPrintable(err));
        QFile f(dir.filePath("out.json"));
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray raw = f.readAll();
        QVERIFY(!raw.contains("pbkdf2"));                       // hash never leaves the database
        const QJsonObject o = QJsonDocument::fromJson(raw).object();
        QCOMPARE(o.value("water").toArray().size(), 1);
        QCOMPARE(o.value("meals").toArray().size(), 1);
        QCOMPARE(o.value("workouts").toArray().size(), 1);
        QCOMPARE(o.value("weight").toArray().size(), 1);

        QVERIFY2(DataService::exportCsv(id, dir.filePath("csv"), &err), qPrintable(err));
        QFile wcsv(dir.filePath("csv/weight.csv"));
        QVERIFY(wcsv.open(QIODevice::ReadOnly));
        const QString weightCsv = QString::fromUtf8(wcsv.readAll());
        QVERIFY(weightCsv.contains("'=cmd"));                    // formula neutralised
        QFile mcsv(dir.filePath("csv/meals.csv"));
        QVERIFY(mcsv.open(QIODevice::ReadOnly));
        QVERIFY(QString::fromUtf8(mcsv.readAll()).contains("\"Rice, \"\"special\"\""));

        QVERIFY(!DataService::exportJson(id, "/definitely/not/here/x.json", &err));
        QVERIFY(!err.isEmpty());
    }
    void clearRecords_keepsAccount()
    {
        const qint64 id = makeUser("wiper");
        const qint64 other = makeUser("bystander");
        const QDate d(2026, 11, 1);
        WaterRepository::add(id, d, 250);
        WaterRepository::add(other, d, 250);
        WeightRepository::upsert(id, d, 70);
        Workout w; w.date = d; w.name = "x"; w.category = "y"; w.durationMin = 5;
        w.exercises = { { 0, "e", 1, 1, 0, false } };
        WorkoutRepository::add(id, w);
        QVERIFY(DataService::clearRecords(id));
        QCOMPARE(WaterRepository::total(id, d), 0);
        QCOMPARE(WeightRepository::all(id).size(), 0);
        QCOMPARE(WorkoutRepository::forDate(id, d).size(), 0);
        QVERIFY(UserRepository::findById(id));
        QCOMPARE(WaterRepository::total(other, d), 250);          // other users untouched
    }
};

QTEST_GUILESS_MAIN(TestCore)
#include "tst_core.moc"
