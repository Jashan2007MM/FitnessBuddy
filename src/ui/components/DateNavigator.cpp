#include "ui/components/DateNavigator.h"

#include "ui/IconProvider.h"
#include "ui/ThemeManager.h"
#include "ui/components/MonthCalendar.h"
#include "ui/components/UiUtils.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>

DateNavigator::DateNavigator(QWidget *parent) : QWidget(parent), m_date(QDate::currentDate())
{
    auto *l = new QHBoxLayout(this);
    l->setContentsMargins(0, 0, 0, 0);
    l->setSpacing(6);

    m_prev = new QPushButton(this);
    m_next = new QPushButton(this);
    m_dateButton = new QPushButton(this);
    m_today = new QPushButton(QStringLiteral("Today"), this);
    for (auto *b : { m_prev, m_next }) {
        b->setFixedSize(38, 38);
        b->setCursor(Qt::PointingHandCursor);
    }
    m_dateButton->setCursor(Qt::PointingHandCursor);
    m_dateButton->setMinimumWidth(190);
    m_today->setCursor(Qt::PointingHandCursor);
    m_today->setProperty("variant", QStringLiteral("ghost"));
    m_prev->setToolTip(QStringLiteral("Previous day"));
    m_next->setToolTip(QStringLiteral("Next day"));

    l->addWidget(m_prev);
    l->addWidget(m_dateButton);
    l->addWidget(m_next);
    l->addWidget(m_today);

    connect(m_prev, &QPushButton::clicked, this, [this] { changeTo(m_date.addDays(-1)); });
    connect(m_next, &QPushButton::clicked, this, [this] { changeTo(m_date.addDays(1)); });
    connect(m_today, &QPushButton::clicked, this, [this] { changeTo(QDate::currentDate()); });
    connect(m_dateButton, &QPushButton::clicked, this, &DateNavigator::togglePopup);

    auto refreshIcons = [this] {
        const Palette &p = ThemeManager::instance().palette();
        m_prev->setIcon(IconProvider::icon(Icon::ChevronLeft, p.textMuted, 18));
        m_next->setIcon(IconProvider::icon(Icon::ChevronRight, p.textMuted, 18));
        m_dateButton->setIcon(IconProvider::icon(Icon::Calendar, p.accent, 16));
    };
    refreshIcons();
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, refreshIcons);
    refreshText();
}

void DateNavigator::setMarkerProvider(std::function<QMap<QDate, int>(const QDate &)> provider)
{
    m_markers = std::move(provider);
}

void DateNavigator::setDate(const QDate &date)
{
    if (date == m_date) return;
    m_date = date;
    refreshText();
}

void DateNavigator::changeTo(const QDate &d)
{
    if (d == m_date) return;
    m_date = d;
    refreshText();
    emit dateChanged(m_date);
}

void DateNavigator::refreshText()
{
    const QString rel = ui::dayLabel(m_date);
    const QString full = ui::dateShort(m_date);
    m_dateButton->setText(rel.contains(QLatin1Char(' ')) ? rel : QStringLiteral("%1 · %2").arg(rel, full));
    m_today->setVisible(m_date != QDate::currentDate());
}

void DateNavigator::togglePopup()
{
    if (!m_popup) {
        m_popup = new QFrame(this, Qt::Popup);
        m_popup->setObjectName(QStringLiteral("DatePopup"));
        m_popup->setAttribute(Qt::WA_StyledBackground, true);
        auto *pl = new QVBoxLayout(m_popup);
        pl->setContentsMargins(10, 8, 10, 10);
        m_calendar = new MonthCalendar(m_popup);
        m_calendar->setFixedSize(330, 330);
        pl->addWidget(m_calendar);
        connect(m_calendar, &MonthCalendar::dateSelected, this, [this](const QDate &d) {
            m_popup->hide();
            changeTo(d);
        });
        connect(m_calendar, &MonthCalendar::monthChanged, this, [this](const QDate &first) {
            if (m_markers) m_calendar->setMarkers(m_markers(first));
        });
    }
    const Palette &pal = ThemeManager::instance().palette();
    m_popup->setStyleSheet(QStringLiteral("#DatePopup { background: %1; border: 1px solid %2; }")
                               .arg(pal.surface.name(), pal.border.name()));
    m_calendar->setSelectedDate(m_date);
    if (m_markers) m_calendar->setMarkers(m_markers(m_calendar->month()));
    m_popup->adjustSize();
    m_popup->move(m_dateButton->mapToGlobal(QPoint(0, m_dateButton->height() + 6)));
    m_popup->show();
}
