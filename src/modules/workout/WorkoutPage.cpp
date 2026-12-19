#include "modules/workout/WorkoutPage.h"

#include "core/Catalogs.h"
#include "core/DateUtil.h"
#include "core/FitnessMath.h"
#include "modules/workout/WorkoutDialog.h"
#include "repo/ProfileRepository.h"
#include "repo/WorkoutRepository.h"
#include "services/SummaryService.h"
#include "ui/components/BarChart.h"
#include "ui/components/Card.h"
#include "ui/components/DateNavigator.h"
#include "ui/components/MonthCalendar.h"
#include "ui/components/ResponsiveGrid.h"
#include "ui/components/TableCells.h"
#include "ui/components/UiUtils.h"
#include "ui_WorkoutPage.h"

#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QTableWidget>

using namespace fb;

WorkoutPage::WorkoutPage(QWidget *parent)
    : BasePage(Domain::Workouts | Domain::Profile, parent), ui(new Ui::WorkoutPage), m_date(QDate::currentDate())
{
    ui->setupUi(this);
    ui->topGrid->adoptChildren();
    ui->topGrid->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    ui->listGrid->adoptChildren();
    ui->weekBar->setTextVisible(false);
    ui->weekBar->setRange(0, 100);
    QTableWidget *wt = ui->workoutTable;
    wt->setColumnCount(7);
    wt->setHorizontalHeaderLabels({ QStringLiteral("Done"), QStringLiteral("Workout"), QStringLiteral("Category"),
                                    QStringLiteral("Duration"), QStringLiteral("Calories"), QStringLiteral("Exercises"),
                                    QStringLiteral("Actions") });
    QTableWidget *et = ui->exerciseTable;
    et->setColumnCount(5);
    et->setHorizontalHeaderLabels({ QStringLiteral("Done"), QStringLiteral("Exercise"), QStringLiteral("Sets"),
                                    QStringLiteral("Reps"), QStringLiteral("Weight") });
    for (QTableWidget *t : { wt, et }) {
        t->verticalHeader()->hide();
        t->setEditTriggers(QAbstractItemView::NoEditTriggers);
        t->setAlternatingRowColors(true);
        t->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
        t->verticalHeader()->setDefaultSectionSize(36);
        t->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        t->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    }
    wt->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Fixed);
    wt->setColumnWidth(6, 175);
    wt->setSelectionBehavior(QAbstractItemView::SelectRows);
    wt->setSelectionMode(QAbstractItemView::SingleSelection);
    et->setSelectionMode(QAbstractItemView::NoSelection);
    connect(wt, &QTableWidget::itemSelectionChanged, this, [this] { showExercises(); });
    ui->weekChart->setRole(Role::Workout);
    ui->weekChart->setUnit(QStringLiteral(" min"), 0);
    ui->listEmpty->setContent(Icon::Dumbbell, QStringLiteral("No workouts on this day"),
                              QStringLiteral("Plan a session or start from a ready-made template."), QStringLiteral("Plan a workout"));
    connect(ui->listEmpty, &EmptyState::actionTriggered, this, [this] { addWorkout(); });

    ui->dateNav->setDate(m_date);
    ui->dateNav->setMarkerProvider([this](const QDate &first) {
        QMap<QDate, int> markers;
        const auto range = SummaryService::range(userId(), first, first.addMonths(1).addDays(-1));
        for (const DaySummary &d : range)
            if (d.workoutsPlanned > 0)
                markers.insert(d.date, MonthCalendar::Workout);
        return markers;
    });
    connect(ui->dateNav, &DateNavigator::dateChanged, this, [this](const QDate &d) {
        m_date = d;
        refresh();
    });
    connect(ui->addWorkoutButton, &QPushButton::clicked, this, [this] { addWorkout(); });
    connect(ui->templateButton, &QPushButton::clicked, this, [this] {
        QMenu menu(this);
        const auto &templates = catalog::workoutTemplates();
        for (int i = 0; i < templates.size(); ++i) {
            QAction *a = menu.addAction(QStringLiteral("%1  -  %2 min").arg(templates[i].name).arg(templates[i].durationMin));
            a->setData(i);
        }
        if (QAction *chosen = menu.exec(ui->templateButton->mapToGlobal(QPoint(0, ui->templateButton->height() + 4))))
            addWorkout(chosen->data().toInt());
    });
    finishSetup();
}

