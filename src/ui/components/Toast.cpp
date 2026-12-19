#include "ui/components/Toast.h"

#include "ui/IconProvider.h"
#include "ui/ThemeManager.h"

#include <QFontMetrics>
#include <QPainter>
#include <QPropertyAnimation>
#include <QTimer>

Toast::Toast(QWidget *window, const QString &text, Kind kind)
    : QWidget(window), m_text(text), m_kind(kind)
{
    setAttribute(Qt::WA_TransparentForMouseEvents, false);
    setCursor(Qt::PointingHandCursor);
    setObjectName(QStringLiteral("Toast"));

    QFont f = font();
    f.setPixelSize(14);
    f.setWeight(QFont::Medium);
    setFont(f);
    const int textW = qMin(QFontMetrics(f).horizontalAdvance(text), qMax(200, window->width() - 160));
    resize(textW + 28 + 44, 48);
    move((window->width() - width()) / 2, window->height() - height() - 28);
    QWidget::show();
    raise();

    auto *in = new QPropertyAnimation(this, "opacity", this);
    in->setDuration(180);
    in->setStartValue(0.0);
    in->setEndValue(1.0);
    in->start(QAbstractAnimation::DeleteWhenStopped);
    QTimer::singleShot(kind == Kind::Error ? 4200 : 2600, this, &Toast::dismiss);
}

void Toast::show(QWidget *anchor, const QString &text, Kind kind)
{
    if (!anchor) return;
    QWidget *win = anchor->window();
    const auto old = win->findChildren<Toast *>(QString(), Qt::FindDirectChildrenOnly);
    for (Toast *t : old) {
        t->hide();
        t->deleteLater();
    }
    new Toast(win, text, kind);
}

void Toast::dismiss()
{
    if (m_closing) return;
    m_closing = true;
    auto *out = new QPropertyAnimation(this, "opacity", this);
    out->setDuration(220);
    out->setStartValue(m_opacity);
    out->setEndValue(0.0);
    connect(out, &QPropertyAnimation::finished, this, &QWidget::deleteLater);
    out->start(QAbstractAnimation::DeleteWhenStopped);
}

void Toast::paintEvent(QPaintEvent *)
{
    const Palette &pal = ThemeManager::instance().palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setOpacity(m_opacity);

    QColor accent = pal.accent;
    Icon icon = Icon::Info;
    if (m_kind == Kind::Success) { accent = pal.success; icon = Icon::Check; }
    if (m_kind == Kind::Error) { accent = pal.danger; icon = Icon::Alert; }

    const QRectF r = QRectF(rect()).adjusted(1, 1, -1, -1);
    p.setPen(QPen(pal.dark ? pal.border : pal.border.darker(105), 1));
    p.setBrush(pal.dark ? pal.surfaceAlt : pal.surface);
    p.drawRoundedRect(r, 14, 14);

    p.setPen(Qt::NoPen);
    QColor soft = accent;
    soft.setAlpha(40);
    p.setBrush(soft);
    p.drawEllipse(QRectF(12, r.center().y() - 12, 24, 24));
    p.drawPixmap(QPointF(18, r.center().y() - 6), IconProvider::pixmap(icon, accent, 12));

    p.setPen(pal.text);
    p.setFont(font());
    p.drawText(QRectF(46, 0, width() - 58, height()), Qt::AlignVCenter | Qt::AlignLeft | Qt::TextSingleLine,
               QFontMetrics(font()).elidedText(m_text, Qt::ElideRight, width() - 58));
}
