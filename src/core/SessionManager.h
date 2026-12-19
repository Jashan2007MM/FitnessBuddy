#pragma once

#include "core/Models.h"

#include <QObject>

// Holds "who is logged in". Repositories never read this themselves - the UI
// passes the user id explicitly - but every page gets its id from here.
class SessionManager : public QObject
{
    Q_OBJECT
public:
    static SessionManager &instance();

    bool isLoggedIn() const { return m_userId != 0; }
    qint64 userId() const { return m_userId; }
    QString username() const { return m_username; }
    QString email() const { return m_email; }
    QString displayName() const { return m_displayName.isEmpty() ? m_username : m_displayName; }

    void login(const fb::UserRecord &user);
    void logout();
    void setDisplayName(const QString &name);

signals:
    void loggedIn(qint64 userId);
    void loggedOut();
    void displayNameChanged(const QString &name);

private:
    SessionManager() = default;
    qint64 m_userId = 0;
    QString m_username;
    QString m_email;
    QString m_displayName;
};
