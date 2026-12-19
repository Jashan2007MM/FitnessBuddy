#pragma once

#include "core/Models.h"

#include <QWidget>

namespace Ui {
class AuthPage;
}
class QLineEdit;

// Module 1 - Login and Registration.
class AuthPage : public QWidget
{
    Q_OBJECT
public:
    explicit AuthPage(QWidget *parent = nullptr);
    ~AuthPage() override;

    void reset();      // clear every field (called after logout)

signals:
    void authenticated(const fb::UserRecord &user, bool isNewAccount);

private:
    void doLogin();
    void doRegister();
    void showLogin();
    void showRegister();
    void clearErrors();
    void updateStrength(const QString &password);
    void liveValidate(QLineEdit *edit, class QLabel *errorLabel, std::function<QString()> validator);

    Ui::AuthPage *ui;
};
