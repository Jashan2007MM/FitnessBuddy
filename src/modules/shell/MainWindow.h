#pragma once

#include "core/Models.h"

#include <QMainWindow>

class AuthPage;
class AppShell;
class QStackedWidget;

// Top-level window: login screen <-> application shell. A fresh shell (and so a
// fresh set of pages) is built for every login, which guarantees that no data of a
// previous user can ever remain on screen.
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

    AuthPage *authPage() const { return m_auth; }
    AppShell *shell() const { return m_shell; }
    bool isShowingApp() const;

    void logout();

protected:
    void closeEvent(QCloseEvent *e) override;

private:
    void onAuthenticated(const fb::UserRecord &user, bool isNewAccount);
    void buildShell(bool isNewAccount);

    QStackedWidget *m_root;
    AuthPage *m_auth;
    AppShell *m_shell = nullptr;
};
