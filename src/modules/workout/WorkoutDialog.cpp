#include "modules/workout/WorkoutDialog.h"

#include "core/Catalogs.h"
#include "core/FitnessMath.h"
#include "core/Validators.h"
#include "ui/IconProvider.h"
#include "ui/ThemeManager.h"
#include "ui/components/UiUtils.h"
#include "ui_WorkoutDialog.h"

#include <QCompleter>
#include <QComboBox>
#include <QDateEdit>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>

using namespace fb;

namespace {
enum Col { ColName, ColSets, ColReps, ColWeight, ColRemove };
}

WorkoutDialog::WorkoutDialog(const QDate &date, double bodyWeightKg, const Workout *existing, int templateIndex,
                             QWidget *parent)
    : QDialog(parent), ui(new Ui::WorkoutDialog), m_weightKg(bodyWeightKg > 0 ? bodyWeightKg : 70.0)
{
    ui->setupUi(this);
    setModal(true);
    ui->formError->hide();
    ui->dateEdit->setCalendarPopup(true);
    ui->dateEdit->setDisplayFormat(QStringLiteral("d MMM yyyy"));
    ui->dateEdit->setDate(date);
    ui->nameEdit->setMaxLength(80);
    ui->nameEdit->setPlaceholderText(QStringLiteral("e.g. Upper body strength"));
    ui->notesEdit->setPlaceholderText(QStringLiteral("Optional notes"));

    for (const auto &c : catalog::workoutCategories())
        ui->categoryCombo->addItem(c.name);
    ui->templateCombo->addItem(QStringLiteral("Start from scratch"), -1);
    const auto &templates = catalog::workoutTemplates();
    for (int i = 0; i < templates.size(); ++i)
        ui->templateCombo->addItem(QStringLiteral("%1  (%2 min)").arg(templates[i].name).arg(templates[i].durationMin), i);

    QTableWidget *t = ui->exerciseTable;
    t->setColumnCount(5);
    t->setHorizontalHeaderLabels({ QStringLiteral("Exercise"), QStringLiteral("Sets"), QStringLiteral("Reps"),
                                   QStringLiteral("Weight (kg)"), QString() });
    t->verticalHeader()->hide();
    t->setSelectionMode(QAbstractItemView::NoSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setShowGrid(false);
    t->horizontalHeader()->setSectionResizeMode(ColName, QHeaderView::Stretch);
    for (int c : { ColSets, ColReps })
        t->horizontalHeader()->setSectionResizeMode(c, QHeaderView::Fixed), t->setColumnWidth(c, 76);
    t->horizontalHeader()->setSectionResizeMode(ColWeight, QHeaderView::Fixed);
    t->setColumnWidth(ColWeight, 110);
    t->horizontalHeader()->setSectionResizeMode(ColRemove, QHeaderView::Fixed);
    t->setColumnWidth(ColRemove, 44);
    t->verticalHeader()->setDefaultSectionSize(40);

    connect(ui->templateCombo, &QComboBox::activated, this, [this](int i) { applyTemplate(ui->templateCombo->itemData(i).toInt()); });
    connect(ui->addExerciseButton, &QPushButton::clicked, this, [this] {
        Exercise ex;
        addExerciseRow(ex);
    });
    connect(ui->estimateButton, &QPushButton::clicked, this, [this] { ui->caloriesSpin->setValue(estimate()); });
    connect(ui->durationSpin, &QSpinBox::valueChanged, this, [this] { updateEstimate(); });
    connect(ui->categoryCombo, &QComboBox::currentIndexChanged, this, [this] { updateEstimate(); });
    connect(ui->nameEdit, &QLineEdit::textEdited, this, [this] {
        ui::setError(ui->nameError, QString());
        ui::setInvalid(ui->nameEdit, false);
    });
    connect(ui->cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(ui->saveButton, &QPushButton::clicked, this, [this] { accept(); });
    ui->saveButton->setDefault(true);

    if (existing) {
        m_workout = *existing;
        ui->dialogTitle->setText(QStringLiteral("Edit workout"));
        setWindowTitle(QStringLiteral("Edit workout"));
        ui->saveButton->setText(QStringLiteral("Save changes"));
        ui->templateCombo->setEnabled(false);
        ui->nameEdit->setText(existing->name);
        ui->categoryCombo->setCurrentText(existing->category);
        ui->durationSpin->setValue(existing->durationMin);
        ui->caloriesSpin->setValue(existing->caloriesBurned);
        ui->notesEdit->setPlainText(existing->notes);
        for (const Exercise &e : existing->exercises)
            addExerciseRow(e);
    } else {
        ui->dialogTitle->setText(QStringLiteral("Plan workout"));
        if (templateIndex >= 0) {
            ui->templateCombo->setCurrentIndex(ui->templateCombo->findData(templateIndex));
            applyTemplate(templateIndex);
        }
    }
    updateEstimate();
}

WorkoutDialog::~WorkoutDialog()
{
    delete ui;
}

int WorkoutDialog::estimate() const
{
    const double met = catalog::metForCategory(ui->categoryCombo->currentText());
    return math::workoutCalories(met, m_weightKg, ui->durationSpin->value());
}

void WorkoutDialog::updateEstimate()
{
    ui->estimateLabel->setText(QStringLiteral("Estimated burn: about %1 kcal for your weight (%2). Leave calories at 0 to use the estimate.")
                                   .arg(ui::num(estimate()), ui::kg(m_weightKg)));
}

void WorkoutDialog::applyTemplate(int index)
{
    if (index < 0 || index >= catalog::workoutTemplates().size())
        return;
    const auto &tpl = catalog::workoutTemplates().at(index);
    ui->nameEdit->setText(tpl.name);
    ui->categoryCombo->setCurrentText(tpl.category);
    ui->durationSpin->setValue(tpl.durationMin);
    ui->exerciseTable->setRowCount(0);
    for (const auto &e : tpl.exercises) {
        Exercise ex;
        ex.name = e.name;
        ex.sets = e.sets;
        ex.reps = e.reps;
        ex.weightKg = e.weightKg;
        addExerciseRow(ex);
    }
    ui::setError(ui->nameError, QString());
    updateEstimate();
}

void WorkoutDialog::addExerciseRow(const Exercise &ex)
{
    QTableWidget *t = ui->exerciseTable;
    const int row = t->rowCount();
    t->insertRow(row);

    auto *name = new QLineEdit(ex.name, t);
    name->setPlaceholderText(QStringLiteral("Exercise name"));
    name->setMaxLength(60);
    auto *comp = new QCompleter(catalog::exerciseNames(), name);
    comp->setCaseSensitivity(Qt::CaseInsensitive);
    comp->setFilterMode(Qt::MatchContains);
    name->setCompleter(comp);
    name->setProperty("exerciseId", static_cast<qlonglong>(ex.id));
    name->setProperty("done", ex.done);
    t->setCellWidget(row, ColName, name);

    auto *sets = new QSpinBox(t);
    sets->setRange(1, 20);
    sets->setValue(ex.sets > 0 ? ex.sets : 3);
    t->setCellWidget(row, ColSets, sets);

    auto *reps = new QSpinBox(t);
    reps->setRange(1, 500);
    reps->setValue(ex.reps > 0 ? ex.reps : 10);
    t->setCellWidget(row, ColReps, reps);

    auto *weight = new QDoubleSpinBox(t);
    weight->setRange(0, 1000);
    weight->setDecimals(1);
    weight->setSingleStep(2.5);
    weight->setValue(ex.weightKg);
    t->setCellWidget(row, ColWeight, weight);

    auto *del = new QPushButton(t);
    del->setProperty("variant", "icon");
    del->setIcon(IconProvider::icon(Icon::X, ThemeManager::instance().palette().textMuted, 14));
    del->setToolTip(QStringLiteral("Remove exercise"));
    t->setCellWidget(row, ColRemove, del);
    connect(del, &QPushButton::clicked, this, [this, del] {
        for (int r = 0; r < ui->exerciseTable->rowCount(); ++r)
            if (ui->exerciseTable->cellWidget(r, ColRemove) == del) {
                ui->exerciseTable->removeRow(r);
                break;
            }
    });
    t->scrollToBottom();
}

QList<Exercise> WorkoutDialog::collectExercises() const
{
    QList<Exercise> list;
    QTableWidget *t = ui->exerciseTable;
    for (int r = 0; r < t->rowCount(); ++r) {
        auto *name = qobject_cast<QLineEdit *>(t->cellWidget(r, ColName));
        if (!name || name->text().trimmed().isEmpty())
            continue;     // blank rows are ignored
        Exercise e;
        e.id = name->property("exerciseId").toLongLong();
        e.done = name->property("done").toBool();
        e.name = name->text().trimmed();
        e.sets = qobject_cast<QSpinBox *>(t->cellWidget(r, ColSets))->value();
        e.reps = qobject_cast<QSpinBox *>(t->cellWidget(r, ColReps))->value();
        e.weightKg = qobject_cast<QDoubleSpinBox *>(t->cellWidget(r, ColWeight))->value();
        list.append(e);
    }
    return list;
}

void WorkoutDialog::accept()
{
    bool ok = true;
    const QString name = ui->nameEdit->text().trimmed();
    const QString nameErr = validate::requiredText(QStringLiteral("Workout name"), name, 80);
    ui::setError(ui->nameError, nameErr);
    ui::setInvalid(ui->nameEdit, !nameErr.isEmpty());
    if (!nameErr.isEmpty())
        ok = false;
    ui::setError(ui->durationError, QString());
    if (!ok)
        return;

    m_workout.date = ui->dateEdit->date();
    m_workout.name = name;
    m_workout.category = ui->categoryCombo->currentText();
    m_workout.durationMin = ui->durationSpin->value();
    m_workout.caloriesBurned = ui->caloriesSpin->value() > 0 ? ui->caloriesSpin->value() : estimate();
    m_workout.notes = ui->notesEdit->toPlainText().trimmed();
    m_workout.exercises = collectExercises();
    QDialog::accept();
}
