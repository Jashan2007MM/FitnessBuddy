#include "modules/progress/ProgressPage.h"

#include "core/FitnessMath.h"
#include "core/Validators.h"
#include "repo/ProfileRepository.h"
#include "repo/WeightRepository.h"
#include "services/SummaryService.h"
#include "ui/IconProvider.h"
#include "ui/ThemeManager.h"
#include "ui/components/BarChart.h"
#include "ui/components/Card.h"
#include "ui/components/LineChart.h"
#include "ui/components/ResponsiveGrid.h"
#include "ui/components/UiUtils.h"
#include "ui_ProgressPage.h"

#include <QButtonGroup>
#include <QDateEdit>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>

using namespace fb;

ProgressPage::ProgressPage(QWidget *parent) : BasePage(Domain::Weight | Domain::Profile | Domain::Meals, parent), ui(new Ui::ProgressPage)
{
    ui->setupUi(this);
    ui->statsGrid->adoptChildren();
    ui->mainGrid->adoptChildren();

    auto *group = new QButtonGroup(this);
    group->setExclusive(true);
    for (QPushButton *b : { ui->range7, ui->range30, ui->range90, ui->rangeAll }) {
        b->setCheckable(true);
        group->addButton(b);
        connect(b, &QPushButton::clicked, this, [this] { refresh(); });
    }
    ui->range30->setChecked(true);

    ui->startCard->setTitle(QStringLiteral("Starting weight"));
    ui->startCard->setIcon(Icon::Scale, Role::Muted);
    ui->currentCard->setTitle(QStringLiteral("Current weight"));
    ui->currentCard->setIcon(Icon::Scale, Role::Accent);
    ui->changeCard->setTitle(QStringLiteral("Total change"));
    ui->changeCard->setIcon(Icon::TrendingUp, Role::Success);
    ui->goalCard->setTitle(QStringLiteral("Goal progress"));
    ui->goalCard->setIcon(Icon::Target, Role::Workout);

    ui->weightChart->setUnit(QStringLiteral(" kg"), 1);
    ui->weightChart->setEmptyMessage(QStringLiteral("Log at least one weight"));
    ui->calorieChart->setRole(Role::Calories);
    ui->calorieChart->setUnit(QStringLiteral(" kcal"), 0);
    ui->chartEmpty->setContent(Icon::TrendingUp, QStringLiteral("No weight entries yet"),
                               QStringLiteral("Add your first weigh-in with the form on the right."));
    ui->chartEmpty->setCompact(true);
    ui->entriesEmpty->setContent(Icon::Scale, QStringLiteral("Your history will appear here"),
                                 QStringLiteral("Every weigh-in you save is listed with the change since the previous one."));
    ui->entriesEmpty->setCompact(true);

    ui->dateEdit->setCalendarPopup(true);
    ui->dateEdit->setDisplayFormat(QStringLiteral("d MMM yyyy"));
    ui->dateEdit->setMaximumDate(QDate::currentDate());
    ui->dateEdit->setDate(QDate::currentDate());
    ui->noteEdit->setPlaceholderText(QStringLiteral("Note (optional)"));
    ui->noteEdit->setMaxLength(120);
    ui->formError->hide();

    QTableWidget *t = ui->entriesTable;
    t->setColumnCount(5);
    t->setHorizontalHeaderLabels({ QStringLiteral("Date"), QStringLiteral("Weight"), QStringLiteral("Change"),
                                   QStringLiteral("Note"), QString() });
    t->verticalHeader()->hide();
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionMode(QAbstractItemView::NoSelection);
    t->setShowGrid(false);
    t->setAlternatingRowColors(true);
    t->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    t->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    t->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    t->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    t->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Fixed);
    t->setColumnWidth(4, 44);
    t->verticalHeader()->setDefaultSectionSize(40);

    connect(ui->saveButton, &QPushButton::clicked, this, &ProgressPage::saveWeight);
    connect(ui->weightSpin, &QDoubleSpinBox::valueChanged, this, [this] { ui->formError->hide(); });
    finishSetup();
}

ProgressPage::~ProgressPage()
{
    delete ui;
}

int ProgressPage::rangeDays() const
{
    if (ui->range7->isChecked())
        return 7;
    if (ui->range30->isChecked())
        return 30;
    if (ui->range90->isChecked())
        return 90;
    return 0;
}

