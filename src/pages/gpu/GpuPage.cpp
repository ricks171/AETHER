#include "GpuPage.h"
#include "../../ui/widgets/PageWidgets.h"
#include "../../ui/widgets/AetherGauge.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QProcess>
#include <QStandardPaths>
#include <QTimer>
#include <QVBoxLayout>
#include <QFileInfo>
#include <limits>

GpuPage::GpuPage(QWidget* parent) : QWidget(parent)
{
    auto* body = PageWidgets::page(this, "GPU", "NVIDIA GPU monitoring");
    auto* row1 = new QHBoxLayout;
    auto* modelCard = PageWidgets::card("Model", name, this);
    modelCard->setMinimumHeight(140);
    row1->addWidget(modelCard, 2, Qt::AlignTop);
    auto* usagePanel = new QFrame(this);
    usagePanel->setObjectName("sensorCard");
    usagePanel->setFixedHeight(140);
    usagePanel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    auto* usageRow = new QHBoxLayout(usagePanel);
    usageRow->setContentsMargins(12, 9, 12, 9);
    usageGauge = new AetherGauge(AetherTheme::gpu, usagePanel);
    usageGauge->setCaption("LOAD");
    usageRow->addWidget(usageGauge);
    auto* usageLabels = new QVBoxLayout;
    usageLabels->addWidget(PageWidgets::metricHeader(
        PageWidgets::section("GPU Usage", usagePanel),
        "Indica la percentuale di lavoro della GPU in questo momento.", usagePanel));
    usage = new QLabel("N/A", usagePanel);
    usage->setObjectName("sensorValue");
    usageLabels->addWidget(usage);
    usageLabels->addStretch();
    usageRow->addLayout(usageLabels, 1);
    row1->addWidget(usagePanel, 1, Qt::AlignTop);
    auto* temperatureCard = PageWidgets::card("Temperature", temperature, this);
    temperatureCard->setMinimumHeight(140);
    row1->addWidget(temperatureCard, 1, Qt::AlignTop);
    body->addLayout(row1);
    auto* row2 = new QHBoxLayout;
    row2->addWidget(PageWidgets::card("VRAM Used / Total", memory, this), 2);
    row2->addWidget(PageWidgets::card("GPU Clock", gpuClock, this), 1);
    row2->addWidget(PageWidgets::card("Memory Clock", memoryClock, this), 1);
    row2->addWidget(PageWidgets::card("Power Draw", power, this), 1);
    body->addLayout(row2);
    status = new QLabel(AetherI18n::text("Collecting samples..."), this);
    status->setObjectName("pageHint");
    body->addWidget(status);
    graphSection = new QWidget(this);
    auto* graphs = new QVBoxLayout(graphSection);
    graphs->setContentsMargins(0, 0, 0, 0);
    graphs->addWidget(PageWidgets::section("GPU Usage · Last 60 seconds", graphSection));
    usageGraph = new AetherChartWidget(AetherTheme::gpu, 100, graphSection);
    graphs->addWidget(usageGraph);
    graphs->addWidget(PageWidgets::section("Temperature · Last 60 seconds (°C)", graphSection));
    temperatureGraph = new AetherChartWidget(AetherTheme::warning, 0, graphSection);
    temperatureGraph->setUnit(" °C");
    graphs->addWidget(temperatureGraph);
    graphs->addWidget(PageWidgets::section("VRAM Usage · Last 60 seconds (%)", graphSection));
    memoryGraph = new AetherChartWidget(AetherTheme::ram, 100, graphSection);
    graphs->addWidget(memoryGraph);
    body->addWidget(graphSection);
    body->addStretch();

    executable = QStandardPaths::findExecutable("nvidia-smi");
    if (executable.isEmpty() && QFileInfo::exists("C:/Windows/System32/nvidia-smi.exe"))
        executable = "C:/Windows/System32/nvidia-smi.exe";
    process = new QProcess(this);
    timer = new QTimer(this);
    timeout = new QTimer(this);
    timeout->setSingleShot(true);
    timeout->setInterval(5000);
    connect(timeout, &QTimer::timeout, this, [this] {
        if (process->state() != QProcess::NotRunning) process->kill();
    });
    timer->setInterval(1000);
    connect(timer, &QTimer::timeout, this, [this] { poll(); });
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this](int code, QProcess::ExitStatus status) {
                timeout->stop();
                if (code == 0 && status == QProcess::NormalExit) parseResult();
                else unavailable();
            });
    connect(process, &QProcess::errorOccurred, this,
            [this](QProcess::ProcessError) { timeout->stop(); unavailable(); });
    poll();
    timer->start();
}

