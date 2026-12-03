#include "DashboardPage.h"
#include "../../ui/widgets/AetherGauge.h"
#include "../../ui/widgets/AetherProgressBar.h"
#include "../../ui/widgets/AetherDashboardHelpDialog.h"
#include "../../ui/widgets/InstalledMemory.h"
#include "../../ui/widgets/PageWidgets.h"
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QResizeEvent>
#include <QToolButton>
#include <QVBoxLayout>
#include <cmath>

namespace {
QFrame* panel(QWidget* parent)
{
    auto* frame = new QFrame(parent);
    frame->setObjectName("sensorCard");
    frame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Maximum);
    return frame;
}

QVBoxLayout* panelLayout(QFrame* frame)
{
    auto* layout = new QVBoxLayout(frame);
    layout->setContentsMargins(17, 15, 17, 14);
    layout->setSpacing(7);
    return layout;
}

QLabel* label(const QString& text, const char* role, QWidget* parent)
{
    auto* result = new QLabel(AetherI18n::text(text), parent);
    result->setObjectName(role);
    result->setWordWrap(true);
    return result;
}

AetherChartWidget* sparkline(QColor color, double maximum, QWidget* parent)
{
    auto* chart = new AetherChartWidget(color, maximum, parent);
    chart->setCompactMode(true);
    return chart;
}
}

