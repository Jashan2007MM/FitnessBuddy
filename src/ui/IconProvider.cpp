#include "ui/IconProvider.h"

#include <QGuiApplication>
#include <QHash>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QSvgRenderer>

namespace {

// Feather-style path data (MIT licensed shapes, re-drawn here as plain strokes).
const char *body(Icon icon)
{
    switch (icon) {
    case Icon::Home:
        return "<path d='M3 9l9-7 9 7v11a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z'/><polyline points='9 22 9 12 15 12 15 22'/>";
    case Icon::User:
        return "<path d='M20 21v-2a4 4 0 0 0-4-4H8a4 4 0 0 0-4 4v2'/><circle cx='12' cy='7' r='4'/>";
    case Icon::Target:
        return "<circle cx='12' cy='12' r='10'/><circle cx='12' cy='12' r='6'/><circle cx='12' cy='12' r='2'/>";
    case Icon::Zap:
        return "<polygon points='13 2 3 14 12 14 11 22 21 10 12 10 13 2'/>";
    case Icon::Droplet:
        return "<path d='M12 2.69l5.66 5.66a8 8 0 1 1-11.31 0z'/>";
    case Icon::Coffee:
        return "<path d='M18 8h1a4 4 0 0 1 0 8h-1'/><path d='M2 8h16v9a4 4 0 0 1-4 4H6a4 4 0 0 1-4-4V8z'/>"
               "<line x1='6' y1='1' x2='6' y2='4'/><line x1='10' y1='1' x2='10' y2='4'/><line x1='14' y1='1' x2='14' y2='4'/>";
    case Icon::Dumbbell:
        return "<path d='M6.5 6.5v11'/><path d='M17.5 6.5v11'/><path d='M3.5 9v6'/><path d='M20.5 9v6'/><path d='M6.5 12h11'/>";
    case Icon::TrendingUp:
        return "<polyline points='23 6 13.5 15.5 8.5 10.5 1 18'/><polyline points='17 6 23 6 23 12'/>";
    case Icon::Calendar:
        return "<rect x='3' y='4' width='18' height='18' rx='2' ry='2'/><line x1='16' y1='2' x2='16' y2='6'/>"
               "<line x1='8' y1='2' x2='8' y2='6'/><line x1='3' y1='10' x2='21' y2='10'/>";
    case Icon::Sliders:
        return "<line x1='4' y1='21' x2='4' y2='14'/><line x1='4' y1='10' x2='4' y2='3'/><line x1='12' y1='21' x2='12' y2='12'/>"
               "<line x1='12' y1='8' x2='12' y2='3'/><line x1='20' y1='21' x2='20' y2='16'/><line x1='20' y1='12' x2='20' y2='3'/>"
               "<line x1='1' y1='14' x2='7' y2='14'/><line x1='9' y1='8' x2='15' y2='8'/><line x1='17' y1='16' x2='23' y2='16'/>";
    case Icon::LogOut:
        return "<path d='M9 21H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h4'/><polyline points='16 17 21 12 16 7'/><line x1='21' y1='12' x2='9' y2='12'/>";
    case Icon::Plus:
        return "<line x1='12' y1='5' x2='12' y2='19'/><line x1='5' y1='12' x2='19' y2='12'/>";
    case Icon::Trash:
        return "<polyline points='3 6 5 6 21 6'/><path d='M19 6l-1 14a2 2 0 0 1-2 2H8a2 2 0 0 1-2-2L5 6'/>"
               "<path d='M10 11v6'/><path d='M14 11v6'/><path d='M9 6V4a1 1 0 0 1 1-1h4a1 1 0 0 1 1 1v2'/>";
    case Icon::Edit:
        return "<path d='M12 20h9'/><path d='M16.5 3.5a2.121 2.121 0 0 1 3 3L7 19l-4 1 1-4L16.5 3.5z'/>";
    case Icon::Check:
        return "<polyline points='20 6 9 17 4 12'/>";
    case Icon::ChevronLeft:
        return "<polyline points='15 18 9 12 15 6'/>";
    case Icon::ChevronRight:
        return "<polyline points='9 18 15 12 9 6'/>";
    case Icon::Sun:
        return "<circle cx='12' cy='12' r='5'/><line x1='12' y1='1' x2='12' y2='3'/><line x1='12' y1='21' x2='12' y2='23'/>"
               "<line x1='4.22' y1='4.22' x2='5.64' y2='5.64'/><line x1='18.36' y1='18.36' x2='19.78' y2='19.78'/>"
               "<line x1='1' y1='12' x2='3' y2='12'/><line x1='21' y1='12' x2='23' y2='12'/>"
               "<line x1='4.22' y1='19.78' x2='5.64' y2='18.36'/><line x1='18.36' y1='5.64' x2='19.78' y2='4.22'/>";
    case Icon::Moon:
        return "<path d='M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z'/>";
    case Icon::Monitor:
        return "<rect x='2' y='3' width='20' height='14' rx='2' ry='2'/><line x1='8' y1='21' x2='16' y2='21'/><line x1='12' y1='17' x2='12' y2='21'/>";
    case Icon::Eye:
        return "<path d='M1 12s4-8 11-8 11 8 11 8-4 8-11 8-11-8-11-8z'/><circle cx='12' cy='12' r='3'/>";
    case Icon::EyeOff:
        return "<path d='M17.94 17.94A10.07 10.07 0 0 1 12 20c-7 0-11-8-11-8a18.45 18.45 0 0 1 5.06-5.94M9.9 4.24A9.12 9.12 0 0 1 12 4c7 0 11 8 11 8a18.5 18.5 0 0 1-2.16 3.19m-6.72-1.07a3 3 0 1 1-4.24-4.24'/>"
               "<line x1='1' y1='1' x2='23' y2='23'/>";
    case Icon::Flame:
        return "<path d='M12 2c.5 3.5 4 5.2 4 9.2A4 4 0 0 1 12 15a4 4 0 0 1-4-3.8c0-1.6.8-2.7 1.7-3.6C10.3 9.4 11 10 11.5 10c.9-2 .5-5.2.5-8z'/>"
               "<path d='M7.5 14a5.5 5.5 0 1 0 9 0'/>";
    case Icon::Scale:
        return "<rect x='3' y='3' width='18' height='18' rx='3'/><path d='M8 9a4 4 0 0 1 8 0'/><line x1='12' y1='9' x2='14.5' y2='6.8'/>";
    case Icon::Lock:
        return "<rect x='3' y='11' width='18' height='11' rx='2' ry='2'/><path d='M7 11V7a5 5 0 0 1 10 0v4'/>";
    case Icon::Mail:
        return "<path d='M4 4h16a2 2 0 0 1 2 2v12a2 2 0 0 1-2 2H4a2 2 0 0 1-2-2V6a2 2 0 0 1 2-2z'/><polyline points='22,6 12,13 2,6'/>";
    case Icon::Download:
        return "<path d='M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4'/><polyline points='7 10 12 15 17 10'/><line x1='12' y1='15' x2='12' y2='3'/>";
    case Icon::Copy:
        return "<rect x='9' y='9' width='13' height='13' rx='2' ry='2'/><path d='M5 15H4a2 2 0 0 1-2-2V4a2 2 0 0 1 2-2h9a2 2 0 0 1 2 2v1'/>";
    case Icon::Activity:
        return "<polyline points='22 12 18 12 15 21 9 3 6 12 2 12'/>";
    case Icon::Clock:
        return "<circle cx='12' cy='12' r='10'/><polyline points='12 6 12 12 16 14'/>";
    case Icon::X:
        return "<line x1='18' y1='6' x2='6' y2='18'/><line x1='6' y1='6' x2='18' y2='18'/>";
    case Icon::Info:
        return "<circle cx='12' cy='12' r='10'/><line x1='12' y1='16' x2='12' y2='12'/><line x1='12' y1='8' x2='12.01' y2='8'/>";
    case Icon::Alert:
        return "<path d='M10.29 3.86L1.82 18a2 2 0 0 0 1.71 3h16.94a2 2 0 0 0 1.71-3L13.71 3.86a2 2 0 0 0-3.42 0z'/>"
               "<line x1='12' y1='9' x2='12' y2='13'/><line x1='12' y1='17' x2='12.01' y2='17'/>";
    case Icon::Folder:
        return "<path d='M22 19a2 2 0 0 1-2 2H4a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h5l2 3h9a2 2 0 0 1 2 2z'/>";
    case Icon::Award:
        return "<circle cx='12' cy='8' r='7'/><polyline points='8.21 13.89 7 23 12 20 17 23 15.79 13.88'/>";
    case Icon::Utensils:
        return "<path d='M5 2v7a3 3 0 0 0 3 3h0a3 3 0 0 0 3-3V2'/><line x1='8' y1='2' x2='8' y2='22'/><path d='M18 22V2c-2.5 1.5-4 4.5-4 8v4h4'/>";
    case Icon::Trophy:
        return "<path d='M8 21h8M12 17v4'/><path d='M7 4h10v5a5 5 0 0 1-10 0z'/><path d='M17 5h3v2a3 3 0 0 1-3 3'/><path d='M7 5H4v2a3 3 0 0 0 3 3'/>";
    }
    return "";
}

} // namespace

