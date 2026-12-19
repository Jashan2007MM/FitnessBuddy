#include "modules/diet/DietPage.h"

#include "core/FitnessMath.h"
#include "modules/diet/MealDialog.h"
#include "repo/MealRepository.h"
#include "repo/ProfileRepository.h"
#include "services/SummaryService.h"
#include "ui/components/Card.h"
#include "ui/components/DateNavigator.h"
#include "ui/components/MonthCalendar.h"
#include "ui/components/ResponsiveGrid.h"
#include "ui/components/TableCells.h"
#include "ui/components/UiUtils.h"
#include "ui_DietPage.h"

#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QTableWidget>

using namespace fb;

namespace {
void setBar(QProgressBar *bar, double have, double target, const QString &state)
{
    bar->setRange(0, 100);
    bar->setTextVisible(false);
    const double frac = target > 0 ? have / target : 0;
    bar->setValue(qBound(0, qRound(frac * 100), 100));
    ui::setProp(bar, "state", frac > 1.0 ? QStringLiteral("bad") : state);
}
}

DietPage::DietPage(QWidget *parent)
    : BasePage(Domain::Meals | Domain::Profile, parent), ui(new Ui::DietPage), m_date(QDate::currentDate())
{
    ui->setupUi(this);
    ui->summaryCard->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    QTableWidget *t = ui->mealTable;
    t->setColumnCount(9);
    t->setHorizontalHeaderLabels({ QStringLiteral("Eaten"), QStringLiteral("Meal"), QStringLiteral("Food"),
                                   QStringLiteral("Servings"), QStringLiteral("Calories"), QStringLiteral("Protein"),
                                   QStringLiteral("Carbs"), QStringLiteral("Fat"), QStringLiteral("Actions") });
    t->verticalHeader()->hide();
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionMode(QAbstractItemView::NoSelection);
    t->setAlternatingRowColors(true);
    t->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);   // scroll sideways instead of widening the window
    t->verticalHeader()->setDefaultSectionSize(36);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    t->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    t->horizontalHeader()->setSectionResizeMode(8, QHeaderView::Fixed);
    t->setColumnWidth(8, 175);
    ui->mealsEmpty->setContent(Icon::Utensils, QStringLiteral("No food logged for this day"),
                               QStringLiteral("Add what you plan to eat or have eaten."), QStringLiteral("Add food"));
    connect(ui->mealsEmpty, &EmptyState::actionTriggered, this, [this] { addMeal(MealType::Breakfast); });

    ui->dateNav->setDate(m_date);
    ui->dateNav->setMarkerProvider([this](const QDate &first) {
        QMap<QDate, int> markers;
        for (const QDate &d : SummaryService::activeDates(userId(), first, first.addMonths(1).addDays(-1)))
            markers.insert(d, MonthCalendar::Meals);
        return markers;
    });
    connect(ui->dateNav, &DateNavigator::dateChanged, this, [this](const QDate &d) {
        m_date = d;
        refresh();
    });
    connect(ui->addMealButton, &QPushButton::clicked, this, [this] { addMeal(MealType::Breakfast); });
    connect(ui->copyPrevButton, &QPushButton::clicked, this, &DietPage::copyPrevious);
    finishSetup();
}

DietPage::~DietPage()
{
    delete ui;
}

void DietPage::setDate(const QDate &date)
{
    m_date = date;
    ui->dateNav->setDate(date);
    refresh();
}