DashboardPage::DashboardPage(QWidget* parent) : QWidget(parent)
{
    auto* body = PageWidgets::page(this, "Dashboard", "Hardware in tempo reale");
    auto* outer = qobject_cast<QVBoxLayout*>(layout());
    auto* title = findChild<QLabel*>("pageTitle");
    outer->removeWidget(title);
    auto* heading = new QHBoxLayout;
    heading->setContentsMargins(0, 0, 0, 0);
    heading->addWidget(title);
    heading->addStretch();
    auto* help = new QToolButton(this);
    help->setObjectName("dashboardHelpButton");
    help->setText("?");
    help->setToolTip(AetherI18n::text("Dashboard help"));
    help->setAccessibleName(help->toolTip());
    help->setCursor(Qt::PointingHandCursor);
    help->setFixedSize(34, 34);
    heading->addWidget(help);
    outer->insertLayout(0, heading);
    connect(help, &QToolButton::clicked, this, [this] {
        AetherDashboardHelpDialog dialog(this);
        dialog.exec();
    });
    monitoring_ = label("Monitoraggio attivo", "pageHint", this);
    body->addWidget(monitoring_);

    auto* host = new QWidget(this);
    host->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Maximum);
    cards_ = new QGridLayout(host);
    cards_->setContentsMargins(0, 0, 0, 0);
    cards_->setHorizontalSpacing(12);
    cards_->setVerticalSpacing(12);
    body->addWidget(host);

    cpuPanel_ = panel(host);
    auto* cpuBox = panelLayout(cpuPanel_);
    cpuBox->addWidget(PageWidgets::metricHeader(label("CPU", "sectionTitle", cpuPanel_),
        "Indica l'utilizzo del processore e la sua frequenza attuale.", cpuPanel_));
    auto* cpuRow = new QHBoxLayout;
    cpuGauge_ = new AetherGauge(AetherTheme::primary, cpuPanel_);
    cpuGauge_->setCaption("LOAD");
    cpuRow->addWidget(cpuGauge_);
    auto* cpuStats = new QVBoxLayout;
    cpuStats->addWidget(label("Frequenza attuale", "sensorTitle", cpuPanel_));
    cpuFrequency_ = label("N/A", "sensorValue", cpuPanel_);
    cpuStats->addWidget(cpuFrequency_);
    cpuStats->addStretch();
    cpuRow->addLayout(cpuStats, 1);
    cpuBox->addLayout(cpuRow);
    cpuMini_ = sparkline(AetherTheme::primary, 100, cpuPanel_);
    cpuBox->addWidget(cpuMini_);

    gpuPanel_ = panel(host);
    auto* gpuBox = panelLayout(gpuPanel_);
    gpuBox->addWidget(PageWidgets::metricHeader(label("GPU", "sectionTitle", gpuPanel_),
        "Mostra utilizzo, temperatura e memoria video della GPU.", gpuPanel_));
    auto* gpuRow = new QHBoxLayout;
    gpuGauge_ = new AetherGauge(AetherTheme::gpu, gpuPanel_);
    gpuGauge_->setCaption("LOAD");
    gpuRow->addWidget(gpuGauge_);
    auto* gpuStats = new QVBoxLayout;
    gpuStats->addWidget(label("Temperatura", "sensorTitle", gpuPanel_));
    gpuTemperature_ = label("N/A", "sensorValue", gpuPanel_);
    gpuStats->addWidget(gpuTemperature_);
    gpuStats->addWidget(label("VRAM", "sensorTitle", gpuPanel_));
    gpuMemory_ = label("N/A", "metricDetail", gpuPanel_);
    gpuStats->addWidget(gpuMemory_);
    gpuStats->addStretch();
    gpuRow->addLayout(gpuStats, 1);
    gpuBox->addLayout(gpuRow);
    gpuMini_ = sparkline(AetherTheme::gpu, 100, gpuPanel_);
    gpuBox->addWidget(gpuMini_);

    ramPanel_ = panel(host);
    auto* ramBox = panelLayout(ramPanel_);
    ramBox->addWidget(PageWidgets::metricHeader(label("RAM", "sectionTitle", ramPanel_),
        "Mostra quanta memoria fisica è attualmente occupata.", ramPanel_));
    ramValue_ = label("N/A", "metricValue", ramPanel_);
    ramBox->addWidget(ramValue_);
    ramAmount_ = label("N/A", "metricDetail", ramPanel_);
    ramBox->addWidget(ramAmount_);
    ramBar_ = new AetherProgressBar(AetherTheme::ram, ramPanel_);
    ramBox->addWidget(ramBar_);
    ramMini_ = sparkline(AetherTheme::ram, 100, ramPanel_);
    ramBox->addWidget(ramMini_);

    storagePanel_ = panel(host);
    auto* storageBox = panelLayout(storagePanel_);
    storageBox->addWidget(PageWidgets::metricHeader(label("Storage", "sectionTitle", storagePanel_),
        "Mostra lo spazio utilizzato nelle unità montate.", storagePanel_));
    storageValue_ = label("N/A", "metricValue", storagePanel_);
    storageBox->addWidget(storageValue_);
    storageAmount_ = label("N/A", "metricDetail", storagePanel_);
    storageBox->addWidget(storageAmount_);
    storageBar_ = new AetherProgressBar(AetherTheme::secondary, storagePanel_);
    storageBox->addWidget(storageBar_);
    storageMini_ = sparkline(AetherTheme::secondary, 100, storagePanel_);
    storageBox->addWidget(storageMini_);

    networkPanel_ = panel(host);
    auto* networkBox = panelLayout(networkPanel_);
    networkBox->addWidget(PageWidgets::metricHeader(
        label("Network · Download", "sectionTitle", networkPanel_),
        "Mostra la velocità di download e upload delle schede attive.", networkPanel_));
    networkValue_ = label("N/A", "metricValue", networkPanel_);
    networkBox->addWidget(networkValue_);
    networkUpload_ = label(AetherI18n::text("Upload %1").arg("N/A"),
                           "metricDetail", networkPanel_);
    networkBox->addWidget(networkUpload_);
    networkMini_ = sparkline(AetherTheme::primary, 0, networkPanel_);
    networkMini_->setUnit(" MB/s");
    networkBox->addWidget(networkMini_);

    auto* overview = panel(this);
    auto* overviewBox = new QGridLayout(overview);
    overviewBox->setContentsMargins(17, 12, 17, 12);
    overviewBox->setHorizontalSpacing(18);
    overviewCpu_ = label("CPU · Rilevamento...", "pageHint", overview);
    overviewGpu_ = label("GPU · Rilevamento...", "pageHint", overview);
    overviewRam_ = label("RAM · Rilevamento...", "pageHint", overview);
    overviewStorage_ = label("Storage · Rilevamento...", "pageHint", overview);
    overviewBox->addWidget(overviewCpu_, 0, 0);
    overviewBox->addWidget(overviewGpu_, 0, 1);
    overviewBox->addWidget(overviewRam_, 1, 0);
    overviewBox->addWidget(overviewStorage_, 1, 1);
    body->addWidget(overview);
    body->addStretch();
    reflow();
}

void DashboardPage::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    reflow();
}

