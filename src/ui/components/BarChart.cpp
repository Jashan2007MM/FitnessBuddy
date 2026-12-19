#include "ui/components/BarChart.h"

#include "ui/components/ChartCommon.h"
#include "ui/components/UiUtils.h"

#include <QMouseEvent>
#include <QVariantAnimation>

BarChart::BarChart(QWidget *parent) : QWidget(parent)
{
    setMouseTracking(true);
    setMinimumHeight(170);
    m_anim = new QVariantAnimation(this);
    m_anim->setDuration(0);
    m_anim->setStartValue(0.0);
    m_anim->setEndValue(1.0);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_grow = v.toDouble();
        update();
    });
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, qOverload<>(&QWidget::update));
}

void BarChart::setBars(const QList<BarItem> &bars)
{
    m_bars = bars;
    m_hover = -1;
    recomputeScale();
    m_anim->stop();
    if (isVisible())
        m_anim->start();
    else {
        m_grow = 1.0;
        update();
    }
}

void BarChart::setTarget(double value, const QString &label)
{
    m_hasTarget = value > 0;
    m_target = value;
    m_targetLabel = label;
    recomputeScale();
    update();
}

void BarChart::clearTarget()
{
    m_hasTarget = false;
    recomputeScale();
    update();
}

void BarChart::recomputeScale()
{
    double hi = 0;
    for (const BarItem &b : m_bars)
        hi = qMax(hi, b.value);
    if (m_hasTarget)
        hi = qMax(hi, m_target);
    if (hi <= 0)
        hi = 1;
    const chart::Scale s = chart::niceScale(0, hi * 1.08, 5);
    m_hi = s.hi;
    m_step = s.step;
}

QRectF BarChart::plotRect() const
{
    return QRectF(48, 10, width() - 48 - 10, height() - 10 - 28);
}

QRectF BarChart::barRect(int i, const QRectF &plot, double value) const
{
    const double slot = plot.width() / qMax(1, int(m_bars.size()));
    const double w = qMin(46.0, slot * 0.58);
    const double h = value / m_hi * plot.height() * m_grow;
    return QRectF(plot.left() + slot * i + (slot - w) / 2, plot.bottom() - h, w, h);
}

void BarChart::paintEvent(QPaintEvent *)
{
    const Palette &pal = ThemeManager::instance().palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QFont small = font();
    small.setPixelSize(11);
    p.setFont(small);

    bool any = false;
    for (const BarItem &b : m_bars) any = any || b.value > 0;
    if (m_bars.isEmpty() || (!any && !m_hasTarget)) {
        p.setPen(pal.textFaint);
        QFont f = font();
        f.setPixelSize(13);
        p.setFont(f);
        p.drawText(rect(), Qt::AlignCenter, m_empty);
        return;
    }

    const QRectF plot = plotRect();
    for (double v = 0; v <= m_hi + m_step * 0.01; v += m_step) {
        const double y = plot.bottom() - v / m_hi * plot.height();
        p.setPen(QPen(pal.grid, 1));
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        p.setPen(pal.textFaint);
        p.drawText(QRectF(0, y - 9, plot.left() - 8, 18), Qt::AlignRight | Qt::AlignVCenter, chart::formatTick(v, m_step));
    }

    const double slot = plot.width() / qMax(1, int(m_bars.size()));
    const QColor base = pal.color(m_role);
    for (int i = 0; i < m_bars.size(); ++i) {
        const BarItem &b = m_bars[i];
        p.setPen(m_bars[i].highlight ? pal.text : pal.textFaint);
        p.drawText(QRectF(plot.left() + slot * i, plot.bottom() + 6, slot, 18), Qt::AlignHCenter | Qt::AlignTop, b.label);

        QRectF r = barRect(i, plot, b.value);
        QColor c = base;
        if (!b.highlight && i != m_hover)
            c.setAlpha(pal.dark ? 175 : 190);
        if (r.height() < 3) {
            // zero value: a small stub keeps the slot readable
            p.setPen(Qt::NoPen);
            p.setBrush(pal.grid);
            p.drawRoundedRect(QRectF(r.left(), plot.bottom() - 3, r.width(), 3), 1.5, 1.5);
            continue;
        }
        QPainterPath path;
        const double rad = qMin(7.0, r.width() / 2);
        path.moveTo(r.left(), r.bottom());
        path.lineTo(r.left(), r.top() + rad);
        path.quadTo(r.left(), r.top(), r.left() + rad, r.top());
        path.lineTo(r.right() - rad, r.top());
        path.quadTo(r.right(), r.top(), r.right(), r.top() + rad);
        path.lineTo(r.right(), r.bottom());
        path.closeSubpath();
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawPath(path);
    }

    if (m_hasTarget && m_target <= m_hi) {
        const double y = plot.bottom() - m_target / m_hi * plot.height();
        const QColor tc = pal.color(Role::Success);
        p.setPen(QPen(tc, 1.5, Qt::DashLine));
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        p.setPen(tc);
        p.drawText(QRectF(plot.left() + 6, y - 18, plot.width() - 12, 16), Qt::AlignRight | Qt::AlignBottom, m_targetLabel);
    }

    if (m_hover >= 0 && m_hover < m_bars.size()) {
        const BarItem &b = m_bars[m_hover];
        const QRectF r = barRect(m_hover, plot, b.value);
        chart::drawTooltip(p, QPointF(r.center().x(), r.top()), rect(),
                           { b.tooltip.isEmpty() ? b.label : b.tooltip, ui::num(b.value, m_decimals) + m_unit }, pal);
    }
}

void BarChart::mouseMoveEvent(QMouseEvent *e)
{
    if (m_bars.isEmpty()) return;
    const QRectF plot = plotRect();
    int idx = -1;
    if (e->position().x() >= plot.left() && e->position().x() <= plot.right())
        idx = int((e->position().x() - plot.left()) / (plot.width() / m_bars.size()));
    if (idx >= m_bars.size()) idx = -1;
    if (idx != m_hover) {
        m_hover = idx;
        update();
    }
}

void BarChart::leaveEvent(QEvent *)
{
    m_hover = -1;
    update();
}
