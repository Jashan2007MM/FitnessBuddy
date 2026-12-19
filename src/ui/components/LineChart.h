#pragma once

#include "ui/ThemeManager.h"

#include <QDate>
#include <QList>
#include <QWidget>

class QVariantAnimation;

struct ChartPoint {
    QDate date;
    double value = 0;
};

// Interactive date-based line chart: gradient area, hover crosshair + tooltip,
// optional reference (target) line and a left-to-right reveal animation.
class LineChart : public QWidget
{
    Q_OBJECT
public:
    explicit LineChart(QWidget *parent = nullptr);

    void setPoints(const QList<ChartPoint> &points);
    void setRole(Role role) { m_role = role; update(); }
    void setUnit(const QString &suffix, int decimals = 1) { m_unit = suffix; m_decimals = decimals; update(); }
    void setReference(double value, const QString &label, Role role = Role::Success);
    void clearReference();
    void setEmptyMessage(const QString &text) { m_empty = text; update(); }
    int pointCount() const { return m_points.size(); }

    QSize sizeHint() const override { return { 520, 260 }; }
    QSize minimumSizeHint() const override { return { 200, 160 }; }

protected:
    void paintEvent(QPaintEvent *) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void leaveEvent(QEvent *) override;

private:
    QRectF plotRect() const;
    QPointF toPixel(const ChartPoint &pt, const QRectF &plot) const;

    QList<ChartPoint> m_points;
    Role m_role = Role::Accent;
    QString m_unit;
    int m_decimals = 1;
    QString m_empty = QStringLiteral("No data yet");
    bool m_hasRef = false;
    double m_refValue = 0;
    QString m_refLabel;
    Role m_refRole = Role::Success;
    int m_hover = -1;
    double m_reveal = 1.0;
    QVariantAnimation *m_anim;
    double m_lo = 0, m_hi = 1, m_step = 1;
    qint64 m_minDay = 0, m_maxDay = 1;
    void recomputeScale();
};
