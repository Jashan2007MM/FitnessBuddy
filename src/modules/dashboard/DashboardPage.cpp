#include "modules/dashboard/DashboardPage.h"

#include "core/DateUtil.h"
#include "core/FitnessMath.h"
#include "core/SessionManager.h"
#include "repo/ProfileRepository.h"
#include "repo/WaterRepository.h"
#include "repo/WeightRepository.h"
#include "services/SummaryService.h"
#include "ui/components/Card.h"
#include "ui/components/LineChart.h"
#include "ui/components/ResponsiveGrid.h"
#include "ui/components/UiUtils.h"
#include "ui_DashboardPage.h"

#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>

using namespace fb;

DashboardPage::DashboardPage(QWidget *parent)
    : BasePage(Domain::Profile | Domain::Weight | Domain::Water | Domain::Meals | Domain::Workouts, parent),
      ui(new Ui::DashboardPage)
{
    ui->setupUi(this);
    ui->statsGrid->adoptChildren();
    ui->statsGrid->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    ui->chartsGrid->adoptChildren();

    ui->weightCard->setTitle(QStringLiteral("Current Weight"));
    ui->weightCard->setIcon(Icon::Scale, Role::Accent);
    ui->bmiCard->setTitle(QStringLiteral("BMI"));
    ui->bmiCard->setIcon(Icon::Activity, Role::Accent);
    ui->caloriesCard->setTitle(QStringLiteral("Daily Calories"));
    ui->caloriesCard->setIcon(Icon::Flame, Role::Calories);
    ui->waterCard->setTitle(QStringLiteral("Water Intake"));
    ui->waterCard->setIcon(Icon::Droplet, Role::Water);

    ui->weightChart->setUnit(QStringLiteral(" kg"), 1);
    ui->weightChart->setEmptyMessage(QStringLiteral("Log your weight on the Progress page to see the chart"));

    QTableWidget *t = ui->recentTable;
    t->setColumnCount(5);
    t->setHorizontalHeaderLabels({ QStringLiteral("Date"), QStringLiteral("Calories"), QStringLiteral("Water"),
                                   QStringLiteral("Workouts"), QStringLiteral("Weight") });
    t->verticalHeader()->hide();
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionMode(QAbstractItemView::NoSelection);
    t->setAlternatingRowColors(true);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->verticalHeader()->setDefaultSectionSize(30);

    connect(ui->quickWater, &QPushButton::clicked, this, [this] {
        if (WaterRepository::add(userId(), QDate::currentDate(), 250))
            toast(QStringLiteral("Added 250 ml of water"));
        else
            reportDbError(QStringLiteral("Could not log water"));
    });
    auto go = [this](PageId id) { emit navigateRequested(id, QDate::currentDate()); };
    connect(ui->quickMeal, &QPushButton::clicked, this, [go] { go(PageId::Diet); });
    connect(ui->quickWeight, &QPushButton::clicked, this, [go] { go(PageId::Progress); });
    connect(ui->setupButton, &QPushButton::clicked, this, [go] { go(PageId::Profile); });
    finishSetup();
}

DashboardPage::~DashboardPage()
{
    delete ui;
}

