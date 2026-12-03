#include "CpuPage.h"
#include "../../ui/widgets/PageWidgets.h"
#include "../../ui/widgets/AetherGauge.h"
#include "../../ui/widgets/AetherProgressBar.h"
#include "../../ui/widgets/InstalledMemory.h"
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QTimer>
#include <QVBoxLayout>
#include <windows.h>
#include <intrin.h>
#include <powrprof.h>
#include <algorithm>
#include <array>
#include <cstring>
#include <vector>

namespace {
quint64 timeValue(const FILETIME& time)
{
    ULARGE_INTEGER value{};
    value.LowPart = time.dwLowDateTime;
    value.HighPart = time.dwHighDateTime;
    return value.QuadPart;
}

QString cpuName()
{
    std::array<int, 4> registers{};
    char name[49] = {};
    __cpuidex(registers.data(), 0x80000000, 0);
    if (static_cast<unsigned int>(registers[0]) < 0x80000004)
        return "N/A";
    for (int i = 0; i < 3; ++i) {
        __cpuidex(registers.data(), 0x80000002 + i, 0);
        std::memcpy(name + i * 16, registers.data(), 16);
    }
    return QString::fromLatin1(name).trimmed();
}

QFrame* makeCard(const QString& title, QLabel*& value)
{
    auto* card = new AetherMetricCard(title);
    value = card->valueLabel();
    value->setObjectName("cpuValue");
    return card;
}

int physicalCoreCount()
{
    DWORD bytes = 0;
    GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &bytes);
    if (GetLastError() != ERROR_INSUFFICIENT_BUFFER || !bytes) return 0;
    std::vector<BYTE> buffer(bytes);
    auto* first = reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buffer.data());
    if (!GetLogicalProcessorInformationEx(RelationProcessorCore, first, &bytes)) return 0;
    int count = 0;
    for (DWORD offset = 0; offset < bytes;) {
        auto* info = reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buffer.data() + offset);
        if (!info->Size) break;
        if (info->Relationship == RelationProcessorCore) ++count;
        offset += info->Size;
    }
    return count;
}

bool usageBetween(const CpuTimes& old, const CpuTimes& now, double& usage)
{
    if (now.idle < old.idle || now.kernel < old.kernel || now.user < old.user)
        return false;
    const quint64 idle = now.idle - old.idle;
    const quint64 total = now.kernel - old.kernel + now.user - old.user;
    if (!total || idle > total)
        return false;
    usage = 100.0 * static_cast<double>(total - idle) / total;
    return true;
}

// Layout of Windows SYSTEM_PROCESSOR_PERFORMANCE_INFORMATION (class 8).
struct ProcessorPerformance {
    LARGE_INTEGER idle, kernel, user, dpc, interrupt;
    ULONG interruptCount;
};

// MinGW's powrprof.h declares the API, but omits this Windows output record.
struct ProcessorPowerInformation {
    ULONG number, MaxMhz, CurrentMhz, MhzLimit, MaxIdleState, CurrentIdleState;
};

bool readLogicalProcessors(QVector<CpuTimes>& values)
{
    using Query = LONG (NTAPI*)(ULONG, PVOID, ULONG, PULONG);
    HMODULE module = GetModuleHandleW(L"ntdll.dll");
    auto query = module ? reinterpret_cast<Query>(GetProcAddress(module, "NtQuerySystemInformation")) : nullptr;
    const DWORD count = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
    if (!query || !count)
        return false;
    QVector<ProcessorPerformance> samples(static_cast<qsizetype>(count));
    ULONG returned = 0;
    ULONG bytes = static_cast<ULONG>(samples.size() * sizeof(ProcessorPerformance));
    if (query(8, samples.data(), bytes, &returned) < 0 ||
        (returned && returned % sizeof(ProcessorPerformance)))
        return false;
    qsizetype actual = returned
        ? std::min<qsizetype>(samples.size(), returned / sizeof(ProcessorPerformance))
        : samples.size();
    values.resize(actual);
    for (qsizetype i = 0; i < actual; ++i)
        values[i] = {static_cast<quint64>(samples[i].idle.QuadPart),
                     static_cast<quint64>(samples[i].kernel.QuadPart),
                     static_cast<quint64>(samples[i].user.QuadPart)};
    return !values.isEmpty();
}
}

