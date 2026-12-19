#include "ui/BasePage.h"

#include "core/AppEvents.h"
#include "core/DatabaseManager.h"
#include "core/SessionManager.h"
#include "ui/ThemeManager.h"
#include "ui/components/UiUtils.h"

#include <QTimer>

BasePage::BasePage(unsigned domains, QWidget *parent) : QWidget(parent), m_domains(domains)
{
    connect(&AppEvents::instance(), &AppEvents::dataChanged, this, &BasePage::onDataChanged);
    // icons baked into rows are tinted with palette colours, so rebuild on theme change
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, [this] { onDataChanged(Domain::All); });
}

qint64 BasePage::userId() const
{
    return SessionManager::instance().userId();
}

void BasePage::finishSetup()
{
    ui::makeScrollAreasTransparent(this);
}

void BasePage::showEvent(QShowEvent *e)
{
    QWidget::showEvent(e);
    if (m_dirty) {
        m_dirty = false;
        refresh();
    }
}

void BasePage::onDataChanged(unsigned domains)
{
    if (!(domains & m_domains))
        return;
    if (!isVisible()) {
        m_dirty = true;
        return;
    }
    if (m_queued)
        return;
    m_queued = true;           // several notifications from one action collapse into one reload
    QTimer::singleShot(0, this, [this] {
        m_queued = false;
        refresh();
    });
}

void BasePage::dayRolledOver(const QDate &, const QDate &)
{
    if (isVisible())
        refresh();
    else
        m_dirty = true;
}

void BasePage::toast(const QString &text, Toast::Kind kind)
{
    Toast::show(this, text, kind);
}

void BasePage::toastError(const QString &text)
{
    Toast::show(this, text, Toast::Kind::Error);
}

void BasePage::reportDbError(const QString &what)
{
    const QString detail = DatabaseManager::instance().lastError();
    toastError(detail.isEmpty() ? what : QStringLiteral("%1 (%2)").arg(what, detail.left(90)));
}
