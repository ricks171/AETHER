#include <QApplication>
#include "ui/windows/MainWindow.h"
#include "ui/widgets/AetherTheme.h"
#include "i18n/AetherI18n.h"
#include <QSettings>
#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setWindowIcon(QIcon(":/icons/aether.png"));
    app.setApplicationVersion("3.0.0");
    app.setStyleSheet(AetherTheme::styleSheet());
    QSettings settings("AETHER", "Hardware Monitor");
    if (!settings.value("englishGraphsUpdate20261202", false).toBool()) {
        settings.setValue("language", "en");
        settings.setValue("showGraphs", true);
        settings.setValue("reduceMotion", false);
        settings.setValue("englishGraphsUpdate20261202", true);
        settings.sync();
    }
    QString startupLanguage = settings.value("language", "en").toString();
    if (!settings.value("englishStartupUpdate20261203", false).toBool()) {
        startupLanguage = "en";
        settings.setValue("language", "en");
        settings.setValue("englishStartupUpdate20261203", true);
        settings.sync();
    }
    AetherI18n::load(app, startupLanguage);

    MainWindow window;
    window.show();

    return app.exec();
}
