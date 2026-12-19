#pragma once

#include "core/Models.h"

#include <QDialog>

namespace Ui {
class WorkoutDialog;
}

// Plan / edit a workout including its exercises.
class WorkoutDialog : public QDialog
{
    Q_OBJECT
public:
    // `templateIndex` >= 0 pre-fills from fb::catalog::workoutTemplates()
    WorkoutDialog(const QDate &date, double bodyWeightKg, const fb::Workout *existing, int templateIndex,
                  QWidget *parent = nullptr);
    ~WorkoutDialog() override;

    fb::Workout workout() const { return m_workout; }

private:
    void applyTemplate(int index);
    void addExerciseRow(const fb::Exercise &ex);
    QList<fb::Exercise> collectExercises() const;
    int estimate() const;
    void updateEstimate();
    void accept() override;

    Ui::WorkoutDialog *ui;
    fb::Workout m_workout;
    double m_weightKg;
};
