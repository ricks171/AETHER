#include "SettingsPage.h"
#include "../../ui/widgets/PageWidgets.h"
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QLabel>
#include <QSettings>
#include <QVBoxLayout>

namespace {
const QString runKey = "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run";
QSettings preferences() { return QSettings("AETHER", "Hardware Monitor"); }
}

SettingsPage::SettingsPage(QWidget* parent) : QWidget(parent)
{
    auto* body = PageWidgets::page(this, "Settings", "Monitoring, appearance and startup");
    auto* monitoring = new QFrame(this);
    monitoring->setObjectName("sensorCard");
    auto* monitorBox = new QVBoxLayout(monitoring);
    monitorBox->setSpacing(14);
    monitorBox->addWidget(PageWidgets::section("Monitoring", monitoring));
    monitorBox->addWidget(new QLabel(AetherI18n::text("Sensor refresh interval"), monitoring));
    interval = new QComboBox(monitoring);
    interval->setObjectName("refreshInterval");
    interval->addItem(AetherI18n::text("1 second"), 1000);
    interval->addItem(AetherI18n::text("2 seconds"), 2000);
    interval->addItem(AetherI18n::text("5 seconds"), 5000);
    const auto saved = preferences();
    int current = interval->findData(saved.value("refreshMs", 1000).toInt());
    interval->setCurrentIndex(current < 0 ? 0 : current);
    monitorBox->addWidget(interval);
    graphs = new QCheckBox(AetherI18n::text("Show history graphs"), monitoring);
    graphs->setChecked(saved.value("showGraphs", true).toBool());
    monitorBox->addWidget(graphs);
    descriptions = new QCheckBox(AetherI18n::text("Mostra descrizioni delle metriche"), monitoring);
    descriptions->setObjectName("showDescriptions");
    descriptions->setChecked(saved.value("showDescriptions", true).toBool());
    monitorBox->addWidget(descriptions);
    body->addWidget(monitoring);

    auto* appearance = new QFrame(this);
    appearance->setObjectName("sensorCard");
    auto* appearanceBox = new QVBoxLayout(appearance);
    appearanceBox->setSpacing(14);
    appearanceBox->addWidget(PageWidgets::section("Appearance", appearance));
    auto* theme = new QLabel(AetherI18n::text("Theme  ·  AETHER graphite"), appearance);
    theme->setObjectName("pageHint");
    appearanceBox->addWidget(theme);
    reducedMotion = new QCheckBox(AetherI18n::text("Reduce interface animations"), appearance);
    reducedMotion->setChecked(saved.value("reduceMotion", false).toBool());
    appearanceBox->addWidget(reducedMotion);
    compactSidebar = new QCheckBox(AetherI18n::text("Use compact sidebar"), appearance);
    compactSidebar->setChecked(saved.value("compactSidebar", false).toBool());
    appearanceBox->addWidget(compactSidebar);
    body->addWidget(appearance);

    auto* languageFrame = new QFrame(this);
    languageFrame->setObjectName("sensorCard");
    auto* languageBox = new QVBoxLayout(languageFrame);
    languageBox->addWidget(PageWidgets::section("Lingua", languageFrame));
    language = new QComboBox(languageFrame);
    language->setObjectName("languageSelector");
    language->addItem("Italiano", "it");
    language->addItem("English", "en");
    language->addItem("Français", "fr");
    language->addItem("Deutsch", "de");
    language->addItem("Español", "es");
    const int selectedLanguage = language->findData(saved.value("language", "en").toString());
    language->setCurrentIndex(selectedLanguage < 0 ? language->findData("en") : selectedLanguage);
    languageBox->addWidget(language);
    body->addWidget(languageFrame);

    auto* startupFrame = new QFrame(this);
    startupFrame->setObjectName("sensorCard");
    auto* startupBox = new QVBoxLayout(startupFrame);
    startupBox->addWidget(PageWidgets::section("Startup", startupFrame));
    startup = new QCheckBox(AetherI18n::text("Launch AETHER when I sign in to Windows"), startupFrame);
    QSettings run(runKey, QSettings::NativeFormat);
    const QString command = run.value("AETHER").toString();
    startup->setChecked(QDir::fromNativeSeparators(command).contains(
        QCoreApplication::applicationFilePath(), Qt::CaseInsensitive));
    startupBox->addWidget(startup);
    body->addWidget(startupFrame);

    auto* about = new QFrame(this);
    about->setObjectName("sensorCard");
    auto* aboutBox = new QVBoxLayout(about);
    aboutBox->addWidget(PageWidgets::section("About", about));
    auto* details = new QLabel(AetherI18n::text(
        "AETHER 3.0 · Hardware Monitor\nWindows · C++20 · Qt 6.12.1"), about);
    details->setObjectName("pageHint");
    aboutBox->addWidget(details);
    body->addWidget(about);

    status = new QLabel(AetherI18n::text("Settings are saved automatically."), this);
    status->setObjectName("pageHint");
    body->addWidget(status);
    body->addStretch();
    connect(interval, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { savePreferences(); });
    connect(graphs, &QCheckBox::toggled, this, [this] { savePreferences(); });
    connect(descriptions, &QCheckBox::toggled, this, [this] { savePreferences(); });
    connect(reducedMotion, &QCheckBox::toggled, this, [this] { savePreferences(); });
    connect(compactSidebar, &QCheckBox::toggled, this, [this] { savePreferences(); });
    connect(startup, &QCheckBox::toggled, this, [this](bool on) { setWindowsStartup(on); });
    connect(language, QOverload<int>::of(&QComboBox::activated), this, [this](int) {
        QSettings saved = preferences();
        const QString code = language->currentData().toString();
        saved.setValue("language", code);
        saved.sync();
        if (saved.status() == QSettings::NoError) emit languageChanged(code);
        else status->setText(AetherI18n::text("Impossibile salvare la lingua."));
    });
}

void SettingsPage::savePreferences()
{
    QSettings saved = preferences();
    const int milliseconds = interval->currentData().toInt();
    saved.setValue("refreshMs", milliseconds);
    saved.setValue("showGraphs", graphs->isChecked());
    saved.setValue("showDescriptions", descriptions->isChecked());
    saved.setValue("reduceMotion", reducedMotion->isChecked());
    saved.setValue("compactSidebar", compactSidebar->isChecked());
    saved.sync();
    status->setText(saved.status() == QSettings::NoError ?
        AetherI18n::text("Settings saved.") : AetherI18n::text("Could not save settings."));
    emit preferencesChanged(milliseconds, graphs->isChecked(),
                            reducedMotion->isChecked(), compactSidebar->isChecked());
    emit descriptionsChanged(descriptions->isChecked());
}

void SettingsPage::setWindowsStartup(bool enabled)
{
    QSettings run(runKey, QSettings::NativeFormat);
    const QString existing = run.value("AETHER").toString();
    if (enabled) {
        const QString path = QCoreApplication::applicationFilePath().replace('/', '\\');
        run.setValue("AETHER", '"' + path + '"');
    } else if (QDir::fromNativeSeparators(existing).contains(
                   QCoreApplication::applicationFilePath(), Qt::CaseInsensitive)) {
        run.remove("AETHER");
    }
    run.sync();
    status->setText(run.status() == QSettings::NoError ?
        (enabled ? AetherI18n::text("Windows startup enabled.") :
                   AetherI18n::text("Windows startup disabled.")) :
        AetherI18n::text("Could not change Windows startup."));
    if (run.status() != QSettings::NoError) {
        startup->blockSignals(true);
        startup->setChecked(!enabled);
        startup->blockSignals(false);
    }
}
