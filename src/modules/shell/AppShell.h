#pragma once

#include "ui/BasePage.h"

#include <QDate>
#include <QHash>
#include <QWidget>

namespace Ui {
class AppShell;
}
class NavButton;
class QTimer;

// Main window content after login: sidebar navigation + stacked pages.
class AppShell : public QWidget
{
    Q_OBJECT
public:
    explicit AppShell(QWidget *parent = nullptr);
    ~AppShell() override;

    void registerPage(PageId id, BasePage *page);
    void showPage(PageId id, const QDate &date = QDate());
    PageId currentPage() const { return m_current; }
    BasePage *page(PageId id) const { return m_pages.value(id, nullptr); }

    // Sends the user to the profile page when it is still empty.
    void startAt(bool preferProfile);

signals:
    void logoutRequested();

protected:
    void resizeEvent(QResizeEvent *e) override;

private:
    void applyCompact(bool compact);
    void styleAvatar();
    void updateUserChip();
    void updateThemeIcon();
    void scheduleMidnight();
    void confirmLogout();
    void toggleTheme();

    Ui::AppShell *ui;
    QHash<PageId, BasePage *> m_pages;
    QHash<PageId, NavButton *> m_nav;
    PageId m_current = PageId::Dashboard;
    bool m_compact = false;
    QTimer *m_midnight;
    QDate m_today;
};