GpuPage::~GpuPage()
{
    timer->stop();
    timeout->stop();
    QObject::disconnect(process, nullptr, this, nullptr);
    if (process->state() != QProcess::NotRunning) {
        process->kill();
        process->waitForFinished(1000);
    }
}

void GpuPage::setRefreshInterval(int milliseconds) { timer->setInterval(milliseconds); }
void GpuPage::setShowGraphs(bool show) { graphSection->setVisible(show); }

void GpuPage::poll()
{
    if (executable.isEmpty()) { unavailable();
        status->setText(AetherI18n::text("NVIDIA-SMI unavailable")); return; }
    if (process->state() != QProcess::NotRunning) return;
    process->start(executable, {"--query-gpu=name,utilization.gpu,temperature.gpu,memory.used,"
                                "memory.total,clocks.gr,clocks.mem,power.draw",
                                "--format=csv,noheader,nounits"});
    timeout->start();
}

void GpuPage::unavailable()
{
    for (auto* label : {name, usage, temperature, memory, gpuClock, memoryClock, power})
        label->setText("N/A");
    usageGauge->setPercent(-1);
    status->setText(AetherI18n::text("GPU data unavailable"));
    usageGraph->setCurrentText("N/A");
    temperatureGraph->setCurrentText("N/A");
    memoryGraph->setCurrentText("N/A");
    emit dataUnavailable();
}

void GpuPage::parseResult()
{
    const QString first = QString::fromUtf8(process->readAllStandardOutput()).section('\n', 0, 0).trimmed();
    const QStringList fields = first.split(',');
    if (fields.size() != 8) { unavailable(); return; }
    const auto number = [&fields](int index, int digits, const QString& unit) {
        bool ok = false;
        const double value = fields[index].trimmed().toDouble(&ok);
        return ok ? QString::number(value, 'f', digits) + unit : QString("N/A");
    };
    name->setText(fields[0].trimmed().isEmpty() ? "N/A" : fields[0].trimmed());
    usage->setText(number(1, 0, "%"));
    bool gaugeOk = false;
    const double gaugeValue = fields[1].trimmed().toDouble(&gaugeOk);
    usageGauge->setPercent(gaugeOk ? gaugeValue : -1);
    temperature->setText(number(2, 0, " °C"));
    gpuClock->setText(number(5, 0, " MHz"));
    memoryClock->setText(number(6, 0, " MHz"));
    power->setText(number(7, 1, " W"));
    bool usedOk = false, totalOk = false, usageOk = false, tempOk = false;
    const double used = fields[3].trimmed().toDouble(&usedOk);
    const double total = fields[4].trimmed().toDouble(&totalOk);
    const double gpuUsage = fields[1].trimmed().toDouble(&usageOk);
    const double temp = fields[2].trimmed().toDouble(&tempOk);
    memory->setText(usedOk && totalOk && total > 0
        ? PageWidgets::bytes(PageWidgets::mebibytesToBytes(used)) + " / " +
          PageWidgets::bytes(PageWidgets::mebibytesToBytes(total)) : "N/A");
    if (usageOk) usageGraph->add(gpuUsage);
    else usageGraph->setCurrentText("N/A");
    if (tempOk) temperatureGraph->add(temp);
    else temperatureGraph->setCurrentText("N/A");
    if (usedOk && totalOk && total > 0) memoryGraph->add(100.0 * used / total);
    else memoryGraph->setCurrentText("N/A");
    status->setText(AetherI18n::text("NVIDIA-SMI · first GPU"));
    const double missing = std::numeric_limits<double>::quiet_NaN();
    emit sampleUpdated(name->text(), usageOk ? gpuUsage : missing,
                       tempOk ? temp : missing, usedOk ? used : missing,
                       totalOk ? total : missing);
}
