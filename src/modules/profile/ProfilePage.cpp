#include "modules/profile/ProfilePage.h"

#include "core/AppEvents.h"
#include "core/FitnessMath.h"
#include "core/SessionManager.h"
#include "core/Validators.h"
#include "repo/ProfileRepository.h"
#include "ui/components/BmiScale.h"
#include "ui/components/ResponsiveGrid.h"
#include "ui/components/UiUtils.h"
#include "ui_ProfilePage.h"

#include <QComboBox>
#include <QDateEdit>
#include <QLabel>
#include <QPushButton>

using namespace fb;

namespace {
struct Pace { double kg; const char *label; };
const Pace kPaces[] = {
    { 0.25, "Gentle - 0.25 kg per week" },
    { 0.50, "Steady - 0.5 kg per week" },
    { 0.75, "Faster - 0.75 kg per week" },
    { 1.00, "Aggressive - 1 kg per week" },
};
}

ProfilePage::ProfilePage(QWidget *parent) : BasePage(Domain::Profile | Domain::Weight, parent), ui(new Ui::ProfilePage)
{
    ui->setupUi(this);
    ui->formGrid->adoptChildren();

    for (Sex s : { Sex::Female, Sex::Male, Sex::Other })
        ui->sexCombo->addItem(label(s), static_cast<int>(s));
    for (Goal g : { Goal::Lose, Goal::Maintain, Goal::Gain })
        ui->goalCombo->addItem(label(g), static_cast<int>(g));
    for (ActivityLevel a : { ActivityLevel::Sedentary, ActivityLevel::Light, ActivityLevel::Moderate,
                             ActivityLevel::Active, ActivityLevel::VeryActive })
        ui->activityCombo->addItem(label(a), static_cast<int>(a));
    for (const Pace &p : kPaces)
        ui->paceCombo->addItem(QString::fromLatin1(p.label), p.kg);

    ui->birthEdit->setCalendarPopup(true);
    ui->birthEdit->setDisplayFormat(QStringLiteral("d MMM yyyy"));
    ui->birthEdit->setDateRange(QDate(1900, 1, 1), QDate::currentDate());
    ui->birthEdit->setDate(QDate(2000, 1, 1));

    connect(ui->saveButton, &QPushButton::clicked, this, &ProfilePage::save);
    connect(ui->autoCalorieButton, &QPushButton::clicked, this, &ProfilePage::useAutoCalories);
    connect(ui->autoWaterButton, &QPushButton::clicked, this, &ProfilePage::useAutoWater);

    // live preview of the derived numbers and clearing of inline errors
    auto changed = [this] { if (!m_loading) updateDerived(); };
    for (QDoubleSpinBox *s : { ui->heightSpin, ui->weightSpin, ui->targetWeightSpin })
        connect(s, &QDoubleSpinBox::valueChanged, this, changed);
    for (QComboBox *c : { ui->sexCombo, ui->goalCombo, ui->activityCombo, ui->paceCombo })
        connect(c, &QComboBox::currentIndexChanged, this, changed);
    connect(ui->birthEdit, &QDateEdit::dateChanged, this, changed);
    connect(ui->goalCombo, &QComboBox::currentIndexChanged, this, [this] {
        const bool lose_gain = ui->goalCombo->currentData().toInt() != static_cast<int>(Goal::Maintain);
        ui->paceCombo->setEnabled(lose_gain);
    });

    finishSetup();
}

ProfilePage::~ProfilePage()
{
    delete ui;
}

void ProfilePage::refresh()
{
    load();
}

void ProfilePage::load()
{
    if (userId() == 0)
        return;
    m_loading = true;
    const Profile p = ProfileRepository::get(userId());

    ui->nameEdit->setText(p.fullName);
    ui->sexCombo->setCurrentIndex(qMax(0, ui->sexCombo->findData(static_cast<int>(p.sex))));
    if (p.birthDate.isValid())
        ui->birthEdit->setDate(p.birthDate);
    if (p.heightCm > 0)
        ui->heightSpin->setValue(p.heightCm);
    if (p.weightKg > 0)
        ui->weightSpin->setValue(p.weightKg);
    ui->goalCombo->setCurrentIndex(qMax(0, ui->goalCombo->findData(static_cast<int>(p.goal))));
    ui->activityCombo->setCurrentIndex(qMax(0, ui->activityCombo->findData(static_cast<int>(p.activity))));
    ui->targetWeightSpin->setValue(p.targetWeightKg);
    int paceIdx = 1;
    for (int i = 0; i < ui->paceCombo->count(); ++i)
        if (qFuzzyCompare(ui->paceCombo->itemData(i).toDouble(), p.weeklyPaceKg))
            paceIdx = i;
    ui->paceCombo->setCurrentIndex(paceIdx);
    ui->paceCombo->setEnabled(p.goal != Goal::Maintain);
    ui->workoutsSpin->setValue(p.workoutsPerWeek);
    ui->calorieSpin->setValue(p.calorieTarget);
    ui->waterSpin->setValue(p.waterTargetMl);

    for (QLabel *l : { ui->nameError, ui->birthError, ui->heightError, ui->weightError, ui->targetError,
                       ui->calorieError, ui->waterError })
        ui::setError(l, QString());
    ui->onboardLabel->setVisible(!p.hasBodyData());
    m_loading = false;
    updateDerived();
}

