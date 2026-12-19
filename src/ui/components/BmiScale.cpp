#include "ui/components/BmiScale.h"

#include "ui/ThemeManager.h"

#include <QPainter>
#include <QPainterPath>

namespace {
constexpr double kMin = 15.0, kMax = 40.0;
}

BmiScale::BmiScale(QWidget *parent) : QWidget(parent)
{
    setFixedHeight(84);
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, qOverload<>(&QWidget::update));
}

void BmiScale::setBmi(double bmi)
{
    m_bmi = bmi;
    update();
}

void BmiScale::paintEvent(QPaintEvent *)
{
    const Palette &pal = ThemeManager::instance().palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const double left = 8, right = width() - 8;
    const double barTop = 34, barH = 14;
    auto xFor = [&](double v) { return left + (qBound(kMin, v, kMax) - kMin) / (kMax - kMin) * (right - left); };

    struct Seg { double from, to; QColor c; const char *name; };
    const Seg segs[] = {
        { kMin, 18.5, pal.info, "Under" },
        { 18.5, 25.0, pal.success, "Healthy" },
        { 25.0, 30.0, pal.warning, "Over" },
        { 30.0, kMax, pal.danger, "Obese" },
    };

    QFont small = font();
    small.setPixelSize(11);
    p.setFont(small);

    for (int i = 0; i < 4; ++i) {
        QRectF r(xFor(segs[i].from) + (i ? 1.5 : 0), barTop, xFor(segs[i].to) - xFor(segs[i].from) - (i ? 1.5 : 0) - (i < 3 ? 1.5 : 0), barH);
        QPainterPath path;
        path.setFillRule(Qt::WindingFill);   // overlapping pieces must UNITE, not cancel out
        const double rad = barH / 2;
        if (i == 0)
            path.addRoundedRect(r, rad, rad);
        else if (i == 3)
            path.addRoundedRect(r, rad, rad);
        else
            path.addRect(r);
        if (i == 0) path.addRect(QRectF(r.center().x(), r.top(), r.width() / 2, r.height()));
        if (i == 3) path.addRect(QRectF(r.left(), r.top(), r.width() / 2, r.height()));
        QColor c = segs[i].c;
        c.setAlpha(m_bmi > 0 && m_bmi >= segs[i].from && m_bmi < segs[i].to ? 255 : (pal.dark ? 120 : 140));
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawPath(path);
        p.setPen(pal.textFaint);
        p.drawText(QRectF(xFor(segs[i].from), barTop + barH + 6, xFor(segs[i].to) - xFor(segs[i].from), 16),
                   Qt::AlignHCenter | Qt::AlignTop, QString::fromLatin1(segs[i].name));
    }

    if (m_bmi > 0) {
        const double x = xFor(m_bmi);
        p.setPen(QPen(pal.surface, 3));
        p.setBrush(pal.text);
        p.drawEllipse(QPointF(x, barTop + barH / 2), 8.0, 8.0);
        QFont f = font();
        f.setBold(true);
        f.setPixelSize(13);
        p.setFont(f);
        p.setPen(pal.text);
        const double tw = 46;
        const double tx = qBound(left, x - tw / 2, right - tw);
        p.drawText(QRectF(tx, 4, tw, 20), Qt::AlignCenter, QString::number(m_bmi, 'f', 1));
    }
}
