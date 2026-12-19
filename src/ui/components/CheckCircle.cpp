#include "ui/components/CheckCircle.h"

#include "ui/IconProvider.h"

#include <QPainter>

CheckCircle::CheckCircle(QWidget *parent) : QAbstractButton(parent)
{
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFixedSize(26, 26);
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, qOverload<>(&QWidget::update));
}

void CheckCircle::paintEvent(QPaintEvent *)
{
    const Palette &pal = ThemeManager::instance().palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF r = QRectF(rect()).adjusted(2, 2, -2, -2);
    const QColor c = pal.color(m_role);
    if (isChecked()) {
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawEllipse(r);
        p.drawPixmap(QPointF(r.center().x() - 7, r.center().y() - 7), IconProvider::pixmap(Icon::Check, Qt::white, 14));
    } else {
        p.setPen(QPen(m_hover ? c : pal.textFaint, 1.8));
        p.setBrush(m_hover ? QColor(c.red(), c.green(), c.blue(), 30) : Qt::NoBrush);
        p.drawEllipse(r);
    }
}
