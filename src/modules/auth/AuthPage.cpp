#include "modules/auth/AuthPage.h"

#include "core/Validators.h"
#include "services/AuthService.h"
#include "ui/IconProvider.h"
#include "ui/components/UiUtils.h"
#include "ui_AuthPage.h"

#include <QAction>
#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QSettings>
#include <functional>

namespace {

void addRevealAction(QLineEdit *edit)
{
    const QColor c("#8A94A6");
    QAction *act = edit->addAction(IconProvider::icon(Icon::Eye, c, 18), QLineEdit::TrailingPosition);
    act->setCheckable(true);
    act->setToolTip(QStringLiteral("Show or hide password"));
    QObject::connect(act, &QAction::toggled, edit, [edit, act, c](bool on) {
        edit->setEchoMode(on ? QLineEdit::Normal : QLineEdit::Password);
        act->setIcon(IconProvider::icon(on ? Icon::EyeOff : Icon::Eye, c, 18));
    });
}

} // namespace

AuthPage::AuthPage(QWidget *parent) : QWidget(parent), ui(new Ui::AuthPage)
{
    ui->setupUi(this);
    ui->heroLogo->setPixmap(IconProvider::brandLogo(44));
    clearErrors();

    addRevealAction(ui->loginPassword);
    addRevealAction(ui->registerPassword);
    addRevealAction(ui->registerConfirm);

    QSettings s;
    const QString last = s.value(QStringLiteral("auth/lastUser")).toString();
    if (!last.isEmpty()) {
        ui->loginUser->setText(last);
        ui->rememberMe->setChecked(true);
        ui->loginPassword->setFocus();
    }

    connect(ui->goRegister, &QPushButton::clicked, this, &AuthPage::showRegister);
    connect(ui->goLogin, &QPushButton::clicked, this, &AuthPage::showLogin);
    connect(ui->loginButton, &QPushButton::clicked, this, &AuthPage::doLogin);
    connect(ui->registerButton, &QPushButton::clicked, this, &AuthPage::doRegister);
    connect(ui->loginUser, &QLineEdit::returnPressed, ui->loginPassword, qOverload<>(&QWidget::setFocus));
    connect(ui->loginPassword, &QLineEdit::returnPressed, this, &AuthPage::doLogin);
    for (QLineEdit *e : { ui->registerUsername, ui->registerEmail, ui->registerPassword, ui->registerConfirm })
        connect(e, &QLineEdit::returnPressed, this, &AuthPage::doRegister);

    // typing clears the error styling of that field
    auto clearOnEdit = [this](QLineEdit *e, QLabel *err) {
        connect(e, &QLineEdit::textEdited, this, [this, e, err] {
            ui::setInvalid(e, false);
            ui::setError(err, QString());
            ui::setError(ui->loginError, QString());
            ui::setError(ui->registerError, QString());
        });
    };
    clearOnEdit(ui->loginUser, ui->loginUserError);
    clearOnEdit(ui->loginPassword, ui->loginPasswordError);
    clearOnEdit(ui->registerUsername, ui->usernameError);
    clearOnEdit(ui->registerEmail, ui->emailError);
    clearOnEdit(ui->registerConfirm, ui->confirmError);

    // inline validation when leaving a registration field
    liveValidate(ui->registerUsername, ui->usernameError, [this] { return fb::validate::username(ui->registerUsername->text()); });
    liveValidate(ui->registerEmail, ui->emailError, [this] { return fb::validate::email(ui->registerEmail->text()); });
    liveValidate(ui->registerPassword, ui->passwordError, [this] {
        return ui->registerPassword->text().isEmpty() ? QString() : fb::validate::password(ui->registerPassword->text());
    });
    liveValidate(ui->registerConfirm, ui->confirmError, [this] {
        return (!ui->registerConfirm->text().isEmpty() && ui->registerConfirm->text() != ui->registerPassword->text())
            ? QStringLiteral("Passwords don't match.") : QString();
    });
    connect(ui->registerPassword, &QLineEdit::textChanged, this, &AuthPage::updateStrength);
    updateStrength(QString());
}

AuthPage::~AuthPage()
{
    delete ui;
}

void AuthPage::liveValidate(QLineEdit *edit, QLabel *errorLabel, std::function<QString()> validator)
{
    connect(edit, &QLineEdit::editingFinished, this, [edit, errorLabel, validator] {
        const QString msg = validator();
        ui::setError(errorLabel, msg);
        ui::setInvalid(edit, !msg.isEmpty());
    });
}