QPixmap IconProvider::pixmap(Icon icon, const QColor &color, int size)
{
    const qreal dpr = qGuiApp ? qGuiApp->devicePixelRatio() : 1.0;
    static QHash<QString, QPixmap> cache;
    const QString key = QStringLiteral("%1|%2|%3|%4").arg(int(icon)).arg(color.name(QColor::HexArgb)).arg(size).arg(dpr);
    if (const auto it = cache.constFind(key); it != cache.constEnd())
        return *it;

    const QByteArray svg = QByteArray("<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' stroke='")
        + color.name(QColor::HexRgb).toLatin1() + "' stroke-opacity='" + QByteArray::number(color.alphaF(), 'f', 3)
        + "' stroke-width='2' stroke-linecap='round' stroke-linejoin='round'>" + body(icon) + "</svg>";
    QSvgRenderer renderer(svg);
    QPixmap pm(QSize(size, size) * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    renderer.render(&p, QRectF(0, 0, size, size));
    p.end();
    cache.insert(key, pm);
    return pm;
}

QIcon IconProvider::icon(Icon icon, const QColor &color, int size)
{
    return QIcon(pixmap(icon, color, size));
}

QPixmap IconProvider::brandLogo(int size)
{
    const qreal dpr = qGuiApp ? qGuiApp->devicePixelRatio() : 1.0;
    QPixmap pm(QSize(size, size) * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#1F4E8C"));
    p.drawRoundedRect(QRectF(0, 0, size, size), size * 0.18, size * 0.18);
    const int inner = int(size * 0.62);
    const QPixmap glyph = pixmap(Icon::Activity, Qt::white, inner);
    p.drawPixmap(QPointF((size - inner) / 2.0, (size - inner) / 2.0), glyph);
    return pm;
}
