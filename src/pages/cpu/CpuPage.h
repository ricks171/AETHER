
#pragma once

#include <QWidget>
#include <QVector>

class QLabel;
class QTimer;
class QGridLayout;
class AetherProgressBar;
class AetherChartWidget;
class AetherGauge;

struct CpuTimes { quint64 idle = 0, kernel = 0, user = 0; };

class CpuPage : public QWidget
{
    Q_OBJECT
public:
    explicit CpuPage(QWidget* parent = nullptr);
    void setRefreshInterval(int milliseconds);
    void setShowGraphs(bool show);
    void setReducedMotion(bool reduced);
    QString processorName() const;
signals:
    void usageSample(double percent);
    void frequencySample(const QString& current);

private:
    QLabel* usageValue = nullptr;
    QLabel* processorValue = nullptr;
    QLabel* threadsValue = nullptr;
    QLabel* memoryValue = nullptr;
    QLabel* currentFrequencyValue = nullptr;
    QLabel* maximumFrequencyValue = nullptr;
    QLabel* physicalCoresValue = nullptr;
    QLabel* turboFrequencyValue = nullptr;
    QLabel* coreStatus = nullptr;
    AetherChartWidget* graph = nullptr;
    AetherGauge* usageGauge = nullptr;
    QLabel* graphHeading = nullptr;
    QGridLayout* coreGrid = nullptr;
    QVector<AetherProgressBar*> coreBars;
    bool reducedMotion_ = false;
    QVector<CpuTimes> previousCoreTimes;
    CpuTimes previousTotalTimes;
    bool hasTotalSample = false;

    QTimer* updateTimer = nullptr;

    void updateMetrics();
};
