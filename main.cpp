#include "src/app/mainwindow.h"
#include "src/core/settings.h"

#include <QApplication>
#include <QIcon>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("Digital Mind"));
    app.setOrganizationDomain(QStringLiteral("digitalmind.local"));
    app.setApplicationName(QStringLiteral("Merise Studio"));
    app.setApplicationVersion(QStringLiteral("1.1.0"));
    app.setStyle(QStringLiteral("Fusion"));
    app.setWindowIcon(QIcon(QStringLiteral(":/logo/merise-studio-icone.svg")));

    // Initialize persisted settings & theme before creating the main window
    merise::SettingsManager::instance();

    merise::MainWindow w;
    w.show();
    return app.exec();
}