CpuPage::CpuPage(QWidget* parent) : QWidget(parent)
{
    setObjectName("cpuPage");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(30, 30, 30, 30);
    layout->setSpacing(14);
    auto* heading = new QLabel(AetherI18n::text("CPU"), this);
    heading->setObjectName("cpuHeading");
    layout->addWidget(heading);
    auto* subtitle = new QLabel(AetherI18n::text("Processor monitoring"), this);
    subtitle->setObjectName("cpuSubtitle");
    layout->addWidget(subtitle);

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto* content = new QWidget(scroll);
    auto* inner = new QVBoxLayout(content);
    inner->setContentsMargins(0, 0, 8, 0);
    inner->setSpacing(14);
    auto* row = new QHBoxLayout;
    row->setSpacing(12);
    auto* usagePanel = new QFrame(this);
    usagePanel->setObjectName("sensorCard");
    auto* usageRow = new QHBoxLayout(usagePanel);
    usageRow->setContentsMargins(12, 9, 12, 9);
    usageGauge = new AetherGauge(AetherTheme::primary, usagePanel);
    usageGauge->setCaption("LOAD");
    usageRow->addWidget(usageGauge);
    auto* usageLabels = new QVBoxLayout;
    usageLabels->addWidget(PageWidgets::metricHeader(
        PageWidgets::section("CPU Usage", usagePanel),
        "Indica la percentuale di capacità del processore attualmente utilizzata.", usagePanel));
    usageValue = new QLabel("N/A", usagePanel);
    usageValue->setObjectName("cpuValue");
    usageLabels->addWidget(usageValue);
    usageLabels->addStretch();
    usageRow->addLayout(usageLabels, 1);
    row->addWidget(usagePanel, 1);
    row->addWidget(makeCard("Current Frequency", currentFrequencyValue), 1);
    row->addWidget(makeCard("Base Reference · Windows", maximumFrequencyValue), 1);
    row->addWidget(makeCard("Turbo Maximum", turboFrequencyValue), 1);
    inner->addLayout(row);
    auto* frequencies = new QHBoxLayout;
    frequencies->setSpacing(12);
    frequencies->addWidget(makeCard("Processor", processorValue), 2);
    frequencies->addWidget(makeCard("Physical Cores", physicalCoresValue), 1);
    frequencies->addWidget(makeCard("Logical Processors", threadsValue), 1);
    frequencies->addWidget(makeCard("Total RAM", memoryValue), 1);
    inner->addLayout(frequencies);
    graphHeading = new QLabel(AetherI18n::text("CPU Usage · Last 60 seconds"), content);
    graphHeading->setObjectName("cpuSection");
    inner->addWidget(graphHeading);
    graph = new AetherChartWidget(AetherTheme::primary, 100, content);
    inner->addWidget(graph);
    auto* coresTitle = new QLabel(AetherI18n::text("Logical Processor Usage"), content);
    coresTitle->setObjectName("cpuSection");
    inner->addWidget(PageWidgets::metricHeader(coresTitle,
        "Ogni barra mostra il carico di un singolo processore logico.", content));
    coreStatus = new QLabel(AetherI18n::text("Collecting samples..."), content);
    coreStatus->setObjectName("cpuSubtitle");
    inner->addWidget(coreStatus);
    coreGrid = new QGridLayout;
    coreGrid->setSpacing(10);
    inner->addLayout(coreGrid);
    inner->addStretch();
    scroll->setWidget(content);
    layout->addWidget(scroll, 1);



    processorValue->setText(cpuName());
    const int cores = physicalCoreCount();
    physicalCoresValue->setText(cores ? QString::number(cores) : "N/A");
    threadsValue->setText(QString::number(GetActiveProcessorCount(ALL_PROCESSOR_GROUPS)));
    maximumFrequencyValue->setToolTip(AetherI18n::text(
        "Valore MaxMhz esposto da Windows; non rappresenta una misura affidabile del turbo."));
    turboFrequencyValue->setText("N/A");
    MEMORYSTATUSEX memory{};
    memory.dwLength = sizeof(memory);
    memoryValue->setText(GlobalMemoryStatusEx(&memory)
        ? InstalledMemory::nominalLabel(memory.ullTotalPhys) : "N/A");
    updateMetrics();
    updateTimer = new QTimer(this);
    connect(updateTimer, &QTimer::timeout, this, [this] { updateMetrics(); });
    updateTimer->start(1000);
}