Profile ProfilePage::collect() const
{
    Profile p;
    p.userId = userId();
    p.fullName = ui->nameEdit->text().trimmed();
    p.sex = static_cast<Sex>(ui->sexCombo->currentData().toInt());
    p.birthDate = ui->birthEdit->date();
    p.heightCm = ui->heightSpin->value();
    p.weightKg = ui->weightSpin->value();
    p.goal = static_cast<Goal>(ui->goalCombo->currentData().toInt());
    p.activity = static_cast<ActivityLevel>(ui->activityCombo->currentData().toInt());
    p.targetWeightKg = ui->targetWeightSpin->value();
    p.weeklyPaceKg = ui->paceCombo->currentData().toDouble();
    p.workoutsPerWeek = ui->workoutsSpin->value();
    p.calorieTarget = ui->calorieSpin->value();
    p.waterTargetMl = ui->waterSpin->value();
    return p;
}

void ProfilePage::updateDerived()
{
    const Profile p = collect();
    const int age = p.age();
    ui->ageValue->setText(QStringLiteral("%1 yrs").arg(age));
    const double bmi = math::bmi(p.weightKg, p.heightCm);
    ui->bmiValue->setText(bmi > 0 ? QStringLiteral("%1 - %2").arg(ui::num(bmi, 1), math::bmiLabel(math::bmiClass(bmi))) : QStringLiteral("-"));
    ui->profileScale->setBmi(bmi);
    const math::CaloriePlan plan = math::caloriePlan(p);
    ui->bmrValue->setText(ui::kcal(plan.bmr));
    ui->tdeeValue->setText(ui::kcal(plan.tdee));
    const auto range = math::healthyWeightRange(p.heightCm);
    ui->rangeValue->setText(QStringLiteral("%1 - %2").arg(ui::kg(range.first), ui::kg(range.second)));
    ui->calorieHint->setText(QStringLiteral("Suggested for your goal: %1").arg(ui::kcal(plan.target)));
    ui->waterHint->setText(QStringLiteral("Suggested for your weight: %1").arg(ui::ml(math::recommendedWaterMl(p.weightKg, p.activity))));
}

void ProfilePage::useAutoCalories()
{
    ui->calorieSpin->setValue(math::caloriePlan(collect()).target);
}

void ProfilePage::useAutoWater()
{
    const Profile p = collect();
    ui->waterSpin->setValue(math::recommendedWaterMl(p.weightKg, p.activity));
}

bool ProfilePage::validate(Profile &out)
{
    out = collect();
    bool ok = true;
    auto check = [&ok](QLabel *label, QWidget *field, const QString &msg) {
        ui::setError(label, msg);
        ui::setInvalid(field, !msg.isEmpty());
        if (!msg.isEmpty())
            ok = false;
    };
    check(ui->nameError, ui->nameEdit, out.fullName.isEmpty() ? QString() : validate::fullName(out.fullName));
    check(ui->birthError, ui->birthEdit, validate::birthDate(out.birthDate));
    check(ui->heightError, ui->heightSpin, validate::numberInRange(QStringLiteral("Height"), out.heightCm, 80, 250, QStringLiteral("cm")));
    check(ui->weightError, ui->weightSpin, validate::numberInRange(QStringLiteral("Weight"), out.weightKg, 20, 400, QStringLiteral("kg")));
    QString targetMsg;
    if (out.targetWeightKg > 0) {
        targetMsg = validate::numberInRange(QStringLiteral("Target weight"), out.targetWeightKg, 20, 400, QStringLiteral("kg"));
        if (targetMsg.isEmpty() && out.goal == Goal::Lose && out.targetWeightKg >= out.weightKg)
            targetMsg = QStringLiteral("For weight loss the target must be below your current weight.");
        if (targetMsg.isEmpty() && out.goal == Goal::Gain && out.targetWeightKg <= out.weightKg)
            targetMsg = QStringLiteral("For weight gain the target must be above your current weight.");
    }
    check(ui->targetError, ui->targetWeightSpin, targetMsg);
    check(ui->calorieError, ui->calorieSpin,
          out.calorieTarget == 0 ? QString() : validate::numberInRange(QStringLiteral("Calorie target"), out.calorieTarget, 800, 6000, QStringLiteral("kcal")));
    check(ui->waterError, ui->waterSpin, validate::numberInRange(QStringLiteral("Water goal"), out.waterTargetMl, 500, 10000, QStringLiteral("ml")));
    return ok;
}

void ProfilePage::save()
{
    Profile p;
    if (!validate(p)) {
        toastError(QStringLiteral("Please fix the highlighted fields."));
        return;
    }
    if (p.calorieTarget == 0)
        p.calorieTarget = math::caloriePlan(p).target;       // never leave the dashboard without a target
    if (!ProfileRepository::save(p)) {
        reportDbError(QStringLiteral("Could not save your profile"));
        return;
    }
    SessionManager::instance().setDisplayName(p.shownName(SessionManager::instance().username()));
    toast(QStringLiteral("Profile saved"));
}
