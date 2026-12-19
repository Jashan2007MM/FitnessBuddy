#include "ui/components/Card.h"

#include "ui/components/UiUtils.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

// ------------------------------------------------------------------ Card ---

Card::Card(QWidget *parent) : QFrame(parent)
{
    setAttribute(Qt::WA_StyledBackground, true);
    setFrameShape(QFrame::NoFrame);
    applyShadow();
}

void Card::applyShadow()
{
    // Flat design: cards are separated by a thin border (see QSS), no drop shadow.
    setGraphicsEffect(nullptr);
}

// -------------------------------------------------------------- StatCard ---

StatCard::StatCard(QWidget *parent) : Card(parent)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 14, 16, 14);
    root->setSpacing(4);

    auto *top = new QHBoxLayout;
    top->setSpacing(10);
    m_icon = new QLabel(this);
    m_icon->setFixedSize(24, 24);
    m_icon->setAlignment(Qt::AlignCenter);
    m_title = ui::label(QString(), "muted", this);
    m_badge = new QLabel(this);
    m_badge->setProperty("tone", QStringLiteral("neutral"));
    m_badge->hide();
    top->addWidget(m_icon);
    top->addWidget(m_title, 1);
    top->addWidget(m_badge);
    root->addLayout(top);
    root->addSpacing(4);

    m_value = ui::label(QStringLiteral("-"), "value", this);
    m_subtitle = ui::label(QString(), "small", this);
    m_subtitle->setWordWrap(true);
    m_bar = new QProgressBar(this);
    m_bar->setRange(0, 1000);
    m_bar->setTextVisible(false);
    m_bar->hide();
    root->addWidget(m_value);
    root->addWidget(m_subtitle);
    root->addSpacing(4);
    root->addWidget(m_bar);
    root->addStretch(1);

    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, &StatCard::refreshIcon);
    refreshIcon();
}

void StatCard::setTitle(const QString &title) { m_title->setText(title); }
void StatCard::setValue(const QString &value) { m_value->setText(value); }

void StatCard::setSubtitle(const QString &text)
{
    m_subtitle->setText(text);
    m_subtitle->setVisible(!text.isEmpty());
}

void StatCard::setIcon(Icon icon, Role role)
{
    m_iconId = icon;
    m_role = role;
    refreshIcon();
}

void StatCard::refreshIcon()
{
    const Palette &p = ThemeManager::instance().palette();
    const QColor c = p.color(m_role);
    m_icon->setStyleSheet(QStringLiteral("background: transparent;"));
    m_icon->setPixmap(IconProvider::pixmap(m_iconId, c, 18));
}

void StatCard::setProgress(double fraction, const QString &state)
{
    if (fraction < 0) {
        m_bar->hide();
        return;
    }
    m_bar->show();
    m_bar->setValue(qBound(0, int(fraction * 1000), 1000));
    ui::setProp(m_bar, "state", state);
}

void StatCard::setBadge(const QString &text, const QString &tone)
{
    m_badge->setText(text);
    m_badge->setVisible(!text.isEmpty());
    ui::setTone(m_badge, tone);
}

// ------------------------------------------------------------ EmptyState ---

EmptyState::EmptyState(QWidget *parent) : QWidget(parent)
{
    auto *l = new QVBoxLayout(this);
    l->setContentsMargins(16, 24, 16, 24);
    l->setSpacing(8);
    l->setAlignment(Qt::AlignCenter);

    m_icon = new QLabel(this);
    m_icon->setFixedSize(56, 56);
    m_icon->setAlignment(Qt::AlignCenter);
    m_title = ui::label(QString(), "h3", this);
    m_title->setAlignment(Qt::AlignCenter);
    m_message = ui::label(QString(), "muted", this);
    m_message->setAlignment(Qt::AlignCenter);
    m_message->setWordWrap(true);
    m_message->setMaximumWidth(360);
    m_action = new QPushButton(this);
    m_action->setProperty("variant", QStringLiteral("primary"));
    m_action->setCursor(Qt::PointingHandCursor);
    m_action->hide();

    l->addWidget(m_icon, 0, Qt::AlignHCenter);
    l->addSpacing(4);
    l->addWidget(m_title);
    l->addWidget(m_message, 0, Qt::AlignHCenter);
    l->addSpacing(6);
    l->addWidget(m_action, 0, Qt::AlignHCenter);

    connect(m_action, &QPushButton::clicked, this, &EmptyState::actionTriggered);
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, &EmptyState::refreshIcon);
    refreshIcon();
}

void EmptyState::setContent(Icon icon, const QString &title, const QString &message, const QString &actionText)
{
    m_iconId = icon;
    m_title->setText(title);
    m_message->setText(message);
    m_message->setVisible(!message.isEmpty());
    m_action->setText(actionText);
    m_action->setVisible(!actionText.isEmpty());
    refreshIcon();
}

void EmptyState::setCompact(bool compact)
{
    m_compact = compact;
    m_icon->setFixedSize(compact ? 40 : 56, compact ? 40 : 56);
    layout()->setContentsMargins(12, compact ? 12 : 24, 12, compact ? 12 : 24);
    refreshIcon();
}

void EmptyState::refreshIcon()
{
    const Palette &p = ThemeManager::instance().palette();
    m_icon->setStyleSheet(QStringLiteral("background: rgba(%1,%2,%3,%4); border-radius: %5px;")
                              .arg(p.accent.red()).arg(p.accent.green()).arg(p.accent.blue())
                              .arg(p.dark ? 40 : 28).arg(m_icon->width() / 2));
    m_icon->setPixmap(IconProvider::pixmap(m_iconId, p.accent, m_compact ? 18 : 24));
}

// ------------------------------------------------------------- LegendRow ---

LegendRow::LegendRow(QWidget *parent) : QWidget(parent)
{
    auto *l = new QHBoxLayout(this);
    l->setContentsMargins(20, 3, 0, 3);
    m_label = ui::label(QString(), "muted", this);
    m_value = new QLabel(this);
    m_value->setStyleSheet(QStringLiteral("font-weight: 600;"));
    l->addWidget(m_label, 1);
    l->addWidget(m_value);
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, qOverload<>(&QWidget::update));
}

void LegendRow::setContent(Role role, const QString &label, const QString &value)
{
    m_role = role;
    m_label->setText(label);
    m_value->setText(value);
    update();
}

void LegendRow::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(ThemeManager::instance().palette().color(m_role));
    p.drawEllipse(QPointF(7, height() / 2.0), 5, 5);
}
