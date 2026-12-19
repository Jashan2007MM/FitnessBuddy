#include "ui/components/LineChart.h"

#include "ui/components/ChartCommon.h"
#include "ui/components/UiUtils.h"

#include <QMouseEvent>
#include <QVariantAnimation>
#include <algorithm>

LineChart::LineChart(QWidget *parent) : QWidget(parent)
{
    setMouseTracking(true);
    setMinimumHeight(180);
    m_anim = new QVariantAnimation(this);
    m_anim->setDuration(0);
    m_anim->setStartValue(0.0);
    m_anim->setEndValue(1.0);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_reveal = v.toDouble();
        update();
    });
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, qOverload<>(&QWidget::update));
}

void LineChart::setPoints(const QList<ChartPoint> &points)
{
    m_points = points;
    std::sort(m_points.begin(), m_points.end(),
              [](const ChartPoint &a, const ChartPoint &b) { return a.date < b.date; });
    m_hover = -1;
    recomputeScale();
    m_anim->stop();
    if (isVisible() && m_points.size() > 1)
        m_anim->start();
    else {
        m_reveal = 1.0;
        update();
    }
}

void LineChart::setReference(double value, const QString &label, Role role)
{
    m_hasRef = true;
    m_refValue = value;
    m_refLabel = label;
    m_refRole = role;
    recomputeScale();
    update();
}

void LineChart::clearReference()
{
    m_hasRef = false;
    recomputeScale();
    update();
}

void LineChart::recomputeScale()
{
    if (m_points.isEmpty()) {
        m_lo = 0; m_hi = 1; m_step = 0.25;
        return;
    }
    double lo = m_points.first().value, hi = lo;
    for (const ChartPoint &p : m_points) {
        lo = qMin(lo, p.value);
        hi = qMax(hi, p.value);
    }
    if (m_hasRef) {
        lo = qMin(lo, m_refValue);
        hi = qMax(hi, m_refValue);
    }
    const double pad = qMax(0.5, (hi - lo) * 0.12);
    const chart::Scale s = chart::niceScale(lo - pad, hi + pad, 5);
    m_lo = s.lo; m_hi = s.hi; m_step = s.step;
    m_minDay = m_points.first().date.toJulianDay();
    m_maxDay = m_points.last().date.toJulianDay();
}

QRectF LineChart::plotRect() const
{
    return QRectF(48, 12, width() - 48 - 16, height() - 12 - 30);
}

QPointF LineChart::toPixel(const ChartPoint &pt, const QRectF &plot) const
{
    double fx = 0.5;
    if (m_maxDay > m_minDay)
        fx = double(pt.date.toJulianDay() - m_minDay) / double(m_maxDay - m_minDay);
    const double fy = (pt.value - m_lo) / (m_hi - m_lo);
    // Keep the first/last point off the very edge so markers aren't clipped.
    const double inset = 8;
    return { plot.left() + inset + fx * (plot.width() - 2 * inset), plot.bottom() - fy * plot.height() };
}