WorkoutPage::~WorkoutPage()
{
    delete ui;
}

void WorkoutPage::setDate(const QDate &date)
{
    m_date = date;
    ui->dateNav->setDate(date);
    refresh();
}

double WorkoutPage::bodyWeight() const
{
    return ProfileRepository::get(userId()).weightKg;
}

void WorkoutPage::refresh()
{
    if (userId() == 0)
        return;
    ui->listTitle->setText(QStringLiteral("Workouts - %1").arg(ui::dayLabel(m_date)));
    const QList<Workout> list = WorkoutRepository::forDate(userId(), m_date);
    ui->listEmpty->setVisible(list.isEmpty());
    ui->workoutTable->setVisible(!list.isEmpty());
    QTableWidget *t = ui->workoutTable;
    const qint64 keep = m_selectedId;
    t->blockSignals(true);
    t->setRowCount(0);
    int selectRow = -1;
    for (const Workout &w : list) {
        const int row = t->rowCount();
        t->insertRow(row);
        const qint64 id = w.id;
        int done = 0;
        for (const Exercise &e : w.exercises)
            done += e.done ? 1 : 0;
        tablecells::setCheckCell(t, row, 0, w.completed, QStringLiteral("Tick when the workout is completed"),
                                 [this, id](bool on) { toggleCompleted(id, on); });
        const Qt::Alignment right = Qt::AlignRight | Qt::AlignVCenter;
        auto *nameItem = tablecells::textItem(w.name);
        nameItem->setData(Qt::UserRole, id);
        t->setItem(row, 1, nameItem);
        t->setItem(row, 2, tablecells::textItem(w.category));
        t->setItem(row, 3, tablecells::textItem(QStringLiteral("%1 min").arg(w.durationMin), right));
        t->setItem(row, 4, tablecells::textItem(ui::kcal(w.caloriesBurned), right));
        t->setItem(row, 5, tablecells::textItem(w.exercises.isEmpty() ? QStringLiteral("-") : QStringLiteral("%1 / %2").arg(done).arg(w.exercises.size()), right));
        tablecells::setButtonsCell(t, row, 6, [this, id] { editWorkout(id); }, [this, id] { deleteWorkout(id); });
        if (id == keep || (selectRow < 0 && keep == 0))
            selectRow = row;
    }
    if (selectRow >= 0)
        t->selectRow(selectRow);
    t->blockSignals(false);
    showExercises();
    updateWeek();
}

// Fills the exercise table for the workout selected in the list above it.
void WorkoutPage::showExercises()
{
    QTableWidget *wt = ui->workoutTable;
    QTableWidget *et = ui->exerciseTable;
    et->setRowCount(0);
    const auto rows = wt->selectionModel() ? wt->selectionModel()->selectedRows() : QModelIndexList();
    if (rows.isEmpty()) {
        m_selectedId = 0;
        ui->exerciseTitle->setText(QStringLiteral("Exercises"));
        ui->exerciseHint->setText(QStringLiteral("Select a workout above to see its exercises."));
        ui->exerciseHint->setVisible(true);
        et->setVisible(false);
        return;
    }
    m_selectedId = wt->item(rows.first().row(), 1)->data(Qt::UserRole).toLongLong();
    const auto w = WorkoutRepository::get(userId(), m_selectedId);
    if (!w)
        return;
    ui->exerciseTitle->setText(QStringLiteral("Exercises - %1").arg(w->name));
    const bool none = w->exercises.isEmpty();
    ui->exerciseHint->setText(none ? QStringLiteral("This workout has no exercises. Use Edit to add some.") : w->notes);
    ui->exerciseHint->setVisible(none || !w->notes.isEmpty());
    et->setVisible(!none);
    for (const Exercise &e : w->exercises) {
        const int row = et->rowCount();
        et->insertRow(row);
        const qint64 id = e.id;
        tablecells::setCheckCell(et, row, 0, e.done, QStringLiteral("Tick when finished"), [this, id](bool on) {
            if (!WorkoutRepository::setExerciseDone(userId(), id, on))
                reportDbError(QStringLiteral("Could not update the exercise"));
        });
        const Qt::Alignment right = Qt::AlignRight | Qt::AlignVCenter;
        et->setItem(row, 1, tablecells::textItem(e.name));
        et->setItem(row, 2, tablecells::textItem(QString::number(e.sets), right));
        et->setItem(row, 3, tablecells::textItem(QString::number(e.reps), right));
        et->setItem(row, 4, tablecells::textItem(e.weightKg > 0 ? QStringLiteral("%1 kg").arg(ui::num(e.weightKg, 1)) : QStringLiteral("-"), right));
    }
}

