#include "ui/components/ProgressRing.h"

#include <QEasingCurve>
#include <QPainter>
#include <QVariantAnimation>

ProgressRing::ProgressRing(QWidget *parent) : QWidget(parent)
{
    m_anim = new QVariantAnimation(this);
    m_anim->setDuration(0);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_shown = v.toDouble();
        update();
    });
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, qOverload<>(&QWidget::update));
}

void ProgressRing::setProgress(double fraction)
{
    fraction = qMax(0.0, fraction);
    if (qFuzzyCompare(fraction + 1, m_target + 1))
        return;
    m_target = fraction;
    m_anim->stop();
    if (isVisible()) {
        m_anim->setStartValue(m_shown);
        m_anim->setEndValue(m_target);
        m_anim->start();
    } else {
        m_shown = m_target;
        update();
    }
}

void ProgressRing::setCenterText(const QString &big, const QString &small)
{
    m_big = big;
    m_small = small;
    update();
}

void ProgressRing::paintEvent(QPaintEvent *)
{
    const Palette &pal = ThemeManager::instance().palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const double side = qMin(width(), height());
    const double t = qMin<double>(m_thickness, side / 5);
    const QRectF r((width() - side) / 2 + t / 2, (height() - side) / 2 + t / 2, side - t, side - t);

    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(pal.surfaceAlt, t, Qt::SolidLine, Qt::RoundCap));
    p.drawEllipse(r);

    const bool over = m_target > 1.0001;
    QColor c = pal.color(over ? Role::Warning : m_role);
    const double frac = qMin(1.0, m_shown);
    if (frac > 0.002) {
        p.setPen(QPen(c, t, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(r, 90 * 16, int(-frac * 360 * 16));
    }

    QFont f = font();
    f.setBold(true);
    f.setPixelSize(qMax(12, int(side * 0.19)));
    p.setFont(f);
    p.setPen(pal.text);
    const QRectF inner = r.adjusted(t, t, -t, -t);
    const bool hasSmall = !m_small.isEmpty();
    p.drawText(hasSmall ? QRectF(inner.left(), inner.top(), inner.width(), inner.height() * 0.58) : inner,
               (hasSmall ? Qt::AlignHCenter | Qt::AlignBottom : Qt::AlignCenter), m_big);
    if (hasSmall) {
        QFont s = font();
        s.setPixelSize(qMax(10, int(side * 0.08)));
        p.setFont(s);
        p.setPen(pal.textMuted);
        p.drawText(QRectF(inner.left(), inner.top() + inner.height() * 0.6, inner.width(), inner.height() * 0.3),
                   Qt::AlignHCenter | Qt::AlignTop, m_small);
    }
}
