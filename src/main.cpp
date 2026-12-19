#include "core/DatabaseManager.h"
#include "modules/shell/MainWindow.h"
#include "ui/ThemeManager.h"

#include <QApplication>
#include <QMessageBox>

#ifndef FB_VERSION
#define FB_VERSION "1.0.0"
#endif

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("FitnessBuddy"));
    QCoreApplication::setApplicationName(QStringLiteral("FitnessBuddy"));
    QCoreApplication::setApplicationVersion(QStringLiteral(FB_VERSION));

    ThemeManager::instance().initialize(app);

    // FITNESSBUDDY_DB lets developers/testers point the app at a scratch database.
    const QString dbPath = qEnvironmentVariable("FITNESSBUDDY_DB");
    if (!DatabaseManager::instance().open(dbPath)) {
        QMessageBox::critical(nullptr, QStringLiteral("FitnessBuddy"),
                              QStringLiteral("The database could not be opened, so the app cannot start.\n\n%1")
                                  .arg(DatabaseManager::instance().lastError()));
        return 1;
    }

    MainWindow window;
    window.show();
    const int rc = app.exec();
    DatabaseManager::instance().close();
    return rc;
}
