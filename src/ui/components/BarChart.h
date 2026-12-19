#pragma once

#include "ui/ThemeManager.h"

#include <QList>
#include <QWidget>

class QVariantAnimation;

struct BarItem {
    QString label;      // x-axis label ("Mon")
    double value = 0;
    QString tooltip;    // first tooltip line (e.g. "Mon 26 Oct")
    bool highlight = false;   // e.g. today
};

// Hover-aware bar chart with an optional dashed target line and grow animation.
class BarChart : public QWidget
{
    Q_OBJECT
public:
    explicit BarChart(QWidget *parent = nullptr);

    void setBars(const QList<BarItem> &bars);
    void setRole(Role role) { m_role = role; update(); }
    void setUnit(const QString &suffix, int decimals = 0) { m_unit = suffix; m_decimals = decimals; update(); }
    void setTarget(double value, const QString &label);
    void clearTarget();
    void setEmptyMessage(const QString &text) { m_empty = text; update(); }

    QSize sizeHint() const override { return { 420, 240 }; }
    QSize minimumSizeHint() const override { return { 200, 160 }; }

protected:
    void paintEvent(QPaintEvent *) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void leaveEvent(QEvent *) override;

private:
    QRectF plotRect() const;
    QRectF barRect(int i, const QRectF &plot, double value) const;

    QList<BarItem> m_bars;
    Role m_role = Role::Accent;
    QString m_unit;
    int m_decimals = 0;
    QString m_empty = QStringLiteral("No data yet");
    bool m_hasTarget = false;
    double m_target = 0;
    QString m_targetLabel;
    int m_hover = -1;
    double m_grow = 1.0;
    QVariantAnimation *m_anim;
    double m_hi = 1, m_step = 1;
    void recomputeScale();
};
