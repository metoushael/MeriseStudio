#include "src/app/mainwindow.h"
#include "src/core/i18n.h"
#include "src/core/settings.h"

#include <QApplication>
#include <QIcon>
#include <QSettings>
#include <QStyleHints>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("Digital Mind"));
    app.setOrganizationDomain(QStringLiteral("digitalmind.local"));
    app.setApplicationName(QStringLiteral("Merise Studio"));
    app.setApplicationVersion(QStringLiteral("2.0.0"));
    app.setStyle(QStringLiteral("Fusion"));

    QIcon appIcon;
    appIcon.addFile(QStringLiteral(":/logo/merise-studio-icone.png"));
    appIcon.addFile(QStringLiteral(":/logo/merise-studio-icone.svg"));
    app.setWindowIcon(appIcon);

    // Initialize persisted settings, language, color scheme, palette & theme before creating the main window
    auto& sm = merise::SettingsManager::instance();
    // Respect language chosen in Windows Inno Setup installer if present and not overridden
    const QString installerLang = QSettings(QStringLiteral("DigitalMind"), QStringLiteral("MeriseStudio"))
                                      .value(QStringLiteral("installer/language")).toString();
    if (!installerLang.isEmpty() && !QSettings(QStringLiteral("DigitalMind"), QStringLiteral("MeriseStudio"))
                                        .contains(QStringLiteral("language/userChosen"))) {
        sm.mutableSettings().language = installerLang;
        sm.save();
    }
    const QStringList args = app.arguments();
    for (const QString& arg : args) {
        if (arg.startsWith(QStringLiteral("--lang="))) {
            sm.mutableSettings().language = arg.mid(7).trimmed().toLower();
        }
    }
    merise::EnglishTranslator::applyLanguage(sm.settings().language);
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    if (auto* hints = app.styleHints()) {
        hints->setColorScheme(sm.activePalette().isDark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
    }
#endif
    app.setPalette(sm.buildPalette());
    app.setStyleSheet(sm.buildStyleSheet());

    merise::MainWindow w;
    w.setWindowIcon(appIcon);
    w.show();
    return app.exec();
}
