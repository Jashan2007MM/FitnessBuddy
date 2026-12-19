#include "modules/history/HistoryPage.h"

#include "repo/MealRepository.h"
#include "repo/WaterRepository.h"
#include "repo/WorkoutRepository.h"
#include "services/SummaryService.h"
#include "ui/components/Card.h"
#include "ui/components/ListRow.h"
#include "ui/components/MonthCalendar.h"
#include "ui/components/ResponsiveGrid.h"
#include "ui/components/UiUtils.h"
#include "ui_HistoryPage.h"

#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>

using namespace fb;

HistoryPage::HistoryPage(QWidget *parent)
    : BasePage(Domain::Meals | Domain::Water | Domain::Workouts | Domain::Weight | Domain::Profile, parent),
      ui(new Ui::HistoryPage), m_date(QDate::currentDate())
{
    ui->setupUi(this);
    ui->mainGrid->adoptChildren();
    ui->calendar->setSelectedDate(m_date);
    ui->dayEmpty->setContent(Icon::Calendar, QStringLiteral("Nothing recorded"),
                             QStringLiteral("No meals, water, workouts or weight were logged on this day."));
    ui->dayEmpty->setCompact(true);

    connect(ui->calendar, &MonthCalendar::dateSelected, this, [this](const QDate &d) {
        m_date = d;
        showDay();
    });
    connect(ui->calendar, &MonthCalendar::monthChanged, this, [this] { loadMarkers(); });
    connect(ui->openDietButton, &QPushButton::clicked, this, [this] { emit navigateRequested(PageId::Diet, m_date); });
    connect(ui->openWorkoutsButton, &QPushButton::clicked, this, [this] { emit navigateRequested(PageId::Workouts, m_date); });
    connect(ui->openWaterButton, &QPushButton::clicked, this, [this] { emit navigateRequested(PageId::Water, m_date); });

    QTableWidget *t = ui->recentTable;
    t->setColumnCount(5);
    t->setHorizontalHeaderLabels({ QStringLiteral("Date"), QStringLiteral("Calories"), QStringLiteral("Water"),
                                   QStringLiteral("Workouts"), QStringLiteral("Weight") });
    t->verticalHeader()->hide();
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setShowGrid(false);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->verticalHeader()->setDefaultSectionSize(38);
    connect(t, &QTableWidget::cellClicked, this, [this](int row, int) {
        const QDate d = ui->recentTable->item(row, 0)->data(Qt::UserRole).toDate();
        if (d.isValid())
            setDate(d);
    });
    finishSetup();
}

HistoryPage::~HistoryPage()
{
    delete ui;
}

void HistoryPage::setDate(const QDate &date)
{
    m_date = date;
    ui->calendar->setSelectedDate(date, true);
    loadMarkers();
    showDay();
}

void HistoryPage::refresh()
{
    if (userId() == 0)
        return;
    loadMarkers();
    showDay();
    fillRecent();
}

void HistoryPage::loadMarkers()
{
    const QDate first = ui->calendar->month();
    const auto range = SummaryService::range(userId(), first.addDays(-7), first.addMonths(1).addDays(7));
    QMap<QDate, int> markers;
    for (const DaySummary &d : range) {
        int bits = 0;
        if (d.mealsEaten > 0)
            bits |= MonthCalendar::Meals;
        if (d.waterMl > 0)
            bits |= MonthCalendar::Water;
        if (d.workoutsPlanned > 0)
            bits |= MonthCalendar::Workout;
        if (d.weightKg)
            bits |= MonthCalendar::Weight;
        if (bits)
            markers.insert(d.date, bits);
    }
    ui->calendar->setMarkers(markers);
}

