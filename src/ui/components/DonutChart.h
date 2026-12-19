#pragma once

#include "ui/ThemeManager.h"

#include <QList>
#include <QWidget>

class QVariantAnimation;

struct DonutSlice {
    double value = 0;
    Role role = Role::Accent;
    QString label;
};

// Segmented ring with centre text; segments sweep in when the data changes.
class DonutChart : public QWidget
{
    Q_OBJECT
public:
    explicit DonutChart(QWidget *parent = nullptr);

    void setSlices(const QList<DonutSlice> &slices);
    void setCenterText(const QString &big, const QString &small = QString());
    void setEmptyMessage(const QString &text) { m_empty = text; update(); }

    QSize sizeHint() const override { return { 190, 190 }; }
    QSize minimumSizeHint() const override { return { 120, 120 }; }

protected:
    void paintEvent(QPaintEvent *) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void leaveEvent(QEvent *) override;

private:
    QList<DonutSlice> m_slices;
    QString m_big, m_small;
    QString m_empty = QStringLiteral("No data");
    double m_sweep = 1.0;
    int m_hover = -1;
    QVariantAnimation *m_anim;
    QRectF ringRect(double *thickness = nullptr) const;
};
