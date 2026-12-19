#include "modules/calorie/CaloriePage.h"

#include "core/FitnessMath.h"
#include "repo/ProfileRepository.h"
#include "ui/components/Card.h"
#include "ui/components/DonutChart.h"
#include "ui/components/ResponsiveGrid.h"
#include "ui/components/UiUtils.h"
#include "ui_CaloriePage.h"

#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

using namespace fb;

namespace {
const double kPaces[] = { 0.25, 0.5, 0.75, 1.0 };
const char *kPaceLabels[] = { "Gentle - 0.25 kg per week", "Steady - 0.5 kg per week",
                              "Faster - 0.75 kg per week", "Aggressive - 1 kg per week" };
}

CaloriePage::CaloriePage(QWidget *parent) : BasePage(Domain::Profile, parent), ui(new Ui::CaloriePage)
{
    ui->setupUi(this);
    ui->mainGrid->adoptChildren();

    for (Sex s : { Sex::Female, Sex::Male, Sex::Other })
        ui->sexCombo->addItem(label(s), static_cast<int>(s));
    for (ActivityLevel a : { ActivityLevel::Sedentary, ActivityLevel::Light, ActivityLevel::Moderate,
                             ActivityLevel::Active, ActivityLevel::VeryActive })
        ui->activityCombo->addItem(label(a), static_cast<int>(a));
    for (Goal g : { Goal::Lose, Goal::Maintain, Goal::Gain })
        ui->goalCombo->addItem(label(g), static_cast<int>(g));
    for (int i = 0; i < 4; ++i)
        ui->paceCombo->addItem(QString::fromLatin1(kPaceLabels[i]), kPaces[i]);
    ui->paceCombo->setCurrentIndex(1);

    auto edited = [this] {
        if (!m_loading) {
            m_touched = true;
            recalc();
        }
    };
    connect(ui->ageSpin, &QSpinBox::valueChanged, this, edited);
    connect(ui->heightSpin, &QDoubleSpinBox::valueChanged, this, edited);
    connect(ui->weightSpin, &QDoubleSpinBox::valueChanged, this, edited);
    for (QComboBox *c : { ui->sexCombo, ui->activityCombo, ui->goalCombo, ui->paceCombo })
        connect(c, &QComboBox::currentIndexChanged, this, edited);
    connect(ui->useProfileButton, &QPushButton::clicked, this, &CaloriePage::useProfile);
    connect(ui->applyButton, &QPushButton::clicked, this, &CaloriePage::applyToProfile);
    finishSetup();
}

CaloriePage::~CaloriePage()
{
    delete ui;
}

void CaloriePage::refresh()
{
    if (userId() != 0 && !m_touched)
        useProfile();
}

void CaloriePage::useProfile()
{
    const Profile p = ProfileRepository::get(userId());
    m_loading = true;
    ui->sexCombo->setCurrentIndex(qMax(0, ui->sexCombo->findData(static_cast<int>(p.sex))));
    if (p.birthDate.isValid())
        ui->ageSpin->setValue(qBound(ui->ageSpin->minimum(), p.age(), ui->ageSpin->maximum()));
    if (p.heightCm > 0)
        ui->heightSpin->setValue(p.heightCm);
    if (p.weightKg > 0)
        ui->weightSpin->setValue(p.weightKg);
    ui->activityCombo->setCurrentIndex(qMax(0, ui->activityCombo->findData(static_cast<int>(p.activity))));
    ui->goalCombo->setCurrentIndex(qMax(0, ui->goalCombo->findData(static_cast<int>(p.goal))));
    for (int i = 0; i < 4; ++i)
        if (qFuzzyCompare(kPaces[i], p.weeklyPaceKg))
            ui->paceCombo->setCurrentIndex(i);
    m_loading = false;
    m_touched = false;
    recalc();
}

void CaloriePage::recalc()
{
    const Goal goal = static_cast<Goal>(ui->goalCombo->currentData().toInt());
    ui->paceCombo->setEnabled(goal != Goal::Maintain);
    const math::CaloriePlan plan = math::caloriePlan(
        static_cast<Sex>(ui->sexCombo->currentData().toInt()), ui->weightSpin->value(), ui->heightSpin->value(),
        ui->ageSpin->value(), static_cast<ActivityLevel>(ui->activityCombo->currentData().toInt()), goal,
        ui->paceCombo->currentData().toDouble());

    ui->targetValue->setText(ui::num(plan.target));
    ui->bmrValue->setText(ui::kcal(plan.bmr));
    ui->tdeeValue->setText(ui::kcal(plan.tdee));
    if (plan.dailyAdjustment == 0)
        ui->adjustLabel->setText(QStringLiteral("kcal per day - matches what you burn to maintain weight"));
    else
        ui->adjustLabel->setText(QStringLiteral("kcal per day - %1 kcal %2 your maintenance")
                                     .arg(ui::num(qAbs(plan.dailyAdjustment)),
                                          plan.dailyAdjustment < 0 ? QStringLiteral("below") : QStringLiteral("above")));
    ui->warningLabel->setVisible(plan.limitedByFloor);
    if (plan.limitedByFloor)
        ui->warningLabel->setText(QStringLiteral("This pace would go under the safe minimum of %1 kcal, so the target was raised to it. Choose a gentler pace.")
                                      .arg(ui::num(plan.minimum)));

    ui->macroDonut->setSlices({ { plan.proteinG * 4.0, Role::Protein, QStringLiteral("Protein") },
                                { plan.carbsG * 4.0, Role::Carbs, QStringLiteral("Carbs") },
                                { plan.fatG * 9.0, Role::Fat, QStringLiteral("Fat") } });
    ui->macroDonut->setCenterText(ui::num(plan.target), QStringLiteral("kcal"));

    ui::clearLayout(ui->macroLegendLayout);
    const struct { Role r; const char *n; int g; } rows[] = { { Role::Protein, "Protein", plan.proteinG },
                                                              { Role::Carbs, "Carbs", plan.carbsG },
                                                              { Role::Fat, "Fat", plan.fatG } };
    for (const auto &r : rows) {
        auto *row = new LegendRow(ui->macroLegend);
        row->setContent(r.r, QString::fromLatin1(r.n), QStringLiteral("%1 g").arg(r.g));
        ui->macroLegendLayout->addWidget(row);
    }
}

void CaloriePage::applyToProfile()
{
    Profile p = ProfileRepository::get(userId());
    const math::CaloriePlan plan = math::caloriePlan(
        static_cast<Sex>(ui->sexCombo->currentData().toInt()), ui->weightSpin->value(), ui->heightSpin->value(),
        ui->ageSpin->value(), static_cast<ActivityLevel>(ui->activityCombo->currentData().toInt()),
        static_cast<Goal>(ui->goalCombo->currentData().toInt()), ui->paceCombo->currentData().toDouble());
    p.calorieTarget = plan.target;
    if (!ProfileRepository::save(p)) {
        reportDbError(QStringLiteral("Could not save the calorie target"));
        return;
    }
    toast(QStringLiteral("Daily target set to %1").arg(ui::kcal(plan.target)));
}