void DashboardPage::refresh()
{
    if (userId() == 0)
        return;
    const QDate today = QDate::currentDate();
    const Profile p = ProfileRepository::get(userId());
    const QString name = p.shownName(SessionManager::instance().username());

    ui->greetingLabel->setText(QStringLiteral("Welcome back, %1").arg(name));
    ui->dateLabel->setText(ui::dateLong(today));
    const int streak = SummaryService::streak(userId(), today);
    ui->streakLabel->setText(streak > 0 ? QStringLiteral("%1 day streak").arg(streak) : QStringLiteral("No streak yet"));
    ui->setupCard->setVisible(!p.hasBodyData());

    const DaySummary day = SummaryService::day(userId(), today);
    const math::CaloriePlan plan = math::caloriePlan(p);
    const int calTarget = p.calorieTarget > 0 ? p.calorieTarget : plan.target;
    const int waterGoal = p.waterTargetMl > 0 ? p.waterTargetMl : 2500;

    // --- current weight
    const auto latest = WeightRepository::latest(userId());
    const double current = latest ? latest->kg : p.weightKg;
    ui->weightCard->setValue(current > 0 ? ui::kg(current) : QStringLiteral("-"));
    if (current > 0 && p.targetWeightKg > 0) {
        const double diff = current - p.targetWeightKg;
        ui->weightCard->setSubtitle(qAbs(diff) < 0.05 ? QStringLiteral("Target reached")
                                                       : QStringLiteral("%1 %2 your target (%3)")
                                                             .arg(ui::kg(qAbs(diff)), diff > 0 ? QStringLiteral("above") : QStringLiteral("below"),
                                                                  ui::kg(p.targetWeightKg)));
    } else {
        ui->weightCard->setSubtitle(current > 0 ? QStringLiteral("Set a target in your profile") : QStringLiteral("Add your weight in Progress"));
    }
    ui->weightCard->setProgress(-1);

    // --- BMI
    const double bmi = math::bmi(current, p.heightCm);
    if (bmi > 0) {
        const math::BmiClass cls = math::bmiClass(bmi);
        ui->bmiCard->setValue(ui::num(bmi, 1));
        ui->bmiCard->setSubtitle(math::bmiLabel(cls));
        ui->bmiCard->setBadge(QString());
    } else {
        ui->bmiCard->setValue(QStringLiteral("-"));
        ui->bmiCard->setSubtitle(QStringLiteral("Needs height and weight"));
    }
    ui->bmiCard->setProgress(-1);

    // --- calories
    ui->caloriesCard->setValue(ui::kcal(day.caloriesIn));
    const int remaining = calTarget - day.caloriesIn;
    if (calTarget > 0) {
        ui->caloriesCard->setSubtitle(remaining >= 0 ? QStringLiteral("%1 left of %2").arg(ui::kcal(remaining), ui::kcal(calTarget))
                                                     : QStringLiteral("%1 over your %2 target").arg(ui::kcal(-remaining), ui::kcal(calTarget)));
        ui->caloriesCard->setProgress(static_cast<double>(day.caloriesIn) / calTarget,
                                      day.caloriesIn > calTarget ? QStringLiteral("bad") : QStringLiteral("calories"));
    } else {
        ui->caloriesCard->setSubtitle(QStringLiteral("Set up your profile to get a target"));
        ui->caloriesCard->setProgress(-1);
    }

    // --- water
    ui->waterCard->setValue(ui::liters(day.waterMl));
    ui->waterCard->setSubtitle(QStringLiteral("Goal %1 (%2%)").arg(ui::liters(waterGoal)).arg(qRound(100.0 * day.waterMl / waterGoal)));
    ui->waterCard->setProgress(static_cast<double>(day.waterMl) / waterGoal, QStringLiteral("water"));

    fillWeightChart(today, p.targetWeightKg);
    fillRecent(today);
}

// Weekly average weight for the last 8 weeks; with fewer than two weeks of data the daily entries are shown instead.
void DashboardPage::fillWeightChart(const QDate &today, double targetKg)
{
    QList<ChartPoint> pts;
    const QDate firstWeek = dateutil::weekStart(today).addDays(-7 * 7);
    const QList<WeightEntry> entries = WeightRepository::range(userId(), firstWeek, today);
    for (QDate ws = firstWeek; ws <= today; ws = ws.addDays(7)) {
        double sum = 0;
        int n = 0;
        for (const WeightEntry &e : entries)
            if (e.date >= ws && e.date <= ws.addDays(6)) {
                sum += e.kg;
                ++n;
            }
        if (n > 0)
            pts.append({ ws, sum / n });
    }
    QString caption = QStringLiteral("Average per week");
    if (pts.size() < 2) {
        pts.clear();
        for (const WeightEntry &e : WeightRepository::range(userId(), today.addDays(-29), today))
            pts.append({ e.date, e.kg });
        caption = QStringLiteral("Last 30 days");
    }
    ui->weightChart->setPoints(pts);
    if (targetKg > 0)
        ui->weightChart->setReference(targetKg, QStringLiteral("Target"));
    else
        ui->weightChart->clearReference();
    if (pts.size() >= 2) {
        const double delta = pts.last().value - pts.first().value;
        ui->weightDeltaLabel->setText(QStringLiteral("%1 - %2%3 kg").arg(caption, delta > 0 ? QStringLiteral("+") : QString(), ui::num(delta, 1)));
    } else {
        ui->weightDeltaLabel->setText(caption);
    }
}

void DashboardPage::fillRecent(const QDate &today)
{
    const auto range = SummaryService::range(userId(), today.addDays(-6), today);
    QTableWidget *t = ui->recentTable;
    t->setRowCount(0);
    for (auto it = range.cend(); it != range.cbegin();) {
        --it;
        const DaySummary &d = it.value();
        const int row = t->rowCount();
        t->insertRow(row);
        t->setItem(row, 0, new QTableWidgetItem(ui::dayLabel(d.date)));
        t->setItem(row, 1, new QTableWidgetItem(d.caloriesIn > 0 ? ui::kcal(d.caloriesIn) : QStringLiteral("-")));
        t->setItem(row, 2, new QTableWidgetItem(d.waterMl > 0 ? ui::liters(d.waterMl) : QStringLiteral("-")));
        t->setItem(row, 3, new QTableWidgetItem(d.workoutsPlanned > 0 ? QStringLiteral("%1 / %2 done").arg(d.workoutsDone).arg(d.workoutsPlanned) : QStringLiteral("-")));
        t->setItem(row, 4, new QTableWidgetItem(d.weightKg ? ui::kg(*d.weightKg) : QStringLiteral("-")));
    }
}
