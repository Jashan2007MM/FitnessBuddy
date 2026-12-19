#include "ui/components/MonthCalendar.h"

#include "ui/IconProvider.h"
#include "ui/ThemeManager.h"

#include <QLocale>
#include <QMouseEvent>
#include <QPainter>

MonthCalendar::MonthCalendar(QWidget *parent) : QWidget(parent)
{
    setMouseTracking(true);
    m_selected = QDate::currentDate();
    m_month = QDate(m_selected.year(), m_selected.month(), 1);
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, qOverload<>(&QWidget::update));
}

void MonthCalendar::setSelectedDate(const QDate &d, bool followMonth)
{
    m_selected = d;
    if (followMonth && (d.year() != m_month.year() || d.month() != m_month.month()))
        setMonth(d);
    update();
}

void MonthCalendar::setMonth(const QDate &any)
{
    const QDate first(any.year(), any.month(), 1);
    if (first == m_month) return;
    m_month = first;
    update();
    emit monthChanged(m_month);
}

void MonthCalendar::setMarkers(const QMap<QDate, int> &markers)
{
    m_markers = markers;
    update();
}

QDate MonthCalendar::gridStart() const
{
    return m_month.addDays(-(m_month.dayOfWeek() - 1));       // Monday-first
}

QRectF MonthCalendar::cellRect(int index) const
{
    const double w = width() / 7.0;
    const double h = (height() - kHeader - kWeekdays) / 6.0;
    return QRectF((index % 7) * w, kHeader + kWeekdays + (index / 7) * h, w, h);
}

QDate MonthCalendar::dateAt(const QPointF &pos) const
{
    for (int i = 0; i < 42; ++i)
        if (cellRect(i).contains(pos))
            return gridStart().addDays(i);
    return {};
}

void MonthCalendar::paintEvent(QPaintEvent *)
{
    const Palette &pal = ThemeManager::instance().palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QLocale en(QLocale::English);

    // header
    QFont hf = font();
    hf.setBold(true);
    hf.setPixelSize(15);
    p.setFont(hf);
    p.setPen(pal.text);
    p.drawText(QRectF(0, 0, width(), kHeader), Qt::AlignCenter, en.toString(m_month, QStringLiteral("MMMM yyyy")));
    p.drawPixmap(prevRect().center() - QPointF(8, 8), IconProvider::pixmap(Icon::ChevronLeft, pal.textMuted, 16));
    p.drawPixmap(nextRect().center() - QPointF(8, 8), IconProvider::pixmap(Icon::ChevronRight, pal.textMuted, 16));

    // weekday labels
    QFont wf = font();
    wf.setPixelSize(11);
    wf.setBold(true);
    p.setFont(wf);
    p.setPen(pal.textFaint);
    const double cw = width() / 7.0;
    for (int d = 0; d < 7; ++d)
        p.drawText(QRectF(d * cw, kHeader, cw, kWeekdays), Qt::AlignCenter,
                   en.dayName(d + 1, QLocale::ShortFormat).left(3).toUpper());

    QFont nf = font();
    nf.setPixelSize(13);
    const QDate today = QDate::currentDate();
    const QDate start = gridStart();
    for (int i = 0; i < 42; ++i) {
        const QDate d = start.addDays(i);
        const QRectF cell = cellRect(i);
        const bool inMonth = d.month() == m_month.month();
        const bool sel = d == m_selected;
        const QPointF c = cell.center() - QPointF(0, 3);
        const double rad = qMin(cell.width(), cell.height()) / 2 - 4;

        if (sel) {
            p.setPen(Qt::NoPen);
            p.setBrush(pal.accent);
            p.drawEllipse(c, rad, rad);
        } else if (d == m_hover) {
            p.setPen(Qt::NoPen);
            p.setBrush(pal.surfaceAlt);
            p.drawEllipse(c, rad, rad);
        } else if (d == today) {
            p.setPen(QPen(pal.accent, 1.6));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(c, rad, rad);
        }

        QFont f = nf;
        f.setBold(sel || d == today);
        p.setFont(f);
        p.setPen(sel ? pal.onAccent : (d == today ? pal.accent : (inMonth ? pal.text : pal.textFaint)));
        p.drawText(QRectF(c.x() - rad, c.y() - rad, rad * 2, rad * 2), Qt::AlignCenter, QString::number(d.day()));

        const int flags = m_markers.value(d, 0);
        if (flags) {
            const Role roles[] = { Role::Calories, Role::Water, Role::Workout, Role::Accent };
            const int bits[] = { Meals, Water, Workout, Weight };
            int n = 0;
            for (int b : bits) if (flags & b) ++n;
            double x = cell.center().x() - (n * 6 - 2) / 2.0;
            const double y = c.y() + rad + 3;
            p.setPen(Qt::NoPen);
            for (int k = 0; k < 4; ++k) {
                if (!(flags & bits[k])) continue;
                QColor dot = pal.color(roles[k]);
                if (!inMonth) dot.setAlpha(110);
                p.setBrush(sel ? pal.color(roles[k]) : dot);
                p.drawEllipse(QPointF(x + 2, y), 2.2, 2.2);
                x += 6;
            }
        }
    }
}

void MonthCalendar::mousePressEvent(QMouseEvent *e)
{
    if (e->button() != Qt::LeftButton) return;
    const QPointF pos = e->position();
    if (prevRect().contains(pos)) { setMonth(m_month.addMonths(-1)); return; }
    if (nextRect().contains(pos)) { setMonth(m_month.addMonths(1)); return; }
    const QDate d = dateAt(pos);
    if (d.isValid()) {
        m_selected = d;
        if (d.month() != m_month.month())
            setMonth(d);
        update();
        emit dateSelected(d);
    }
}

void MonthCalendar::mouseMoveEvent(QMouseEvent *e)
{
    const QDate d = dateAt(e->position());
    if (d != m_hover) {
        m_hover = d;
        setCursor(d.isValid() || prevRect().contains(e->position()) || nextRect().contains(e->position())
                      ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }
}

void MonthCalendar::leaveEvent(QEvent *)
{
    m_hover = QDate();
    update();
}
