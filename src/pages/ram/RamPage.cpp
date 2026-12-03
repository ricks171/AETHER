#include "RamPage.h"
#include "../../ui/widgets/PageWidgets.h"
#include "../../ui/widgets/AetherProgressBar.h"
#include "../../ui/widgets/InstalledMemory.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <windows.h>
#include <psapi.h>

RamPage::RamPage(QWidget* parent) : QWidget(parent)
{
    auto* body = PageWidgets::page(this, "RAM", "Memoria fisica in tempo reale");
    auto* first = new QHBoxLayout;
    auto* installedCard = PageWidgets::card("Total RAM", total, this);
    static_cast<AetherMetricCard*>(installedCard)->detailLabel()->setText(
        AetherI18n::text("Nominal installed capacity"));
    first->addWidget(installedCard);
    first->addWidget(PageWidgets::card("Used RAM", used, this));
    first->addWidget(PageWidgets::card("Available RAM", available, this));
    first->addWidget(PageWidgets::card("Usage", percentage, this));
    body->addLayout(first);
    body->addWidget(PageWidgets::section("Physical RAM usage", this));
    usageBar = new AetherProgressBar(AetherTheme::ram, this);
    usageBar->setMinimumHeight(24);
    body->addWidget(usageBar);
    graphSection = new QWidget(this);
    auto* graphLayout = new QVBoxLayout(graphSection);
    graphLayout->setContentsMargins(0, 0, 0, 0);
    graphLayout->addWidget(PageWidgets::section("RAM Usage · Last 60 seconds (%)", graphSection));
    graph = new AetherChartWidget(AetherTheme::ram, 100, graphSection);
    graphLayout->addWidget(graph);
    body->addWidget(graphSection);
    advancedToggle = new QToolButton(this);
    advancedToggle->setText(AetherI18n::text("Dettagli avanzati"));
    advancedToggle->setObjectName("advancedToggle");
    advancedToggle->setCheckable(true);
    advancedToggle->setArrowType(Qt::RightArrow);
    advancedToggle->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    body->addWidget(advancedToggle);
    advancedFrame = new QFrame(this);
    advancedFrame->setObjectName("sensorCard");
    auto* advancedBox = new QVBoxLayout(advancedFrame);
    auto* second = new QHBoxLayout;
    second->addWidget(PageWidgets::card("Committed", commit, advancedFrame));
    second->addWidget(PageWidgets::card("Commit Limit", commitLimit, advancedFrame));
    second->addWidget(PageWidgets::card("Windows Memory Load", memoryLoad, advancedFrame));
    advancedBox->addLayout(second);
    advancedFrame->hide();
    body->addWidget(advancedFrame);
    connect(advancedToggle, &QToolButton::toggled, this, [this](bool expanded) {
        advancedFrame->setVisible(expanded);
        advancedToggle->setArrowType(expanded ? Qt::DownArrow : Qt::RightArrow);
    });
    body->addStretch();
    timer = new QTimer(this);
    timer->setInterval(1000);
    connect(timer, &QTimer::timeout, this, [this] { updateMetrics(); });
    updateMetrics();
    timer->start();
}

void RamPage::setRefreshInterval(int milliseconds) { timer->setInterval(milliseconds); }
void RamPage::setShowGraphs(bool show) { graphSection->setVisible(show); }
void RamPage::setReducedMotion(bool reduced) { usageBar->setReducedMotion(reduced); }

void RamPage::updateMetrics()
{
    MEMORYSTATUSEX memory{};
    memory.dwLength = sizeof(memory);
    if (GlobalMemoryStatusEx(&memory) && memory.ullTotalPhys > 0) {
        const quint64 usedBytes = memory.ullTotalPhys - memory.ullAvailPhys;
        const double percent = 100.0 * static_cast<double>(usedBytes) / memory.ullTotalPhys;
        total->setText(InstalledMemory::nominalLabel(memory.ullTotalPhys));
        used->setText(PageWidgets::bytes(usedBytes));
        available->setText(PageWidgets::bytes(memory.ullAvailPhys));
        percentage->setText(QString::number(percent, 'f', 1) + "%");
        memoryLoad->setText(QString::number(memory.dwMemoryLoad) + "%");
        usageBar->setSmoothValue(static_cast<int>(percent + 0.5));
        graph->add(percent);
        emit sampleUpdated(usedBytes, memory.ullTotalPhys, percent);
    } else {
        for (auto* label : {total, used, available, percentage, memoryLoad}) label->setText("N/A");
    }
    PERFORMANCE_INFORMATION info{};
    info.cb = sizeof(info);
    if (GetPerformanceInfo(&info, sizeof(info))) {
        commit->setText(PageWidgets::bytes(static_cast<quint64>(info.CommitTotal) * info.PageSize));
        commitLimit->setText(PageWidgets::bytes(static_cast<quint64>(info.CommitLimit) * info.PageSize));
    } else {
        commit->setText("N/A");
        commitLimit->setText("N/A");
    }
}
