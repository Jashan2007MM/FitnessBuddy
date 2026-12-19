#include "ui/components/ListRow.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QVBoxLayout>

ListRow::ListRow(QWidget *parent) : QWidget(parent)
{
    auto *lay = new QHBoxLayout(this);
    lay->setContentsMargins(10, 8, 12, 8);
    lay->setSpacing(12);
    m_icon = new QLabel(this);
    m_icon->setFixedSize(36, 36);
    m_icon->setAlignment(Qt::AlignCenter);
    auto *texts = new QVBoxLayout;
    texts->setSpacing(0);
    m_title = new QLabel(this);
    m_title->setProperty("role", "h3");
    m_subtitle = new QLabel(this);
    m_subtitle->setProperty("role", "muted");
    texts->addWidget(m_title);
    texts->addWidget(m_subtitle);
    m_trailing = new QLabel(this);
    m_trailing->setProperty("role", "h3");
    lay->addWidget(m_icon);
    lay->addLayout(texts, 1);
    lay->addWidget(m_trailing);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
}

void ListRow::setContent(Icon icon, Role role, const QString &title, const QString &subtitle, const QString &trailing)
{
    m_role = role;
    m_title->setText(title);
    m_subtitle->setText(subtitle);
    m_subtitle->setVisible(!subtitle.isEmpty());
    m_trailing->setText(trailing);
    m_icon->setPixmap(IconProvider::pixmap(icon, ThemeManager::instance().palette().color(role), 18));
    update();
}

void ListRow::paintEvent(QPaintEvent *)
{
    // rounded icon badge background + a soft row background
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const Palette &pal = ThemeManager::instance().palette();
    p.setPen(Qt::NoPen);
    p.setBrush(pal.surfaceAlt);
    p.drawRoundedRect(rect().adjusted(0, 0, 0, 0), 12, 12);
    QColor tint = pal.color(m_role);
    tint.setAlphaF(0.16);
    p.setBrush(tint);
    p.drawRoundedRect(m_icon->geometry(), 10, 10);
}