void WorkoutPage::updateWeek()
{
    const QDate ws = dateutil::weekStart(m_date);
    const auto week = SummaryService::range(userId(), ws, ws.addDays(6));
    const Profile p = ProfileRepository::get(userId());
    int done = 0, planned = 0, minutes = 0, burned = 0;
    QList<BarItem> bars;
    for (const DaySummary &d : week) {
        done += d.workoutsDone;
        planned += d.workoutsPlanned;
        minutes += d.workoutMinutes;
        burned += d.caloriesBurned;
        bars.append({ d.date.toString(QStringLiteral("ddd")), static_cast<double>(d.workoutMinutes), ui::dayLabel(d.date), d.date == m_date });
    }
    const int goal = qMax(1, qMax(p.workoutsPerWeek, planned));
    ui->weekBar->setValue(qBound(0, qRound(100.0 * done / goal), 100));
    ui->weekDoneLabel->setText(QStringLiteral("%1 of %2 workouts completed").arg(done).arg(goal));
    ui->minutesLabel->setText(QStringLiteral("%1 min").arg(minutes));
    ui->burnedLabel->setText(ui::kcal(burned));
    const int streak = SummaryService::streak(userId());
    ui->streakLabel->setText(streak > 0 ? QStringLiteral("%1 day streak").arg(streak) : QStringLiteral("No streak yet"));
    ui->weekChart->setBars(bars);
}

void WorkoutPage::addWorkout(int templateIndex)
{
    WorkoutDialog dlg(m_date, bodyWeight(), nullptr, templateIndex, window());
    if (dlg.exec() != QDialog::Accepted)
        return;
    const Workout w = dlg.workout();
    if (!WorkoutRepository::add(userId(), w)) {
        reportDbError(QStringLiteral("Could not save the workout"));
        return;
    }
    if (w.date != m_date)
        ui->dateNav->setDate(m_date = w.date);
    refresh();
    toast(QStringLiteral("\"%1\" scheduled for %2").arg(w.name, ui::dayLabel(w.date)));
}

void WorkoutPage::editWorkout(qint64 id)
{
    const auto existing = WorkoutRepository::get(userId(), id);
    if (!existing)
        return;
    WorkoutDialog dlg(m_date, bodyWeight(), &*existing, -1, window());
    if (dlg.exec() != QDialog::Accepted)
        return;
    Workout w = dlg.workout();
    w.id = id;
    w.completed = existing->completed;
    if (!WorkoutRepository::update(userId(), w)) {
        reportDbError(QStringLiteral("Could not update the workout"));
        return;
    }
    if (w.date != m_date)
        ui->dateNav->setDate(m_date = w.date);
    refresh();
    toast(QStringLiteral("Workout updated"));
}

void WorkoutPage::deleteWorkout(qint64 id)
{
    const auto w = WorkoutRepository::get(userId(), id);
    if (!w)
        return;
    if (QMessageBox::question(window(), QStringLiteral("Delete workout"),
                              QStringLiteral("Delete \"%1\" and its exercises?").arg(w->name),
                              QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes)
        return;
    if (!WorkoutRepository::remove(userId(), id)) {
        reportDbError(QStringLiteral("Could not delete the workout"));
        return;
    }
    toast(QStringLiteral("Workout deleted"));
}

void WorkoutPage::toggleCompleted(qint64 id, bool completed)
{
    const auto w = WorkoutRepository::get(userId(), id);
    if (!w)
        return;
    int burned = w->caloriesBurned;
    if (completed && burned <= 0)
        burned = math::workoutCalories(catalog::metForCategory(w->category), bodyWeight() > 0 ? bodyWeight() : 70.0, w->durationMin);
    if (!WorkoutRepository::setCompleted(userId(), id, completed, completed ? burned : -1)) {
        reportDbError(QStringLiteral("Could not update the workout"));
        return;
    }
    if (completed)
        toast(QStringLiteral("Nice work! %1 burned").arg(ui::kcal(burned)));
}