void AuthPage::updateStrength(const QString &password)
{
    const int strength = fb::validate::passwordStrength(password);
    ui->strengthBar->setValue(password.isEmpty() ? 0 : qMax(1, strength));
    ui->strengthLabel->setText(password.isEmpty() ? QString() : fb::validate::passwordStrengthLabel(strength));
    ui::setProp(ui->strengthBar, "state", strength <= 1 ? "bad" : (strength == 2 ? "warn" : "ok"));
}

void AuthPage::clearErrors()
{
    for (QLabel *l : { ui->loginUserError, ui->loginPasswordError, ui->loginError, ui->usernameError, ui->emailError,
                       ui->passwordError, ui->confirmError, ui->registerError })
        ui::setError(l, QString());
    for (QLineEdit *e : { ui->loginUser, ui->loginPassword, ui->registerUsername, ui->registerEmail,
                          ui->registerPassword, ui->registerConfirm })
        ui::setInvalid(e, false);
}

void AuthPage::showLogin()
{
    clearErrors();
    ui->formStack->setCurrentWidget(ui->loginPage);
    ui->loginUser->setFocus();
}

void AuthPage::showRegister()
{
    clearErrors();
    ui->formStack->setCurrentWidget(ui->registerPage);
    ui->registerUsername->setFocus();
}

void AuthPage::reset()
{
    for (QLineEdit *e : { ui->loginPassword, ui->registerUsername, ui->registerEmail, ui->registerPassword, ui->registerConfirm })
        e->clear();
    for (QLineEdit *e : { ui->loginPassword, ui->registerPassword, ui->registerConfirm })
        e->setEchoMode(QLineEdit::Password);
    clearErrors();
    ui->formStack->setCurrentWidget(ui->loginPage);
    ui->loginButton->setEnabled(true);
    ui->loginButton->setText(QStringLiteral("Sign in"));
    (ui->loginUser->text().isEmpty() ? ui->loginUser : ui->loginPassword)->setFocus();
}

void AuthPage::doLogin()
{
    clearErrors();
    ui->loginButton->setEnabled(false);
    ui->loginButton->setText(QStringLiteral("Signing in..."));
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QApplication::processEvents();                 // paint the busy state before the (deliberately slow) hash check

    const AuthResult r = AuthService::login(ui->loginUser->text(), ui->loginPassword->text());

    QApplication::restoreOverrideCursor();
    ui->loginButton->setEnabled(true);
    ui->loginButton->setText(QStringLiteral("Sign in"));

    if (!r.ok) {
        if (r.field == QLatin1String("username")) {
            ui::setError(ui->loginUserError, r.error);
            ui::setInvalid(ui->loginUser, true);
        } else if (r.field == QLatin1String("password")) {
            ui::setError(ui->loginPasswordError, r.error);
            ui::setInvalid(ui->loginPassword, true);
            ui->loginPassword->selectAll();
            ui->loginPassword->setFocus();
        } else {
            ui::setError(ui->loginError, r.error);
        }
        return;
    }

    QSettings s;
    if (ui->rememberMe->isChecked())
        s.setValue(QStringLiteral("auth/lastUser"), r.user.username);
    else
        s.remove(QStringLiteral("auth/lastUser"));
    ui->loginPassword->clear();
    emit authenticated(r.user, false);
}

void AuthPage::doRegister()
{
    clearErrors();
    ui->registerButton->setEnabled(false);
    ui->registerButton->setText(QStringLiteral("Creating account..."));
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QApplication::processEvents();

    const AuthResult r = AuthService::registerUser(ui->registerUsername->text(), ui->registerEmail->text(),
                                                   ui->registerPassword->text(), ui->registerConfirm->text());

    QApplication::restoreOverrideCursor();
    ui->registerButton->setEnabled(true);
    ui->registerButton->setText(QStringLiteral("Create account"));

    if (!r.ok) {
        struct Target { const char *field; QLineEdit *edit; QLabel *label; };
        const Target targets[] = {
            { "username", ui->registerUsername, ui->usernameError },
            { "email", ui->registerEmail, ui->emailError },
            { "password", ui->registerPassword, ui->passwordError },
            { "confirm", ui->registerConfirm, ui->confirmError },
        };
        for (const Target &t : targets) {
            if (r.field == QLatin1String(t.field)) {
                ui::setError(t.label, r.error);
                ui::setInvalid(t.edit, true);
                t.edit->setFocus();
                return;
            }
        }
        ui::setError(ui->registerError, r.error);
        return;
    }

    QSettings().setValue(QStringLiteral("auth/lastUser"), r.user.username);
    ui->loginUser->setText(r.user.username);
    emit authenticated(r.user, true);
}
