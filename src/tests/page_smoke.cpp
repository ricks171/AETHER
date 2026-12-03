#include "../ui/windows/MainWindow.h"
#include "../ui/widgets/AetherTheme.h"
#include "../ui/widgets/AetherSidebar.h"
#include "../ui/widgets/AetherGauge.h"
#include "../ui/widgets/PageWidgets.h"
#include "../i18n/AetherI18n.h"
#include "../pages/cpu/CpuPage.h"
#include "../pages/gpu/GpuPage.h"
#include "../pages/ram/RamPage.h"
#include "../pages/storage/StoragePage.h"
#include "../pages/network/NetworkPage.h"
#include "../pages/settings/SettingsPage.h"
#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QProgressBar>
#include <QCheckBox>
#include <QComboBox>
#include <QFileInfo>
#include <QDir>
#include <QDialog>
#include <QNetworkInterface>
#include <QSettings>
#include <QStackedWidget>
#include <QTimer>
#include <QToolButton>
#include <cstdio>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setStyleSheet(AetherTheme::styleSheet());
    if (PageWidgets::bytes(1'000'000) != "1.0 MB" ||
        PageWidgets::bytes(1'000'000'000) != "1.0 GB" ||
        PageWidgets::bytes(1'000'000'000'000) != "1.0 TB" ||
        PageWidgets::bytes(PageWidgets::mebibytesToBytes(1'024)) != "1.1 GB" ||
        PageWidgets::megabytes(2'500'000) != 2.5) {
        std::fputs("Decimal unit formatting failed\n", stderr);
        return 12;
    }
    QSettings::setDefaultFormat(QSettings::IniFormat);
    const QString testSettings = QCoreApplication::applicationDirPath() + "/smoke_settings";
    QDir().mkpath(testSettings);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, testSettings);
    {
        QSettings initial("AETHER", "Hardware Monitor");
        initial.setValue("refreshMs", 1000);
        initial.setValue("showGraphs", true);
        initial.setValue("compactSidebar", false);
        initial.setValue("language", "it");
        initial.sync();
    }
    const QList<QPair<QString, QString>> languageChecks{
        {"it", "Impostazioni"}, {"en", "Settings"},
        {"fr", "Paramètres"}, {"de", "Einstellungen"}, {"es", "Ajustes"}};
    for (const auto& [code, expected] : languageChecks)
        if (!AetherI18n::load(app, code) || AetherI18n::text("Settings") != expected) {
            std::fputs("Translation catalog failed\n", stderr);
            return 13;
        }
    AetherI18n::load(app, "it");
    MainWindow window;
    auto* stack = window.findChild<QStackedWidget*>("pages");
    const auto buttons = window.findChildren<QPushButton*>("navButton");
    if (!stack || stack->count() != 7 || buttons.size() != 7) {
        std::fputs("Navigation structure failed\n", stderr);
        return 1;
    }
    for (int i = 0; i < buttons.size(); ++i) {
        buttons[i]->click();
        if (stack->currentIndex() != i) {
            std::fprintf(stderr, "Navigation failed at %d\n", i);
            return 2;
        }
    }
    if (!dynamic_cast<CpuPage*>(stack->widget(1)) ||
        !dynamic_cast<GpuPage*>(stack->widget(2)) ||
        !dynamic_cast<RamPage*>(stack->widget(3)) ||
        !dynamic_cast<StoragePage*>(stack->widget(4)) ||
        !dynamic_cast<NetworkPage*>(stack->widget(5)) ||
        !dynamic_cast<SettingsPage*>(stack->widget(6))) {
        std::fputs("Page type failed\n", stderr);
        return 3;
    }
    buttons[0]->click();
    auto* helpButton = stack->widget(0)->findChild<QToolButton*>("dashboardHelpButton");
    bool helpOpened = false;
    if (helpButton) {
        QTimer::singleShot(0, &app, [&] {
            auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if (!dialog) return;
            const auto title = dialog->findChild<QLabel*>("dashboardHelpTitle");
            helpOpened = dialog->objectName() == "dashboardHelpDialog" && title &&
                         title->text() == AetherI18n::text("Dashboard help") &&
                         dialog->findChildren<QFrame*>("dashboardHelpItem").size() == 12;
            dialog->accept();
        });
        helpButton->click();
    }
    if (!helpOpened) {
        std::fputs("Dashboard help failed\n", stderr);
        return 16;
    }
    QTimer::singleShot(2500, &app, &QCoreApplication::quit);
    app.exec();
    const auto dashboard = stack->widget(0)->findChildren<QLabel*>("metricValue");
    QList<AetherGauge*> gauges;
    for (auto* child : stack->widget(0)->findChildren<QWidget*>())
        if (auto* gauge = dynamic_cast<AetherGauge*>(child)) gauges.append(gauge);
    if (dashboard.size() != 3 || gauges.size() != 2 || gauges[0]->percent() < 0 ||
        dashboard[0]->text() == "N/A") {
        std::fputs("Dashboard sampling failed\n", stderr);
        return 4;
    }
    const auto cpu = stack->widget(1)->findChildren<QLabel*>("cpuValue");
    if (cpu.isEmpty() || cpu[0]->text() == "--") {
        std::fputs("CPU sampling failed\n", stderr);
        return 5;
    }
    const auto ram = stack->widget(3)->findChildren<QLabel*>("sensorValue");
    if (ram.size() != 7 || ram[0]->text() == "N/A" || ram[3]->text() == "N/A") {
        std::fputs("RAM sampling failed\n", stderr);
        return 6;
    }
    const auto storage = stack->widget(4)->findChildren<QProgressBar*>();
    if (storage.isEmpty()) {
        std::fputs("Storage enumeration failed\n", stderr);
        return 7;
    }
    const auto gpu = stack->widget(2)->findChildren<QLabel*>("sensorValue");
    if (QFileInfo::exists("C:/Windows/System32/nvidia-smi.exe") &&
        (gpu.size() != 7 || gpu[0]->text() == "N/A")) {
        std::fputs("NVIDIA sampling failed\n", stderr);
        return 8;
    }
    bool hasActiveAdapter = false;
    for (const auto& adapter : QNetworkInterface::allInterfaces())
        hasActiveAdapter |= (adapter.flags() & QNetworkInterface::IsUp) &&
                            !(adapter.flags() & QNetworkInterface::IsLoopBack);
    const auto network = stack->widget(5)->findChildren<QLabel*>("sensorValue");
    if (hasActiveAdapter && (network.size() != 4 || network[2]->text() == "N/A")) {
        std::fputs("Network sampling failed\n", stderr);
        return 9;
    }
    if (stack->widget(6)->findChildren<QComboBox*>().size() != 2 ||
        stack->widget(6)->findChildren<QCheckBox*>().size() != 5) {
        std::fputs("Settings controls failed\n", stderr);
        return 10;
    }
    auto* interval = stack->widget(6)->findChild<QComboBox*>("refreshInterval");
    const auto checks = stack->widget(6)->findChildren<QCheckBox*>();
    interval->setCurrentIndex(1);
    checks[0]->setChecked(false);
    checks[1]->setChecked(false);
    checks[2]->setChecked(true);
    checks[3]->setChecked(true);
    QSettings stored("AETHER", "Hardware Monitor");
    stored.sync();
    const auto* sidebar = window.findChild<QWidget*>("sidebar");
    const auto infoButtons = window.findChildren<QToolButton*>("metricInfo");
    bool infoHidden = !infoButtons.isEmpty();
    for (auto* button : infoButtons) infoHidden &= button->isHidden();
    if (stored.value("refreshMs").toInt() != 2000 || stored.value("showGraphs").toBool() ||
        stored.value("showDescriptions").toBool() || !infoHidden ||
        !stored.value("reduceMotion").toBool() ||
        !stored.value("compactSidebar").toBool() || !sidebar || sidebar->width() != 72) {
        std::fputs("Settings persistence failed\n", stderr);
        return 11;
    }
    auto* advanced = stack->widget(3)->findChild<QToolButton*>("advancedToggle");
    if (!advanced || advanced->isChecked()) {
        std::fputs("RAM advanced section failed\n", stderr);
        return 14;
    }
    auto* language = stack->widget(6)->findChild<QComboBox*>("languageSelector");
    language->setCurrentIndex(language->findData("fr"));
    QMetaObject::invokeMethod(language, "activated", Q_ARG(int, language->currentIndex()));
    app.processEvents();
    stored.sync();
    if (stored.value("language").toString() != "fr" ||
        !window.windowTitle().contains("Moniteur matériel")) {
        std::fputs("Language switching failed\n", stderr);
        return 15;
    }
    std::puts("Navigation, Dashboard, CPU, GPU, RAM, Storage, Network, Settings: OK");
    return 0;
}