void ProgressPage::refresh()
{
    if (userId() == 0)
        return;
    const QDate today = QDate::currentDate();
    ui->dateEdit->setMaximumDate(today);
    const Profile p = ProfileRepository::get(userId());
    const QList<WeightEntry> all = WeightRepository::all(userId());

    // prefill the form with the latest weight the first time
    if (!ui->weightSpin->hasFocus() && !all.isEmpty())
        ui->weightSpin->setValue(all.last().kg);
    else if (all.isEmpty() && p.weightKg > 0 && !ui->weightSpin->hasFocus())
        ui->weightSpin->setValue(p.weightKg);

    // ---- stats
    if (all.isEmpty()) {
        ui->startCard->setValue(QStringLiteral("-"));
        ui->startCard->setSubtitle(QStringLiteral("No entries yet"));
        ui->currentCard->setValue(QStringLiteral("-"));
        ui->currentCard->setSubtitle(QStringLiteral("Log your first weigh-in"));
        ui->changeCard->setValue(QStringLiteral("-"));
        ui->changeCard->setSubtitle(QString());
        ui->goalCard->setValue(QStringLiteral("-"));
        ui->goalCard->setSubtitle(p.targetWeightKg > 0 ? QStringLiteral("Target %1").arg(ui::kg(p.targetWeightKg)) : QStringLiteral("Set a target in your profile"));
        ui->goalCard->setProgress(0);
    } else {
        const WeightEntry &first = all.first();
        const WeightEntry &last = all.last();
        const double change = last.kg - first.kg;
        ui->startCard->setValue(ui::kg(first.kg));
        ui->startCard->setSubtitle(ui::dateShort(first.date));
        ui->currentCard->setValue(ui::kg(last.kg));
        ui->currentCard->setSubtitle(QStringLiteral("on %1").arg(ui::dateShort(last.date)));
        ui->changeCard->setValue(QStringLiteral("%1%2 kg").arg(change > 0.049 ? QStringLiteral("+") : QString(), ui::num(change, 1)));
        ui->changeCard->setSubtitle(QStringLiteral("over %1 entr%2").arg(all.size()).arg(all.size() == 1 ? QStringLiteral("y") : QStringLiteral("ies")));
        const bool good = (p.goal == Goal::Lose && change <= 0) || (p.goal == Goal::Gain && change >= 0) || p.goal == Goal::Maintain;
        ui->changeCard->setBadge(good ? QStringLiteral("On track") : QStringLiteral("Off track"), good ? QStringLiteral("success") : QStringLiteral("warning"));
        if (p.goal == Goal::Maintain)
            ui->changeCard->setBadge(qAbs(change) <= 1.0 ? QStringLiteral("Stable") : QStringLiteral("Changing"),
                                     qAbs(change) <= 1.0 ? QStringLiteral("success") : QStringLiteral("warning"));

        if (p.targetWeightKg > 0) {
            const double total = qAbs(first.kg - p.targetWeightKg);
            const double remaining = qAbs(last.kg - p.targetWeightKg);
            const bool toward = (p.targetWeightKg - first.kg) * (last.kg - first.kg) >= 0;
            const double frac = total < 0.05 ? 1.0 : (toward ? qBound(0.0, 1.0 - remaining / total, 1.0) : 0.0);
            ui->goalCard->setValue(QStringLiteral("%1%").arg(qRound(frac * 100)));
            QString sub = remaining < 0.05 ? QStringLiteral("Goal reached!") : QStringLiteral("%1 to go").arg(ui::kg(remaining));
            const int weeks = math::weeksToTarget(last.kg, p.targetWeightKg, p.weeklyPaceKg);
            if (weeks > 0 && remaining >= 0.05)
                sub += QStringLiteral(" - about %1 week%2 at your pace").arg(weeks).arg(weeks == 1 ? QString() : QStringLiteral("s"));
            ui->goalCard->setSubtitle(sub);
            ui->goalCard->setProgress(frac, QStringLiteral("ok"));
        } else {
            ui->goalCard->setValue(QStringLiteral("-"));
            ui->goalCard->setSubtitle(QStringLiteral("Set a target weight in your profile"));
            ui->goalCard->setProgress(0);
        }
    }

    // ---- weight chart
    const int days = rangeDays();
    QList<ChartPoint> pts;
    for (const WeightEntry &e : all)
        if (days == 0 || e.date >= today.addDays(-(days - 1)))
            pts.append({ e.date, e.kg });
    ui->weightChart->setPoints(pts);
    ui->chartEmpty->setVisible(all.isEmpty());
    ui->weightChart->setVisible(!all.isEmpty());
    if (p.targetWeightKg > 0)
        ui->weightChart->setReference(p.targetWeightKg, QStringLiteral("Target"));
    else
        ui->weightChart->clearReference();

    // ---- calories (same window, capped at 30 bars)
    const int barDays = days == 0 ? 30 : qMin(days, 30);
    const auto sums = SummaryService::range(userId(), today.addDays(-(barDays - 1)), today);
    QList<BarItem> bars;
    for (const DaySummary &d : sums)
        bars.append({ barDays <= 7 ? d.date.toString(QStringLiteral("ddd")) : QString::number(d.date.day()),
                      static_cast<double>(d.caloriesIn), ui::dayLabel(d.date), d.date == today });
    ui->calorieChart->setBars(bars);
    const int target = p.calorieTarget > 0 ? p.calorieTarget : math::caloriePlan(p).target;
    if (target > 0)
        ui->calorieChart->setTarget(target, QStringLiteral("Target"));
    else
        ui->calorieChart->clearTarget();

    // ---- table (newest first)
    QTableWidget *t = ui->entriesTable;
    t->setRowCount(0);
    ui->entriesEmpty->setVisible(all.isEmpty());
    t->setVisible(!all.isEmpty());
    const QColor muted = ThemeManager::instance().palette().textMuted;
    for (int i = all.size() - 1; i >= 0; --i) {
        const WeightEntry &e = all[i];
        const int row = t->rowCount();
        t->insertRow(row);
        t->setItem(row, 0, new QTableWidgetItem(e.date.toString(QStringLiteral("ddd d MMM yyyy"))));
        t->setItem(row, 1, new QTableWidgetItem(ui::kg(e.kg)));
        QString change = QStringLiteral("-");
        if (i > 0) {
            const double d = e.kg - all[i - 1].kg;
            change = QStringLiteral("%1%2 kg").arg(d > 0.049 ? QStringLiteral("+") : QString(), ui::num(d, 1));
        }
        t->setItem(row, 2, new QTableWidgetItem(change));
        t->setItem(row, 3, new QTableWidgetItem(e.note));
        auto *del = new QPushButton(t);
        del->setProperty("variant", "icon");
        del->setIcon(IconProvider::icon(Icon::Trash, muted, 16));
        del->setToolTip(QStringLiteral("Delete this entry"));
        del->setCursor(Qt::PointingHandCursor);
        const qint64 id = e.id;
        connect(del, &QPushButton::clicked, this, [this, id] { removeEntry(id); });
        t->setCellWidget(row, 4, del);
    }
}

