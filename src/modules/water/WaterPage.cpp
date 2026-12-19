#include "modules/water/WaterPage.h"

#include "repo/ProfileRepository.h"
#include "repo/WaterRepository.h"
#include "ui/IconProvider.h"
#include "ui/ThemeManager.h"
#include "ui/components/BarChart.h"
#include "ui/components/Card.h"
#include "ui/components/DateNavigator.h"
#include "ui/components/MonthCalendar.h"
#include "ui/components/ProgressRing.h"
#include "ui/components/ResponsiveGrid.h"
#include "ui/components/UiUtils.h"
#include "ui_WaterPage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>

using namespace fb;

WaterPage::WaterPage(QWidget *parent)
    : BasePage(Domain::Water | Domain::Profile, parent), ui(new Ui::WaterPage), m_date(QDate::currentDate())
{
    ui->setupUi(this);
    ui->mainGrid->adoptChildren();
    ui->ring->setRole(Role::Water);
    ui->weekChart->setRole(Role::Water);
    ui->weekChart->setUnit(QStringLiteral(" ml"), 0);
    ui->logEmpty->setContent(Icon::Droplet, QStringLiteral("No water logged"),
                             QStringLiteral("Tap one of the quick-add buttons to log your first glass."));
    ui->logEmpty->setCompact(true);

    ui->dateNav->setDate(m_date);
    ui->dateNav->setMarkerProvider([this](const QDate &first) {
        QMap<QDate, int> markers;
        const auto totals = WaterRepository::totals(userId(), first, first.addMonths(1).addDays(-1));
        for (auto it = totals.cbegin(); it != totals.cend(); ++it)
            if (it.value() > 0)
                markers.insert(it.key(), MonthCalendar::Water);
        return markers;
    });
    connect(ui->dateNav, &DateNavigator::dateChanged, this, [this](const QDate &d) {
        m_date = d;
        refresh();
    });

    const struct { QPushButton *b; int ml; } quick[] = { { ui->add150, 150 }, { ui->add250, 250 },
                                                         { ui->add330, 330 }, { ui->add500, 500 } };
    for (const auto &q : quick) {
        const int ml = q.ml;
        connect(q.b, &QPushButton::clicked, this, [this, ml] { addAmount(ml); });
    }
    connect(ui->addCustomButton, &QPushButton::clicked, this, [this] { addAmount(ui->customSpin->value()); });
    connect(ui->saveGoalButton, &QPushButton::clicked, this, &WaterPage::saveGoal);
    finishSetup();
}

WaterPage::~WaterPage()
{
    delete ui;
}

void WaterPage::setDate(const QDate &date)
{
    m_date = date;
    ui->dateNav->setDate(date);
    refresh();
}

void WaterPage::refresh()
{
    if (userId() == 0)
        return;
    const Profile p = ProfileRepository::get(userId());
    m_goal = p.waterTargetMl > 0 ? p.waterTargetMl : 2500;
    if (!ui->goalSpin->hasFocus())
        ui->goalSpin->setValue(m_goal);

    const int total = WaterRepository::total(userId(), m_date);
    const double frac = static_cast<double>(total) / m_goal;
    ui->ring->setProgress(frac);
    ui->ring->setCenterText(QStringLiteral("%1%").arg(qRound(frac * 100)), QStringLiteral("of daily goal"));
    ui->amountLabel->setText(QStringLiteral("%1 / %2").arg(ui::liters(total), ui::liters(m_goal)));
    const int left = m_goal - total;
    ui->remainingLabel->setText(left > 0 ? QStringLiteral("%1 to go").arg(ui::ml(left)) : QString());
    ui->remainingLabel->setVisible(left > 0);
    ui->goalReachedLabel->setVisible(left <= 0);
    if (left <= 0)
        ui->goalReachedLabel->setText(left == 0 ? QStringLiteral("Goal reached - well done!")
                                                : QStringLiteral("Goal reached - %1 over").arg(ui::ml(-left)));

    ui::clearLayout(ui->logLayout);
    const QList<WaterLog> logs = WaterRepository::logs(userId(), m_date);
    ui->logEmpty->setVisible(logs.isEmpty());
    const QColor muted = ThemeManager::instance().palette().textMuted;
    for (const WaterLog &log : logs) {
        auto *row = new QWidget(ui->logBox);
        row->setProperty("rowItem", true);
        auto *lay = new QHBoxLayout(row);
        lay->setContentsMargins(12, 8, 8, 8);
        auto *icon = new QLabel(row);
        icon->setPixmap(IconProvider::pixmap(Icon::Droplet, ThemeManager::instance().palette().water, 18));
        auto *amount = new QLabel(ui::ml(log.ml), row);
        amount->setProperty("role", "h3");
        auto *time = new QLabel(log.loggedAt.isValid() ? log.loggedAt.time().toString(QStringLiteral("h:mm AP")) : QString(), row);
        time->setProperty("role", "muted");
        auto *del = new QPushButton(row);
        del->setProperty("variant", "icon");
        del->setIcon(IconProvider::icon(Icon::Trash, muted, 16));
        del->setToolTip(QStringLiteral("Remove this entry"));
        del->setCursor(Qt::PointingHandCursor);
        const qint64 id = log.id;
        connect(del, &QPushButton::clicked, this, [this, id] { removeLog(id); });
        lay->addWidget(icon);
        lay->addWidget(amount);
        lay->addStretch();
        lay->addWidget(time);
        lay->addWidget(del);
        ui->logLayout->addWidget(row);
    }
    updateWeek();
}

void WaterPage::updateWeek()
{
    const QDate from = m_date.addDays(-6);
    const auto totals = WaterRepository::totals(userId(), from, m_date);
    QList<BarItem> bars;
    long sum = 0;
    int hit = 0;
    for (int i = 0; i < 7; ++i) {
        const QDate d = from.addDays(i);
        const int v = totals.value(d, 0);
        sum += v;
        if (v >= m_goal)
            ++hit;
        bars.append({ d.toString(QStringLiteral("ddd")), static_cast<double>(v), ui::dayLabel(d), d == m_date });
    }
    ui->weekChart->setBars(bars);
    ui->weekChart->setTarget(m_goal, QStringLiteral("Goal"));
    ui->weekSummaryLabel->setText(QStringLiteral("Average %1 per day - goal hit on %2 of 7 days")
                                      .arg(ui::liters(static_cast<int>(sum / 7)), QString::number(hit)));
}

void WaterPage::addAmount(int ml)
{
    if (ml <= 0 || ml > 3000) {
        toastError(QStringLiteral("Enter an amount between 1 and 3000 ml."));
        return;
    }
    if (!WaterRepository::add(userId(), m_date, ml)) {
        reportDbError(QStringLiteral("Could not log water"));
        return;
    }
    toast(QStringLiteral("Added %1").arg(ui::ml(ml)));
}

void WaterPage::removeLog(qint64 id)
{
    if (!WaterRepository::remove(userId(), id))
        reportDbError(QStringLiteral("Could not remove the entry"));
}

void WaterPage::saveGoal()
{
    Profile p = ProfileRepository::get(userId());
    p.waterTargetMl = ui->goalSpin->value();
    if (!ProfileRepository::save(p)) {
        reportDbError(QStringLiteral("Could not save the goal"));
        return;
    }
    toast(QStringLiteral("Daily goal set to %1").arg(ui::liters(p.waterTargetMl)));
}
