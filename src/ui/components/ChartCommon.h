#pragma once

// Helpers shared by the hand-painted charts (no Qt Charts dependency, so the
// project builds on any Qt 6 install and the charts match the theme exactly).

#include "ui/ThemeManager.h"

#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QStringList>
#include <cmath>

namespace chart {

inline double niceNumber(double range, bool round)
{
    if (range <= 0) return 1;
    const double exponent = std::floor(std::log10(range));
    const double fraction = range / std::pow(10.0, exponent);
    double nice;
    if (round)
        nice = fraction < 1.5 ? 1 : fraction < 3 ? 2 : fraction < 7 ? 5 : 10;
    else
        nice = fraction <= 1 ? 1 : fraction <= 2 ? 2 : fraction <= 5 ? 5 : 10;
    return nice * std::pow(10.0, exponent);
}

struct Scale {
    double lo = 0, hi = 1, step = 0.25;
};

inline Scale niceScale(double lo, double hi, int ticks = 5)
{
    if (hi - lo < 1e-9) {
        lo -= 1;
        hi += 1;
    }
    const double range = niceNumber(hi - lo, false);
    Scale s;
    s.step = niceNumber(range / (ticks - 1), true);
    s.lo = std::floor(lo / s.step) * s.step;
    s.hi = std::ceil(hi / s.step) * s.step;
    return s;
}

inline QString formatTick(double v, double step)
{
    const int decimals = step >= 1 ? 0 : (step >= 0.1 ? 1 : 2);
    return QString::number(v, 'f', decimals);
}

// Floating tooltip card, kept inside `bounds`.
inline void drawTooltip(QPainter &p, const QPointF &anchor, const QRectF &bounds,
                        const QStringList &lines, const Palette &pal)
{
    if (lines.isEmpty()) return;
    QFont f = p.font();
    f.setPixelSize(12);
    QFont bold = f;
    bold.setBold(true);
    const QFontMetrics fm(f), fmb(bold);
    double w = 0;
    for (int i = 0; i < lines.size(); ++i)
        w = qMax(w, double((i == 0 ? fm : fmb).horizontalAdvance(lines[i])));
    const double pad = 10, lineH = 18;
    const QSizeF size(w + pad * 2, lines.size() * lineH + pad * 2 - 4);
    QPointF tl(anchor.x() + 14, anchor.y() - size.height() - 10);
    if (tl.x() + size.width() > bounds.right()) tl.setX(anchor.x() - size.width() - 14);
    if (tl.x() < bounds.left()) tl.setX(bounds.left());
    if (tl.y() < bounds.top()) tl.setY(anchor.y() + 14);
    const QRectF r(tl, size);

    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(pal.border, 1));
    p.setBrush(pal.surface);
    p.drawRoundedRect(r, 8, 8);
    for (int i = 0; i < lines.size(); ++i) {
        p.setFont(i == 0 ? f : bold);
        p.setPen(i == 0 ? pal.textMuted : pal.text);
        p.drawText(QRectF(r.left() + pad, r.top() + pad - 2 + i * lineH, w + 2, lineH),
                   Qt::AlignVCenter | Qt::AlignLeft, lines[i]);
    }
    p.restore();
}

} // namespace chart
