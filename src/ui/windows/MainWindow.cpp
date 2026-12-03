#include "MainWindow.h"
#include "../widgets/AetherSidebar.h"
#include "../widgets/AetherChartWidget.h"
#include "../widgets/AetherGauge.h"
#include "../widgets/AetherProgressBar.h"
#include "../../i18n/AetherI18n.h"
#include "../../pages/dashboard/DashboardPage.h"
#include "../../pages/cpu/CpuPage.h"
#include "../../pages/gpu/GpuPage.h"
#include "../../pages/ram/RamPage.h"
#include "../../pages/storage/StoragePage.h"
#include "../../pages/network/NetworkPage.h"
#include "../../pages/settings/SettingsPage.h"
#include <QHBoxLayout>
#include <QApplication>
#include <QResizeEvent>
#include <QSettings>
#include <QStackedWidget>
#include <QToolButton>
#include <QTimer>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    resize(1280, 800);
    setMinimumSize(900, 600);
    buildUi(0);
}

void MainWindow::buildUi(int selectedPage)
{
    setWindowTitle(AetherI18n::text("AETHER 3.0 | Hardware Monitor"));
    if (QWidget* previous = takeCentralWidget()) {
        sidebar_ = nullptr;
        delete previous;
    }
    auto* central = new QWidget(this);
    central->setObjectName("central");
    auto* root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    sidebar_ = new AetherSidebar(central);
    auto* pages = new QStackedWidget(central);
    pages->setObjectName("pages");
    auto* dashboard = new DashboardPage(pages);
    auto* cpu = new CpuPage(pages);
    auto* gpu = new GpuPage(pages);
    auto* ram = new RamPage(pages);
    auto* storage = new StoragePage(pages);
    auto* network = new NetworkPage(pages);
    auto* settings = new SettingsPage(pages);
    for (QWidget* page : std::initializer_list<QWidget*>{dashboard, cpu, gpu, ram,
                                                          storage, network, settings})
        pages->addWidget(page);
    for (int i = 0; i < sidebar_->buttons().size(); ++i)
        connect(sidebar_->buttons()[i], &QPushButton::clicked, this,
                [this, pages, i] { pages->setCurrentIndex(i); sidebar_->setCurrentIndex(i); });
    root->addWidget(sidebar_);
    root->addWidget(pages, 1);
    setCentralWidget(central);

    dashboard->setCpuName(cpu->processorName());
    connect(cpu, &CpuPage::usageSample, dashboard, &DashboardPage::onCpuUsage);
    connect(cpu, &CpuPage::frequencySample, dashboard, &DashboardPage::onCpuFrequency);
    connect(gpu, &GpuPage::sampleUpdated, dashboard, &DashboardPage::onGpuSample);
    connect(gpu, &GpuPage::dataUnavailable, dashboard, &DashboardPage::onGpuUnavailable);
    connect(ram, &RamPage::sampleUpdated, dashboard, &DashboardPage::onRamSample);
    connect(storage, &StoragePage::sampleUpdated, dashboard, &DashboardPage::onStorageSample);
    connect(network, &NetworkPage::sampleUpdated, dashboard, &DashboardPage::onNetworkSample);

    const auto applyPreferences = [=, this](int milliseconds, bool showGraphs,
                                            bool reducedMotion, bool compactSidebar) {
        dashboard->setRefreshInterval(milliseconds);
        cpu->setRefreshInterval(milliseconds);
        gpu->setRefreshInterval(milliseconds);
        ram->setRefreshInterval(milliseconds);
        storage->setRefreshInterval(milliseconds);
        network->setRefreshInterval(milliseconds);
        dashboard->setShowGraphs(showGraphs);
        cpu->setShowGraphs(showGraphs);
        gpu->setShowGraphs(showGraphs);
        ram->setShowGraphs(showGraphs);
        network->setShowGraphs(showGraphs);
        cpu->setReducedMotion(reducedMotion);
        for (auto* widget : findChildren<QWidget*>()) {
            if (auto* chart = dynamic_cast<AetherChartWidget*>(widget))
                chart->setReducedMotion(reducedMotion);
            if (auto* gauge = dynamic_cast<AetherGauge*>(widget))
                gauge->setReducedMotion(reducedMotion);
            if (auto* bar = dynamic_cast<AetherProgressBar*>(widget))
                bar->setReducedMotion(reducedMotion);
        }
        sidebar_->setReducedMotion(reducedMotion);
        ram->setReducedMotion(reducedMotion);
        storage->setReducedMotion(reducedMotion);
        compactPreference_ = compactSidebar;
        sidebar_->setCompact(compactPreference_ || width() < 1020);
    };
    connect(settings, &SettingsPage::preferencesChanged, this, applyPreferences);
    const auto applyDescriptions = [this](bool visible) {
        for (auto* button : findChildren<QToolButton*>("metricInfo")) button->setVisible(visible);
    };
    connect(settings, &SettingsPage::descriptionsChanged, this, applyDescriptions);
    connect(settings, &SettingsPage::languageChanged, this,
            [this, pages](const QString& language) {
        const int page = pages->currentIndex();
        QTimer::singleShot(0, this, [this, language, page] {
            if (AetherI18n::load(*qApp, language)) buildUi(page);
        });
    });
    QSettings saved("AETHER", "Hardware Monitor");
    const int interval = saved.value("refreshMs", 1000).toInt();
    applyPreferences(interval == 2000 || interval == 5000 ? interval : 1000,
                     saved.value("showGraphs", true).toBool(),
                     saved.value("reduceMotion", false).toBool(),
                     saved.value("compactSidebar", false).toBool());
    applyDescriptions(saved.value("showDescriptions", true).toBool());
    if (selectedPage >= 0 && selectedPage < pages->count()) {
        pages->setCurrentIndex(selectedPage);
        sidebar_->setCurrentIndex(selectedPage);
    }
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);
    if (sidebar_) sidebar_->setCompact(compactPreference_ || width() < 1020);
}
