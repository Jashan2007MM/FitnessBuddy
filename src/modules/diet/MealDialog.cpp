#include "modules/diet/MealDialog.h"

#include "core/Catalogs.h"
#include "core/Validators.h"
#include "ui/components/UiUtils.h"
#include "ui_MealDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

using namespace fb;

MealDialog::MealDialog(const QDate &date, MealType type, const Meal *existing, QWidget *parent)
    : QDialog(parent), ui(new Ui::MealDialog)
{
    ui->setupUi(this);
    setModal(true);
    ui->formError->hide();
    ui->dateEdit->setCalendarPopup(true);
    ui->dateEdit->setDisplayFormat(QStringLiteral("d MMM yyyy"));
    ui->dateEdit->setDate(date);

    for (MealType t : { MealType::Breakfast, MealType::Lunch, MealType::Dinner, MealType::Snack })
        ui->typeCombo->addItem(label(t), static_cast<int>(t));
    ui->typeCombo->setCurrentIndex(static_cast<int>(type));

    ui->foodCombo->addItem(QStringLiteral("Quick pick from common foods..."), -1);
    const auto &foods = catalog::foods();
    for (int i = 0; i < foods.size(); ++i)
        ui->foodCombo->addItem(QStringLiteral("%1  (%2, %3 kcal)").arg(foods[i].name, foods[i].serving).arg(foods[i].calories), i);
    ui->foodCombo->setEditable(false);
    ui->nameEdit->setPlaceholderText(QStringLiteral("e.g. Grilled chicken salad"));
    ui->nameEdit->setMaxLength(80);

    connect(ui->foodCombo, &QComboBox::activated, this, &MealDialog::pickFood);
    connect(ui->servingsSpin, &QDoubleSpinBox::valueChanged, this, [this] { applyServings(); });
    // typing in a nutrition box redefines the per-serving base so servings still scale correctly
    auto manual = [this] {
        if (m_updating)
            return;
        const double s = ui->servingsSpin->value();
        m_baseCal = ui->caloriesSpin->value() / s;
        m_baseP = ui->proteinSpin->value() / s;
        m_baseC = ui->carbsSpin->value() / s;
        m_baseF = ui->fatSpin->value() / s;
        ui::setError(ui->caloriesError, QString());
        ui::setInvalid(ui->caloriesSpin, false);
    };
    connect(ui->caloriesSpin, &QSpinBox::valueChanged, this, manual);
    for (QDoubleSpinBox *s : { ui->proteinSpin, ui->carbsSpin, ui->fatSpin })
        connect(s, &QDoubleSpinBox::valueChanged, this, manual);
    connect(ui->nameEdit, &QLineEdit::textEdited, this, [this] {
        ui::setError(ui->nameError, QString());
        ui::setInvalid(ui->nameEdit, false);
    });
    connect(ui->cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(ui->saveButton, &QPushButton::clicked, this, [this] { accept(); });
    ui->saveButton->setDefault(true);

    if (existing) {
        m_meal = *existing;
        ui->dialogTitle->setText(QStringLiteral("Edit food"));
        setWindowTitle(QStringLiteral("Edit food"));
        ui->saveButton->setText(QStringLiteral("Save changes"));
        m_updating = true;
        ui->typeCombo->setCurrentIndex(static_cast<int>(existing->type));
        ui->nameEdit->setText(existing->name);
        ui->servingsSpin->setValue(existing->servings);
        ui->caloriesSpin->setValue(existing->calories);
        ui->proteinSpin->setValue(existing->protein);
        ui->carbsSpin->setValue(existing->carbs);
        ui->fatSpin->setValue(existing->fat);
        ui->eatenCheck->setChecked(existing->eaten);
        m_updating = false;
        const double s = existing->servings > 0 ? existing->servings : 1;
        m_baseCal = existing->calories / s;
        m_baseP = existing->protein / s;
        m_baseC = existing->carbs / s;
        m_baseF = existing->fat / s;
    } else {
        ui->dialogTitle->setText(QStringLiteral("Add food"));
        ui->eatenCheck->setChecked(date <= QDate::currentDate());   // future days default to "planned"
    }
    updateInfo();
}

MealDialog::~MealDialog()
{
    delete ui;
}

void MealDialog::updateInfo()
{
    ui->servingInfo->setText(QStringLiteral("Totals for %1 serving(s). Change the servings and the values scale automatically.")
                                 .arg(ui::num(ui->servingsSpin->value(), 2)));
}

void MealDialog::pickFood(int index)
{
    const int cat = ui->foodCombo->itemData(index).toInt();
    if (cat < 0)
        return;
    const catalog::Food &f = catalog::foods().at(cat);
    ui->nameEdit->setText(f.name);
    ui::setError(ui->nameError, QString());
    ui::setInvalid(ui->nameEdit, false);
    m_baseCal = f.calories;
    m_baseP = f.protein;
    m_baseC = f.carbs;
    m_baseF = f.fat;
    applyServings();
    ui->servingInfo->setText(QStringLiteral("1 serving = %1. Values below are for %2 serving(s).")
                                 .arg(f.serving, ui::num(ui->servingsSpin->value(), 2)));
}

void MealDialog::applyServings()
{
    const double s = ui->servingsSpin->value();
    m_updating = true;
    ui->caloriesSpin->setValue(qRound(m_baseCal * s));
    ui->proteinSpin->setValue(qRound(m_baseP * s * 10) / 10.0);
    ui->carbsSpin->setValue(qRound(m_baseC * s * 10) / 10.0);
    ui->fatSpin->setValue(qRound(m_baseF * s * 10) / 10.0);
    m_updating = false;
    updateInfo();
}

void MealDialog::accept()
{
    bool ok = true;
    const QString name = ui->nameEdit->text().trimmed();
    const QString nameErr = validate::requiredText(QStringLiteral("Food name"), name, 80);
    ui::setError(ui->nameError, nameErr);
    ui::setInvalid(ui->nameEdit, !nameErr.isEmpty());
    if (!nameErr.isEmpty())
        ok = false;

    QString calErr;
    if (ui->caloriesSpin->value() <= 0)
        calErr = QStringLiteral("Enter the calories (pick a food above or type them in).");
    ui::setError(ui->caloriesError, calErr);
    ui::setInvalid(ui->caloriesSpin, !calErr.isEmpty());
    if (!calErr.isEmpty())
        ok = false;

    // macros can't weigh more than the whole entry allows (4/4/9 kcal per gram, with some slack for rounding/fibre)
    const double macroKcal = ui->proteinSpin->value() * 4 + ui->carbsSpin->value() * 4 + ui->fatSpin->value() * 9;
    if (ok && macroKcal > ui->caloriesSpin->value() * 1.5 + 30) {
        ui->formError->setText(QStringLiteral("The protein, carbs and fat add up to about %1 kcal, far more than the %2 kcal entered. Please check the values.")
                                   .arg(qRound(macroKcal)).arg(ui->caloriesSpin->value()));
        ui->formError->show();
        ok = false;
    } else {
        ui->formError->hide();
    }
    if (!ok)
        return;

    m_meal.date = ui->dateEdit->date();
    m_meal.type = static_cast<MealType>(ui->typeCombo->currentData().toInt());
    m_meal.name = name;
    m_meal.servings = ui->servingsSpin->value();
    m_meal.calories = ui->caloriesSpin->value();
    m_meal.protein = ui->proteinSpin->value();
    m_meal.carbs = ui->carbsSpin->value();
    m_meal.fat = ui->fatSpin->value();
    m_meal.eaten = ui->eatenCheck->isChecked();
    QDialog::accept();
}