void DietPage::refresh()
{
    if (userId() == 0)
        return;
    const Profile p = ProfileRepository::get(userId());
    const math::CaloriePlan plan = math::caloriePlan(p);
    const int target = p.calorieTarget > 0 ? p.calorieTarget : plan.target;

    const QList<Meal> meals = MealRepository::forDate(userId(), m_date);
    int eaten = 0, planned = 0;
    double prot = 0, carb = 0, fat = 0;
    for (const Meal &m : meals) {
        if (m.eaten) {
            eaten += m.calories;
            prot += m.protein;
            carb += m.carbs;
            fat += m.fat;
        } else {
            planned += m.calories;
        }
    }

    ui->eatenValue->setText(ui::num(eaten));
    ui->eatenCaption->setText(target > 0 ? QStringLiteral("of %1 kcal eaten").arg(ui::num(target)) : QStringLiteral("kcal eaten"));
    setBar(ui->calorieBar, eaten, target, QStringLiteral("calories"));
    if (target > 0) {
        const int left = target - eaten;
        ui->remainingLabel->setText(left >= 0 ? QStringLiteral("%1 remaining").arg(ui::kcal(left))
                                              : QStringLiteral("%1 over target").arg(ui::kcal(-left)));
        ui::setTone(ui->remainingLabel, left >= 0 ? QStringLiteral("success") : QStringLiteral("danger"));
    } else {
        ui->remainingLabel->setText(QStringLiteral("Set up your profile for a target"));
    }
    ui->plannedLabel->setText(planned > 0 ? QStringLiteral("+ %1 planned, not yet eaten").arg(ui::kcal(planned)) : QString());
    ui->plannedLabel->setVisible(planned > 0);

    // macro targets follow the calorie target
    const double scale = (plan.target > 0 && target > 0) ? static_cast<double>(target) / plan.target : 1.0;
    const double pT = plan.proteinG * scale, cT = plan.carbsG * scale, fT = plan.fatG * scale;
    setBar(ui->proteinBar, prot, pT, QStringLiteral("protein"));
    setBar(ui->carbsBar, carb, cT, QStringLiteral("carbs"));
    setBar(ui->fatBar, fat, fT, QStringLiteral("fat"));
    ui->proteinLabel->setText(QStringLiteral("%1 / %2 g").arg(ui::num(prot), ui::num(pT)));
    ui->carbsLabel->setText(QStringLiteral("%1 / %2 g").arg(ui::num(carb), ui::num(cT)));
    ui->fatLabel->setText(QStringLiteral("%1 / %2 g").arg(ui::num(fat), ui::num(fT)));

    QTableWidget *t = ui->mealTable;
    t->setRowCount(0);
    for (const Meal &m : meals) {
        const int row = t->rowCount();
        t->insertRow(row);
        const qint64 id = m.id;
        tablecells::setCheckCell(t, row, 0, m.eaten, QStringLiteral("Tick when eaten; untick to keep it as planned"),
                                 [this, id](bool on) { toggleEaten(id, on); });
        const Qt::Alignment right = Qt::AlignRight | Qt::AlignVCenter;
        t->setItem(row, 1, tablecells::textItem(label(m.type)));
        t->setItem(row, 2, tablecells::textItem(m.name));
        t->setItem(row, 3, tablecells::textItem(ui::num(m.servings, 2), right));
        t->setItem(row, 4, tablecells::textItem(ui::kcal(m.calories), right));
        t->setItem(row, 5, tablecells::textItem(ui::num(m.protein) + QStringLiteral(" g"), right));
        t->setItem(row, 6, tablecells::textItem(ui::num(m.carbs) + QStringLiteral(" g"), right));
        t->setItem(row, 7, tablecells::textItem(ui::num(m.fat) + QStringLiteral(" g"), right));
        tablecells::setButtonsCell(t, row, 8, [this, id] { editMeal(id); }, [this, id] { deleteMeal(id); });
    }
    ui->mealsEmpty->setVisible(meals.isEmpty());
    t->setVisible(!meals.isEmpty());
}

void DietPage::addMeal(MealType type)
{
    MealDialog dlg(m_date, type, nullptr, window());
    if (dlg.exec() != QDialog::Accepted)
        return;
    Meal m = dlg.meal();
    m.userId = userId();
    if (!MealRepository::add(m)) {
        reportDbError(QStringLiteral("Could not save the meal"));
        return;
    }
    if (m.date != m_date)
        ui->dateNav->setDate(m_date = m.date);   // follow the entry to the day it was saved on
    refresh();
    toast(QStringLiteral("%1 added to %2").arg(m.name, label(m.type).toLower()));
}

void DietPage::editMeal(qint64 id)
{
    const auto existing = MealRepository::get(userId(), id);
    if (!existing)
        return;
    MealDialog dlg(m_date, existing->type, &*existing, window());
    if (dlg.exec() != QDialog::Accepted)
        return;
    Meal m = dlg.meal();
    m.id = id;
    m.userId = userId();
    if (!MealRepository::update(m)) {
        reportDbError(QStringLiteral("Could not update the meal"));
        return;
    }
    if (m.date != m_date)
        ui->dateNav->setDate(m_date = m.date);
    refresh();
    toast(QStringLiteral("Meal updated"));
}

void DietPage::deleteMeal(qint64 id)
{
    const auto m = MealRepository::get(userId(), id);
    if (!m)
        return;
    if (QMessageBox::question(window(), QStringLiteral("Delete food"),
                              QStringLiteral("Delete \"%1\" from %2?").arg(m->name, label(m->type).toLower()),
                              QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes)
        return;
    if (!MealRepository::remove(userId(), id)) {
        reportDbError(QStringLiteral("Could not delete the meal"));
        return;
    }
    toast(QStringLiteral("Deleted \"%1\"").arg(m->name));
}

void DietPage::toggleEaten(qint64 id, bool eaten)
{
    if (!MealRepository::setEaten(userId(), id, eaten))
        reportDbError(QStringLiteral("Could not update the meal"));
}

void DietPage::copyPrevious()
{
    const QDate prev = m_date.addDays(-1);
    if (MealRepository::forDate(userId(), prev).isEmpty()) {
        toast(QStringLiteral("Nothing was planned on %1 to copy.").arg(ui::dayLabel(prev)), Toast::Kind::Info);
        return;
    }
    if (!MealRepository::forDate(userId(), m_date).isEmpty()
        && QMessageBox::question(window(), QStringLiteral("Copy yesterday's meals"),
                                 QStringLiteral("%1 already has meals. Add %2's meals as well?").arg(ui::dayLabel(m_date), ui::dayLabel(prev)),
                                 QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes)
        return;
    const int n = MealRepository::copyDay(userId(), prev, m_date, m_date >= QDate::currentDate());
    if (n < 0) {
        reportDbError(QStringLiteral("Could not copy meals"));
        return;
    }
    toast(QStringLiteral("Copied %1 meal%2 from %3").arg(n).arg(n == 1 ? QString() : QStringLiteral("s"), ui::dayLabel(prev)));
}
