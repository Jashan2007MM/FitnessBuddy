#include "modules/settings/SettingsPage.h"

#include "core/DatabaseManager.h"
#include "core/SessionManager.h"
#include "repo/UserRepository.h"
#include "services/AuthService.h"
#include "services/DataService.h"
#include "ui/ThemeManager.h"
#include "ui/components/ResponsiveGrid.h"
#include "ui/components/UiUtils.h"
#include "ui_SettingsPage.h"

#include <QApplication>
#include <QButtonGroup>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QUrl>

using namespace fb;

SettingsPage::SettingsPage(QWidget *parent)
    : BasePage(Domain::Settings | Domain::Profile, parent), ui(new Ui::SettingsPage), m_modeGroup(new QButtonGroup(this))
{
    ui->setupUi(this);
    ui->mainGrid->adoptChildren();

    m_modeGroup->setExclusive(true);
    m_modeGroup->addButton(ui->themeLight, static_cast<int>(ThemeManager::Mode::Light));
    m_modeGroup->addButton(ui->themeDark, static_cast<int>(ThemeManager::Mode::Dark));
    m_modeGroup->addButton(ui->themeSystem, static_cast<int>(ThemeManager::Mode::System));
    for (QAbstractButton *b : m_modeGroup->buttons())
        b->setCheckable(true);
    connect(m_modeGroup, &QButtonGroup::idClicked, this, &SettingsPage::applyMode);
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, [this] { syncThemeControls(); });

    buildAccentSwatches();

    for (QLineEdit *e : { ui->currentPwEdit, ui->newPwEdit, ui->confirmPwEdit }) {
        e->setEchoMode(QLineEdit::Password);
        connect(e, &QLineEdit::textEdited, this, [this] {
            for (QLabel *l : { ui->currentPwError, ui->newPwError, ui->confirmPwError })
                ui::setError(l, QString());
            for (QLineEdit *x : { ui->currentPwEdit, ui->newPwEdit, ui->confirmPwEdit })
                ui::setInvalid(x, false);
        });
    }
    connect(ui->changePwButton, &QPushButton::clicked, this, &SettingsPage::changePassword);
    connect(ui->exportJsonButton, &QPushButton::clicked, this, &SettingsPage::exportJson);
    connect(ui->exportCsvButton, &QPushButton::clicked, this, &SettingsPage::exportCsv);
    connect(ui->clearDataButton, &QPushButton::clicked, this, &SettingsPage::clearData);
    connect(ui->openFolderButton, &QPushButton::clicked, this, [this] {
        const QString dir = QFileInfo(DatabaseManager::instance().path()).absolutePath();
        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(dir)))
            toastError(QStringLiteral("Could not open the folder."));
    });
    connect(ui->logoutButton, &QPushButton::clicked, this, &SettingsPage::confirmLogout);
    connect(ui->deleteAccountButton, &QPushButton::clicked, this, &SettingsPage::deleteAccount);

    ui->aboutLabel->setText(QStringLiteral("FitnessBuddy %1\nBuilt with Qt %2 and SQLite. Calorie, BMI and water figures are estimates for general guidance, not medical advice.")
                                .arg(QApplication::applicationVersion().isEmpty() ? QStringLiteral("1.0") : QApplication::applicationVersion(),
                                     QString::fromLatin1(qVersion())));
    finishSetup();
}

SettingsPage::~SettingsPage()
{
    delete ui;
}

void SettingsPage::refresh()
{
    if (userId() == 0)
        return;
    const auto user = UserRepository::findById(userId());
    ui->usernameValue->setText(SessionManager::instance().username());
    ui->emailValue->setText(SessionManager::instance().email());
    ui->sinceValue->setText(user && user->createdAt.isValid() ? user->createdAt.date().toString(QStringLiteral("d MMMM yyyy")) : QStringLiteral("-"));
    ui->dbPathLabel->setText(QDir::toNativeSeparators(DatabaseManager::instance().path()));
    syncThemeControls();
}

void SettingsPage::syncThemeControls()
{
    auto &t = ThemeManager::instance();
    if (auto *b = m_modeGroup->button(static_cast<int>(t.mode())))
        b->setChecked(true);
    for (int i = 0; i < ui->accentLayout->count(); ++i)
        if (auto *b = qobject_cast<QPushButton *>(ui->accentLayout->itemAt(i)->widget()))
            b->setChecked(b->property("accentKey").toString() == t.accentKey());
}

