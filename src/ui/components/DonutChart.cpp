#include "ui/components/DonutChart.h"

#include "ui/components/ChartCommon.h"

#include <QMouseEvent>
#include <QVariantAnimation>
#include <cmath>

DonutChart::DonutChart(QWidget *parent) : QWidget(parent)
{
    setMouseTracking(true);
    m_anim = new QVariantAnimation(this);
    m_anim->setDuration(0);
    m_anim->setStartValue(0.0);
    m_anim->setEndValue(1.0);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_sweep = v.toDouble();
        update();
    });
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, qOverload<>(&QWidget::update));
}

void DonutChart::setSlices(const QList<DonutSlice> &slices)
{
    m_slices = slices;
    m_hover = -1;
    m_anim->stop();
    if (isVisible())
        m_anim->start();
    else {
        m_sweep = 1.0;
        update();
    }
}

void DonutChart::setCenterText(const QString &big, const QString &small)
{
    m_big = big;
    m_small = small;
    update();
}

QRectF DonutChart::ringRect(double *thickness) const
{
    const double side = qMin(width(), height());
    const double t = qMax(10.0, side * 0.11);
    if (thickness) *thickness = t;
    return QRectF((width() - side) / 2 + t / 2 + 2, (height() - side) / 2 + t / 2 + 2, side - t - 4, side - t - 4);
}

void DonutChart::paintEvent(QPaintEvent *)
{
    const Palette &pal = ThemeManager::instance().palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    double t = 0;
    const QRectF r = ringRect(&t);

    double total = 0;
    for (const DonutSlice &s : m_slices) total += qMax(0.0, s.value);

    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(pal.surfaceAlt, t, Qt::SolidLine, Qt::FlatCap));
    p.drawEllipse(r);

    if (total > 0) {
        double start = 90.0;                         // 12 o'clock, clockwise
        const double gap = m_slices.size() > 1 ? 2.5 : 0.0;
        for (int i = 0; i < m_slices.size(); ++i) {
            const double span = qMax(0.0, m_slices[i].value) / total * 360.0 * m_sweep;
            if (span <= 0.01) continue;
            QColor c = pal.color(m_slices[i].role);
            const double w = (i == m_hover) ? t + 4 : t;
            p.setPen(QPen(c, w, Qt::SolidLine, Qt::FlatCap));
            p.drawArc(r, int((start - gap / 2) * 16), int(-(span - gap) * 16));
            start -= span;
        }
    }

    const QRectF inner = r.adjusted(t, t, -t, -t);
    if (total <= 0 && m_big.isEmpty()) {
        p.setPen(pal.textFaint);
        p.drawText(inner, Qt::AlignCenter | Qt::TextWordWrap, m_empty);
        return;
    }
    QFont f = font();
    f.setBold(true);
    f.setPixelSize(qMax(12, int(inner.width() * 0.22)));
    p.setFont(f);
    p.setPen(pal.text);
    const bool hasSmall = !m_small.isEmpty();
    p.drawText(hasSmall ? QRectF(inner.left(), inner.top(), inner.width(), inner.height() * 0.55) : inner,
               hasSmall ? Qt::AlignHCenter | Qt::AlignBottom : Qt::AlignCenter, m_big);
    if (hasSmall) {
        QFont s = font();
        s.setPixelSize(qMax(10, int(inner.width() * 0.1)));
        p.setFont(s);
        p.setPen(pal.textMuted);
        p.drawText(QRectF(inner.left(), inner.top() + inner.height() * 0.57, inner.width(), inner.height() * 0.3),
                   Qt::AlignHCenter | Qt::AlignTop, m_small);
    }

    if (m_hover >= 0 && m_hover < m_slices.size() && total > 0) {
        const double pct = m_slices[m_hover].value / total * 100.0;
        chart::drawTooltip(p, mapFromGlobal(QCursor::pos()), rect(),
                           { m_slices[m_hover].label, QString::number(pct, 'f', 0) + QStringLiteral("%") }, pal);
    }
}

void DonutChart::mouseMoveEvent(QMouseEvent *e)
{
    double t = 0;
    const QRectF r = ringRect(&t);
    const QPointF c = r.center();
    const double dx = e->position().x() - c.x(), dy = c.y() - e->position().y();
    const double dist = std::sqrt(dx * dx + dy * dy);
    int hit = -1;
    if (dist >= r.width() / 2 - t && dist <= r.width() / 2 + t) {
        double ang = std::atan2(dx, dy) * 180.0 / M_PI;      // 0 at 12 o'clock, clockwise
        if (ang < 0) ang += 360;
        double total = 0;
        for (const DonutSlice &s : m_slices) total += qMax(0.0, s.value);
        double acc = 0;
        for (int i = 0; i < m_slices.size() && total > 0; ++i) {
            acc += qMax(0.0, m_slices[i].value) / total * 360.0;
            if (ang <= acc) { hit = i; break; }
        }
    }
    if (hit != m_hover) {
        m_hover = hit;
        update();
    }
}

void DonutChart::leaveEvent(QEvent *)
{
    m_hover = -1;
    update();
}