void ProgressPage::saveWeight()
{
    const double kg = ui->weightSpin->value();
    QString err = validate::numberInRange(QStringLiteral("Weight"), kg, 20, 400, QStringLiteral("kg"));
    if (err.isEmpty() && ui->dateEdit->date() > QDate::currentDate())
        err = QStringLiteral("The date can't be in the future.");
    ui->formError->setText(err);
    ui->formError->setVisible(!err.isEmpty());
    if (!err.isEmpty())
        return;
    const bool replacing = WeightRepository::range(userId(), ui->dateEdit->date(), ui->dateEdit->date()).size() > 0;
    if (!WeightRepository::upsert(userId(), ui->dateEdit->date(), kg, ui->noteEdit->text().trimmed())) {
        reportDbError(QStringLiteral("Could not save the weight"));
        return;
    }
    ui->noteEdit->clear();
    toast(replacing ? QStringLiteral("Updated the entry for %1").arg(ui::dateShort(ui->dateEdit->date()))
                    : QStringLiteral("Logged %1").arg(ui::kg(kg)));
}

void ProgressPage::removeEntry(qint64 id)
{
    if (QMessageBox::question(window(), QStringLiteral("Delete entry"), QStringLiteral("Delete this weight entry?"),
                              QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes)
        return;
    if (!WeightRepository::remove(userId(), id))
        reportDbError(QStringLiteral("Could not delete the entry"));
}
