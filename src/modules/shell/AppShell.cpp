#include "modules/shell/AppShell.h"

#include "core/SessionManager.h"
#include "ui/IconProvider.h"
#include "ui/ThemeManager.h"
#include "ui/components/NavButton.h"
#include "ui_AppShell.h"

#include <QButtonGroup>
#include <QLabel>
#include <QDateTime>
#include <QMessageBox>
#include <QPushButton>
#include <QResizeEvent>
#include <QStackedWidget>
#include <QTimer>

namespace {
constexpr int kSidebarWide = 236;
constexpr int kSidebarCompact = 76;
constexpr int kCompactBelow = 1040;
}

AppShell::AppShell(QWidget *parent)
    : QWidget(parent), ui(new Ui::AppShell), m_midnight(new QTimer(this)), m_today(QDate::currentDate())
{
    ui->setupUi(this);
    ui->logoLabel->setPixmap(IconProvider::brandLogo(34));

    struct Item { PageId id; NavButton *button; Icon icon; };
    const Item items[] = {
        { PageId::Dashboard, ui->navDashboard, Icon::Home },
        { PageId::Profile, ui->navProfile, Icon::User },
        { PageId::Bmi, ui->navBmi, Icon::Scale },
        { PageId::Calories, ui->navCalories, Icon::Flame },
        { PageId::Water, ui->navWater, Icon::Droplet },
        { PageId::Diet, ui->navDiet, Icon::Utensils },
        { PageId::Workouts, ui->navWorkouts, Icon::Dumbbell },
        { PageId::Progress, ui->navProgress, Icon::TrendingUp },
        { PageId::History, ui->navHistory, Icon::Calendar },
        { PageId::Settings, ui->navSettings, Icon::Sliders },
    };
    auto *group = new QButtonGroup(this);
    group->setExclusive(true);
    for (const Item &it : items) {
        it.button->setCheckable(true);
        it.button->setIconId(it.icon);
        it.button->setCursor(Qt::PointingHandCursor);
        group->addButton(it.button);
        m_nav.insert(it.id, it.button);
        const PageId id = it.id;
        connect(it.button, &QAbstractButton::clicked, this, [this, id] { showPage(id); });
    }

    ui->logoutButton->setIcon(IconProvider::icon(Icon::LogOut, ThemeManager::instance().palette().textMuted, 18));
    connect(ui->logoutButton, &QPushButton::clicked, this, &AppShell::confirmLogout);
    connect(ui->themeButton, &QPushButton::clicked, this, &AppShell::toggleTheme);

    auto &theme = ThemeManager::instance();
    connect(&theme, &ThemeManager::themeChanged, this, [this] {
        updateThemeIcon();
        styleAvatar();
        ui->logoutButton->setIcon(IconProvider::icon(Icon::LogOut, ThemeManager::instance().palette().textMuted, 18));
    });
    connect(&SessionManager::instance(), &SessionManager::displayNameChanged, this, [this] { updateUserChip(); });

    m_midnight->setSingleShot(true);
    connect(m_midnight, &QTimer::timeout, this, [this] {
        const QDate old = m_today;
        m_today = QDate::currentDate();
        if (old != m_today) {
            for (BasePage *p : std::as_const(m_pages))
                p->dayRolledOver(old, m_today);
        }
        scheduleMidnight();
    });
    scheduleMidnight();

    for (QLabel *l : { ui->sectionBody, ui->sectionTrack })
        l->setContentsMargins(0, 10, 0, 0);
    updateUserChip();
    updateThemeIcon();
    styleAvatar();
    applyCompact(false);
}

AppShell::~AppShell()
{
    delete ui;
}

void AppShell::registerPage(PageId id, BasePage *page)
{
    m_pages.insert(id, page);
    ui->pages->addWidget(page);
    connect(page, &BasePage::navigateRequested, this, [this](PageId target, const QDate &d) { showPage(target, d); });
}

void AppShell::showPage(PageId id, const QDate &date)
{
    BasePage *p = m_pages.value(id, nullptr);
    if (!p)
        return;
    m_current = id;
    if (date.isValid())
        p->setDate(date);
    ui->pages->setCurrentWidget(p);
    if (NavButton *b = m_nav.value(id, nullptr))
        b->setChecked(true);
    if (p->isVisible())
        p->refresh();
}

void AppShell::startAt(bool preferProfile)
{
    showPage(preferProfile ? PageId::Profile : PageId::Dashboard);
}

void AppShell::styleAvatar()
{
    const Palette &pal = ThemeManager::instance().palette();
    ui->avatarLabel->setFixedSize(34, 34);
    ui->avatarLabel->setAlignment(Qt::AlignCenter);
    ui->avatarLabel->setStyleSheet(QStringLiteral("QLabel{background:%1;color:%2;border-radius:17px;font-weight:700;font-size:14px;}")
                                       .arg(pal.accent.name(), pal.onAccent.name()));
}

void AppShell::updateUserChip()
{
    const QString name = SessionManager::instance().displayName();
    ui->userNameLabel->setText(name);
    ui->userSubLabel->setText(SessionManager::instance().email());
    ui->avatarLabel->setText(name.isEmpty() ? QStringLiteral("?") : name.left(1).toUpper());
}

void AppShell::updateThemeIcon()
{
    const bool dark = ThemeManager::instance().isDark();
    ui->themeButton->setIcon(IconProvider::icon(dark ? Icon::Sun : Icon::Moon, ThemeManager::instance().palette().textMuted, 18));
    ui->themeButton->setToolTip(dark ? tr("Switch to light theme") : tr("Switch to dark theme"));
}

void AppShell::toggleTheme()
{
    auto &t = ThemeManager::instance();
    t.setMode(t.isDark() ? ThemeManager::Mode::Light : ThemeManager::Mode::Dark);
    t.saveForUser(SessionManager::instance().userId());
}

void AppShell::scheduleMidnight()
{
    const QDateTime now = QDateTime::currentDateTime();
    const QDateTime next(now.date().addDays(1), QTime(0, 0, 1));
    m_midnight->start(static_cast<int>(qMin<qint64>(now.msecsTo(next), 3600 * 1000 * 24)));
}

void AppShell::confirmLogout()
{
    QMessageBox box(QMessageBox::Question, tr("Log out"), tr("Do you want to log out of FitnessBuddy?"),
                    QMessageBox::NoButton, this);
    QPushButton *yes = box.addButton(tr("Log out"), QMessageBox::AcceptRole);
    box.addButton(tr("Stay signed in"), QMessageBox::RejectRole);
    box.exec();
    if (box.clickedButton() == yes)
        emit logoutRequested();
}

void AppShell::applyCompact(bool compact)
{
    m_compact = compact;
    ui->Sidebar->setFixedWidth(compact ? kSidebarCompact : kSidebarWide);
    for (NavButton *b : std::as_const(m_nav))
        b->setCompact(compact);
    // Plain flat menu: the OVERVIEW / BODY / TRACK headings stay hidden in every mode.
    for (QWidget *w : { static_cast<QWidget *>(ui->brandLabel), static_cast<QWidget *>(ui->userNameLabel),
                        static_cast<QWidget *>(ui->userSubLabel) })
        w->setVisible(!compact);
    for (QWidget *w : { static_cast<QWidget *>(ui->sectionOverview), static_cast<QWidget *>(ui->sectionBody),
                        static_cast<QWidget *>(ui->sectionTrack) })
        w->hide();
}

void AppShell::resizeEvent(QResizeEvent *e)
{
    QWidget::resizeEvent(e);
    const bool compact = e->size().width() < kCompactBelow;
    if (compact != m_compact)
        applyCompact(compact);
}