void LineChart::paintEvent(QPaintEvent *)
{
    const Palette &pal = ThemeManager::instance().palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QFont small = font();
    small.setPixelSize(11);
    p.setFont(small);

    if (m_points.isEmpty()) {
        p.setPen(pal.textFaint);
        QFont f = font();
        f.setPixelSize(13);
        p.setFont(f);
        p.drawText(rect(), Qt::AlignCenter, m_empty);
        return;
    }

    const QRectF plot = plotRect();
    const QColor line = pal.color(m_role);

    // grid + y labels
    for (double v = m_lo; v <= m_hi + m_step * 0.01; v += m_step) {
        const double y = plot.bottom() - (v - m_lo) / (m_hi - m_lo) * plot.height();
        p.setPen(QPen(pal.grid, 1));
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        p.setPen(pal.textFaint);
        p.drawText(QRectF(0, y - 9, plot.left() - 8, 18), Qt::AlignRight | Qt::AlignVCenter, chart::formatTick(v, m_step));
    }

    // x labels
    {
        const int maxLabels = qMax(2, int(plot.width() / 84));
        const int n = m_points.size();
        QList<int> idx;
        if (n <= maxLabels) {
            for (int i = 0; i < n; ++i) idx << i;
        } else {
            for (int k = 0; k < maxLabels; ++k)
                idx << qRound(double(k) * (n - 1) / (maxLabels - 1));
        }
        p.setPen(pal.textFaint);
        for (int i : idx) {
            const QPointF px = toPixel(m_points[i], plot);
            p.drawText(QRectF(px.x() - 36, plot.bottom() + 6, 72, 18), Qt::AlignHCenter | Qt::AlignTop,
                       ui::dateShort(m_points[i].date));
        }
    }

    // reference line
    if (m_hasRef && m_refValue >= m_lo && m_refValue <= m_hi) {
        const double y = plot.bottom() - (m_refValue - m_lo) / (m_hi - m_lo) * plot.height();
        const QColor rc = pal.color(m_refRole);
        p.setPen(QPen(rc, 1.5, Qt::DashLine));
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        p.setPen(rc);
        p.drawText(QRectF(plot.left() + 6, y - 18, plot.width() - 12, 16), Qt::AlignRight | Qt::AlignBottom, m_refLabel);
    }

    // reveal animation clip
    p.save();
    p.setClipRect(QRectF(0, 0, plot.left() + 8 + m_reveal * (plot.width() + 8), height()));

    QList<QPointF> px;
    px.reserve(m_points.size());
    for (const ChartPoint &pt : m_points)
        px << toPixel(pt, plot);

    if (px.size() > 1) {
        QPainterPath path(px.first());
        for (int i = 1; i < px.size(); ++i)
            path.lineTo(px[i]);
        QPainterPath area = path;
        area.lineTo(px.last().x(), plot.bottom());
        area.lineTo(px.first().x(), plot.bottom());
        area.closeSubpath();
        QColor fill = line;
        fill.setAlpha(pal.dark ? 50 : 28);
        p.fillPath(area, fill);          // flat, light fill - no gradient
        p.setPen(QPen(line, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(path);
    }

    const bool dots = px.size() <= 45;
    for (int i = 0; i < px.size(); ++i) {
        if (!dots && i != px.size() - 1) continue;
        p.setPen(QPen(pal.surface, 2));
        p.setBrush(line);
        p.drawEllipse(px[i], 4.0, 4.0);
    }
    p.restore();

    // hover
    if (m_hover >= 0 && m_hover < px.size()) {
        const QPointF h = px[m_hover];
        p.setPen(QPen(pal.textFaint, 1, Qt::DashLine));
        p.drawLine(QPointF(h.x(), plot.top()), QPointF(h.x(), plot.bottom()));
        p.setPen(QPen(pal.surface, 2.5));
        p.setBrush(line);
        p.drawEllipse(h, 6.0, 6.0);

        QStringList lines;
        lines << ui::dateLong(m_points[m_hover].date).section(QLatin1String(", "), 1);
        QString v = ui::num(m_points[m_hover].value, m_decimals) + m_unit;
        if (m_hover > 0) {
            const double d = m_points[m_hover].value - m_points[m_hover - 1].value;
            if (qAbs(d) > 0.0001)
                v += QStringLiteral("   (%1%2)").arg(d > 0 ? QStringLiteral("+") : QString()).arg(ui::num(d, m_decimals));
        }
        lines << v;
        chart::drawTooltip(p, h, rect(), lines, pal);
    }
}

void LineChart::mouseMoveEvent(QMouseEvent *e)
{
    if (m_points.isEmpty()) return;
    const QRectF plot = plotRect();
    int best = -1;
    double bestDist = 1e9;
    for (int i = 0; i < m_points.size(); ++i) {
        const double d = qAbs(toPixel(m_points[i], plot).x() - e->position().x());
        if (d < bestDist) { bestDist = d; best = i; }
    }
    if (best != m_hover) {
        m_hover = best;
        update();
    }
}

void LineChart::leaveEvent(QEvent *)
{
    m_hover = -1;
    update();
}
