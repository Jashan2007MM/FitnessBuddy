#include "ui/components/NavButton.h"

#include "ui/ThemeManager.h"

#include <QPainter>

NavButton::NavButton(QWidget *parent) : QAbstractButton(parent)
{
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::TabFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, qOverload<>(&QWidget::update));
}

void NavButton::setCompact(bool compact)
{
    if (m_compact == compact) return;
    m_compact = compact;
    setToolTip(compact ? text() : QString());
    updateGeometry();
    update();
}

QSize NavButton::sizeHint() const
{
    return QSize(m_compact ? 52 : 200, 38);
}

void NavButton::paintEvent(QPaintEvent *)
{
    const Palette &pal = ThemeManager::instance().palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const QRectF r = QRectF(rect()).adjusted(2, 2, -2, -2);
    if (isChecked()) {
        p.setPen(Qt::NoPen);
        p.setBrush(pal.accentSoft);
        p.drawRoundedRect(r, 5, 5);
    } else if (m_hover || hasFocus()) {
        p.setPen(Qt::NoPen);
        p.setBrush(pal.accentSoft.lighter(150));
        p.drawRoundedRect(r, 5, 5);
    }

    const QColor fg = isChecked() ? pal.accent : pal.text;
    const int iconSize = 20;
    const QPixmap pm = IconProvider::pixmap(m_icon, fg, iconSize);
    const double iy = (height() - iconSize) / 2.0;
    if (m_compact) {
        p.drawPixmap(QPointF((width() - iconSize) / 2.0, iy), pm);
        return;
    }
    p.drawPixmap(QPointF(16, iy), pm);
    QFont f = font();
    f.setPixelSize(13);
    f.setWeight(isChecked() ? QFont::DemiBold : QFont::Normal);
    p.setFont(f);
    p.setPen(fg);
    p.drawText(QRectF(48, 0, width() - 56, height()), Qt::AlignVCenter | Qt::AlignLeft, text());
}