void HistoryPage::showDay()
{
    ui->dayTitle->setText(ui::dateLong(m_date));
    const DaySummary s = SummaryService::day(userId(), m_date);
    ui->calLabel->setText(ui::kcal(s.caloriesIn));
    ui->waterLabel->setText(ui::liters(s.waterMl));
    ui->workoutLabel->setText(s.workoutsPlanned > 0 ? QStringLiteral("%1 / %2 done").arg(s.workoutsDone).arg(s.workoutsPlanned) : QStringLiteral("-"));
    ui->weightLabel->setText(s.weightKg ? ui::kg(*s.weightKg) : QStringLiteral("-"));

    ui::clearLayout(ui->detailLayout);
    const QList<Meal> meals = MealRepository::forDate(userId(), m_date);
    const QList<Workout> workouts = WorkoutRepository::forDate(userId(), m_date);
    const QList<WaterLog> water = WaterRepository::logs(userId(), m_date);
    auto heading = [this](const QString &text) {
        auto *l = new QLabel(text, ui->detailBox);
        l->setProperty("role", "caption");
        ui->detailLayout->addWidget(l);
    };
    if (!meals.isEmpty()) {
        heading(QStringLiteral("MEALS"));
        for (const Meal &m : meals) {
            auto *row = new ListRow(ui->detailBox);
            row->setContent(m.eaten ? Icon::Utensils : Icon::Clock, m.eaten ? Role::Calories : Role::Muted, m.name,
                            QStringLiteral("%1%2").arg(label(m.type), m.eaten ? QString() : QStringLiteral(" - planned")), ui::kcal(m.calories));
            ui->detailLayout->addWidget(row);
        }
    }
    if (!water.isEmpty()) {
        heading(QStringLiteral("WATER"));
        auto *row = new ListRow(ui->detailBox);
        row->setContent(Icon::Droplet, Role::Water, QStringLiteral("%1 in %2 drink%3").arg(ui::ml(s.waterMl)).arg(water.size()).arg(water.size() == 1 ? QString() : QStringLiteral("s")),
                        QString(), QString());
        ui->detailLayout->addWidget(row);
    }
    if (!workouts.isEmpty()) {
        heading(QStringLiteral("WORKOUTS"));
        for (const Workout &w : workouts) {
            auto *row = new ListRow(ui->detailBox);
            row->setContent(w.completed ? Icon::Check : Icon::Dumbbell, w.completed ? Role::Success : Role::Workout, w.name,
                            QStringLiteral("%1 - %2 min").arg(w.category).arg(w.durationMin),
                            w.completed ? ui::kcal(w.caloriesBurned) : QStringLiteral("Planned"));
            ui->detailLayout->addWidget(row);
        }
    }
    if (s.weightKg) {
        heading(QStringLiteral("WEIGHT"));
        auto *row = new ListRow(ui->detailBox);
        row->setContent(Icon::Scale, Role::Accent, QStringLiteral("Weigh-in"), QString(), ui::kg(*s.weightKg));
        ui->detailLayout->addWidget(row);
    }
    const bool any = !meals.isEmpty() || !water.isEmpty() || !workouts.isEmpty() || s.weightKg.has_value();
    ui->dayEmpty->setVisible(!any);
    ui->detailBox->setVisible(any);
}

void HistoryPage::fillRecent()
{
    const QDate today = QDate::currentDate();
    const auto range = SummaryService::range(userId(), today.addDays(-13), today);
    QTableWidget *t = ui->recentTable;
    t->setRowCount(0);
    for (auto it = range.cend(); it != range.cbegin();) {
        --it;
        const DaySummary &d = it.value();
        const int row = t->rowCount();
        t->insertRow(row);
        auto *dateItem = new QTableWidgetItem(ui::dayLabel(d.date));
        dateItem->setData(Qt::UserRole, d.date);
        t->setItem(row, 0, dateItem);
        t->setItem(row, 1, new QTableWidgetItem(d.caloriesIn > 0 ? ui::kcal(d.caloriesIn) : QStringLiteral("-")));
        t->setItem(row, 2, new QTableWidgetItem(d.waterMl > 0 ? ui::liters(d.waterMl) : QStringLiteral("-")));
        t->setItem(row, 3, new QTableWidgetItem(d.workoutsPlanned > 0 ? QStringLiteral("%1 / %2").arg(d.workoutsDone).arg(d.workoutsPlanned) : QStringLiteral("-")));
        t->setItem(row, 4, new QTableWidgetItem(d.weightKg ? ui::kg(*d.weightKg) : QStringLiteral("-")));
    }
}