void SettingsPage::buildAccentSwatches()
{
    for (const auto &a : ThemeManager::accents()) {
        auto *b = new QPushButton(ui->accentBox);
        b->setCheckable(true);
        b->setFixedSize(34, 34);
        b->setCursor(Qt::PointingHandCursor);
        b->setToolTip(a.name);
        b->setProperty("accentKey", a.key);
        b->setStyleSheet(QStringLiteral("QPushButton{background:%1;border:3px solid transparent;border-radius:17px;}"
                                        "QPushButton:hover{border:3px solid rgba(128,128,128,90);}"
                                        "QPushButton:checked{border:3px solid palette(text);}")
                             .arg(a.color.name()));
        const QString key = a.key;
        connect(b, &QPushButton::clicked, this, [this, key] {
            ThemeManager::instance().setAccent(key);
            ThemeManager::instance().saveForUser(userId());
            toast(QStringLiteral("Accent colour updated"));
        });
        ui->accentLayout->addWidget(b);
    }
}

void SettingsPage::applyMode(int mode)
{
    ThemeManager::instance().setMode(static_cast<ThemeManager::Mode>(mode));
    ThemeManager::instance().saveForUser(userId());
}

void SettingsPage::changePassword()
{
    for (QLabel *l : { ui->currentPwError, ui->newPwError, ui->confirmPwError })
        ui::setError(l, QString());
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const AuthResult r = AuthService::changePassword(userId(), ui->currentPwEdit->text(), ui->newPwEdit->text(), ui->confirmPwEdit->text());
    QApplication::restoreOverrideCursor();
    if (!r.ok) {
        QLabel *l = r.field == QLatin1String("current") ? ui->currentPwError
                  : r.field == QLatin1String("confirm") ? ui->confirmPwError : ui->newPwError;
        QLineEdit *e = r.field == QLatin1String("current") ? ui->currentPwEdit
                     : r.field == QLatin1String("confirm") ? ui->confirmPwEdit : ui->newPwEdit;
        ui::setError(l, r.error);
        ui::setInvalid(e, true);
        return;
    }
    for (QLineEdit *e : { ui->currentPwEdit, ui->newPwEdit, ui->confirmPwEdit })
        e->clear();
    toast(QStringLiteral("Password changed"));
}

void SettingsPage::exportJson()
{
    const QString def = QDir::home().filePath(QStringLiteral("FitnessBuddy-%1.json").arg(QDate::currentDate().toString(Qt::ISODate)));
    const QString path = QFileDialog::getSaveFileName(window(), QStringLiteral("Export all data"), def, QStringLiteral("JSON (*.json)"));
    if (path.isEmpty())
        return;
    QString err;
    if (!DataService::exportJson(userId(), path, &err)) {
        toastError(QStringLiteral("Export failed: %1").arg(err));
        return;
    }
    toast(QStringLiteral("Exported to %1").arg(QFileInfo(path).fileName()));
}

void SettingsPage::exportCsv()
{
    const QString dir = QFileDialog::getExistingDirectory(window(), QStringLiteral("Choose a folder for the CSV files"), QDir::homePath());
    if (dir.isEmpty())
        return;
    QString err;
    if (!DataService::exportCsv(userId(), dir, &err)) {
        toastError(QStringLiteral("Export failed: %1").arg(err));
        return;
    }
    toast(QStringLiteral("CSV files saved to %1").arg(QDir::toNativeSeparators(dir)));
}

void SettingsPage::clearData()
{
    if (QMessageBox::warning(window(), QStringLiteral("Clear all records"),
                             QStringLiteral("This permanently deletes every weight entry, water log, meal and workout. Your account and profile stay.\n\nThis cannot be undone."),
                             QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes)
        return;
    if (!DataService::clearRecords(userId())) {
        reportDbError(QStringLiteral("Could not clear your records"));
        return;
    }
    AppEvents::instance().notify(Domain::All);
    toast(QStringLiteral("All records cleared"));
}

void SettingsPage::confirmLogout()
{
    // The shell's own logout button asks too; this one is the settings entry for the same action.
    emit logoutRequested();
}

void SettingsPage::deleteAccount()
{
    if (QMessageBox::warning(window(), QStringLiteral("Delete account"),
                             QStringLiteral("This permanently deletes your account and ALL of its data.\n\nThis cannot be undone."),
                             QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes)
        return;
    bool ok = false;
    const QString pw = QInputDialog::getText(window(), QStringLiteral("Confirm password"),
                                             QStringLiteral("Enter your password to delete the account:"),
                                             QLineEdit::Password, QString(), &ok);
    if (!ok)
        return;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const AuthResult r = AuthService::deleteAccount(userId(), pw);
    QApplication::restoreOverrideCursor();
    if (!r.ok) {
        toastError(r.error);
        return;
    }
    emit accountDeleted();
}
