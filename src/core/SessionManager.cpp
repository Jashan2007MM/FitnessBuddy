#include "core/SessionManager.h"

SessionManager &SessionManager::instance()
{
    static SessionManager s;
    return s;
}

void SessionManager::login(const fb::UserRecord &user)
{
    m_userId = user.id;
    m_username = user.username;
    m_email = user.email;
    m_displayName.clear();
    emit loggedIn(m_userId);
}

void SessionManager::logout()
{
    if (m_userId == 0)
        return;
    m_userId = 0;
    m_username.clear();
    m_email.clear();
    m_displayName.clear();
    emit loggedOut();
}

void SessionManager::setDisplayName(const QString &name)
{
    if (m_displayName == name)
        return;
    m_displayName = name;
    emit displayNameChanged(displayName());
}