void CpuPage::setRefreshInterval(int milliseconds) { updateTimer->setInterval(milliseconds); }
QString CpuPage::processorName() const { return processorValue->text(); }
void CpuPage::setShowGraphs(bool show)
{
    graphHeading->setVisible(show);
    graph->setVisible(show);
}

void CpuPage::setReducedMotion(bool reduced)
{
    reducedMotion_ = reduced;
    for (auto* bar : coreBars) bar->setReducedMotion(reduced);
}

void CpuPage::updateMetrics()
{
    FILETIME idle{}, kernel{}, user{};
    if (GetSystemTimes(&idle, &kernel, &user)) {
        CpuTimes now{timeValue(idle), timeValue(kernel), timeValue(user)};
        double usage = 0;
        if (hasTotalSample && usageBetween(previousTotalTimes, now, usage)) {
            usageValue->setText(QString::number(usage, 'f', 1) + "%");
            usageGauge->setPercent(usage);
            graph->add(usage);
            emit usageSample(usage);
        }
        previousTotalTimes = now;
        hasTotalSample = true;
    } else {
        usageValue->setText("N/A");
        usageGauge->setPercent(-1);
        hasTotalSample = false;
    }

    QVector<CpuTimes> cores;
    if (readLogicalProcessors(cores)) {
        if (coreBars.size() != cores.size()) {
            for (auto* bar : coreBars) delete bar;
            coreBars.clear();
            for (qsizetype i = 0; i < cores.size(); ++i) {
                auto* bar = new AetherProgressBar(AetherTheme::primary, this);
                bar->setTextVisible(true);
                bar->setReducedMotion(reducedMotion_);
                bar->setFormat(QString("CPU %1 · --").arg(i));
                coreGrid->addWidget(bar, static_cast<int>(i / 2), static_cast<int>(i % 2));
                coreBars.append(bar);
            }
        }
        coreStatus->hide();
        if (previousCoreTimes.size() == cores.size())
            for (qsizetype i = 0; i < cores.size(); ++i) {
                double usage = 0;
                if (usageBetween(previousCoreTimes[i], cores[i], usage)) {
                    int rounded = static_cast<int>(usage + 0.5);
                    coreBars[i]->setSmoothValue(rounded);
                    coreBars[i]->setFormat(QString("CPU %1 · %2%").arg(i).arg(rounded));
                } else coreBars[i]->setFormat(QString("CPU %1 · N/A").arg(i));
            }
        previousCoreTimes = cores;
    } else {
        coreStatus->setText(AetherI18n::text("Logical processor data unavailable"));
        coreStatus->show();
        previousCoreTimes.clear();
        for (qsizetype i = 0; i < coreBars.size(); ++i)
            coreBars[i]->setFormat(QString("CPU %1 · N/A").arg(i));
    }

    DWORD count = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
    QVector<ProcessorPowerInformation> power(static_cast<qsizetype>(count));
    if (count && CallNtPowerInformation(ProcessorInformation, nullptr, 0, power.data(),
        static_cast<ULONG>(power.size() * sizeof(ProcessorPowerInformation))) == 0) {
        quint64 currentSum = 0;
        ULONG currentCount = 0, maximum = 0;
        for (const auto& processor : power) {
            if (processor.CurrentMhz) {
                currentSum += processor.CurrentMhz;
                ++currentCount;
            }
            maximum = std::max(maximum, processor.MaxMhz);
        }
        currentFrequencyValue->setText(currentCount
            ? QString::number(static_cast<double>(currentSum) / currentCount / 1000.0, 'f', 2) + " GHz" : "N/A");
        maximumFrequencyValue->setText(maximum ? QString::number(maximum / 1000.0, 'f', 2) + " GHz" : "N/A");
        emit frequencySample(currentFrequencyValue->text());
    } else {
        currentFrequencyValue->setText("N/A");
        maximumFrequencyValue->setText("N/A");
    }
}