void DashboardPage::reflow()
{
    if (!cards_) return;
    const int mode = width() < 780 ? 1 : width() < 1080 ? 4 : 6;
    if (mode == layoutMode_) return;
    layoutMode_ = mode;
    for (auto* widget : {cpuPanel_, gpuPanel_, ramPanel_, networkPanel_, storagePanel_})
        cards_->removeWidget(widget);
    for (int column = 0; column < 6; ++column) cards_->setColumnStretch(column, column < mode ? 1 : 0);
    if (mode == 6) {
        cards_->addWidget(cpuPanel_, 0, 0, 1, 3);
        cards_->addWidget(gpuPanel_, 0, 3, 1, 3);
        cards_->addWidget(ramPanel_, 1, 0, 1, 2);
        cards_->addWidget(networkPanel_, 1, 2, 1, 2);
        cards_->addWidget(storagePanel_, 1, 4, 1, 2);
    } else if (mode == 4) {
        cards_->addWidget(cpuPanel_, 0, 0, 1, 2);
        cards_->addWidget(gpuPanel_, 0, 2, 1, 2);
        cards_->addWidget(ramPanel_, 1, 0, 1, 2);
        cards_->addWidget(networkPanel_, 1, 2, 1, 2);
        cards_->addWidget(storagePanel_, 2, 0, 1, 4);
    } else {
        cards_->addWidget(cpuPanel_, 0, 0);
        cards_->addWidget(gpuPanel_, 1, 0);
        cards_->addWidget(ramPanel_, 2, 0);
        cards_->addWidget(networkPanel_, 3, 0);
        cards_->addWidget(storagePanel_, 4, 0);
    }
    cards_->invalidate();
}

void DashboardPage::setRefreshInterval(int milliseconds)
{
    monitoring_->setText(AetherI18n::text("●  Monitoraggio attivo · aggiornamento ogni %1 s")
                             .arg(milliseconds / 1000));
}

void DashboardPage::setShowGraphs(bool show)
{
    for (auto* chart : {cpuMini_, gpuMini_, ramMini_, storageMini_, networkMini_})
        chart->setVisible(show);
}

void DashboardPage::setCpuName(const QString& name)
{
    overviewCpu_->setText(AetherI18n::text("CPU · %1").arg(name));
}

void DashboardPage::onCpuUsage(double percent)
{
    cpuGauge_->setPercent(percent);
    cpuMini_->add(percent);
}

void DashboardPage::onCpuFrequency(const QString& frequency)
{
    cpuFrequency_->setText(frequency);
}

void DashboardPage::onGpuSample(const QString& model, double usage, double temperature,
                                 double usedMiB, double totalMiB)
{
    overviewGpu_->setText(AetherI18n::text("GPU · %1").arg(model));
    gpuGauge_->setPercent(usage);
    if (std::isfinite(usage)) gpuMini_->add(usage);
    gpuTemperature_->setText(std::isfinite(temperature)
                                 ? QString::number(temperature, 'f', 1) + " °C" : "N/A");
    gpuMemory_->setText(std::isfinite(usedMiB) && std::isfinite(totalMiB) && totalMiB > 0
                            ? PageWidgets::bytes(PageWidgets::mebibytesToBytes(usedMiB)) + " / " +
                                  PageWidgets::bytes(PageWidgets::mebibytesToBytes(totalMiB))
                            : "N/A");
}

void DashboardPage::onGpuUnavailable()
{
    gpuGauge_->setPercent(-1);
    gpuTemperature_->setText("N/A");
    gpuMemory_->setText("N/A");
    gpuMini_->setCurrentText("N/A");
}

void DashboardPage::onRamSample(quint64 usedBytes, quint64 totalBytes, double percent)
{
    ramValue_->setText(QString::number(percent, 'f', 1) + "%");
    ramAmount_->setText(PageWidgets::bytes(usedBytes));
    ramBar_->setSmoothValue(static_cast<int>(percent + 0.5));
    ramMini_->add(percent);
    overviewRam_->setText(AetherI18n::text("RAM · %1").arg(InstalledMemory::nominalLabel(totalBytes)));
}

void DashboardPage::onStorageSample(quint64 usedBytes, quint64 totalBytes, double,
                                     double, bool, int driveCount)
{
    overviewStorage_->setText(AetherI18n::text("Storage · %1 unità").arg(driveCount));
    if (!totalBytes) {
        storageValue_->setText("N/A");
        storageAmount_->setText("N/A");
        storageMini_->setCurrentText("N/A");
        return;
    }
    const double percent = 100.0 * usedBytes / totalBytes;
    storageValue_->setText(QString::number(percent, 'f', 0) + "%");
    storageAmount_->setText(PageWidgets::bytes(usedBytes) + " / " + PageWidgets::bytes(totalBytes));
    storageBar_->setSmoothValue(static_cast<int>(percent + 0.5));
    storageMini_->add(percent);
}

void DashboardPage::onNetworkSample(double down, double up, quint64, quint64, bool valid)
{
    if (!valid) {
        networkValue_->setText("N/A");
        networkUpload_->setText(AetherI18n::text("Upload %1").arg("N/A"));
        networkMini_->setCurrentText("N/A");
        return;
    }
    networkValue_->setText(PageWidgets::bytes(static_cast<quint64>(down)) + "/s");
    networkUpload_->setText(AetherI18n::text("Upload %1").arg(
        PageWidgets::bytes(static_cast<quint64>(up)) + "/s"));
    networkMini_->add(PageWidgets::megabytes(down));
}
