#pragma once
#include <QWidget>
class QLabel;
class QProcess;
class QTimer;
class AetherChartWidget;
class AetherGauge;

class GpuPage : public QWidget
{
    Q_OBJECT
public:
    explicit GpuPage(QWidget* parent = nullptr);
    ~GpuPage() override;
    void setRefreshInterval(int milliseconds);
    void setShowGraphs(bool show);
signals:
    void sampleUpdated(const QString& model, double usage, double temperature,
                       double usedMiB, double totalMiB);
    void dataUnavailable();
private:
    void poll();
    void parseResult();
    void unavailable();
    QLabel *name = nullptr, *usage = nullptr, *temperature = nullptr;
    QLabel *memory = nullptr, *gpuClock = nullptr, *memoryClock = nullptr, *power = nullptr;
    QLabel* status = nullptr;
    AetherChartWidget *usageGraph = nullptr, *temperatureGraph = nullptr, *memoryGraph = nullptr;
    AetherGauge* usageGauge = nullptr;
    QWidget* graphSection = nullptr;
    QProcess* process = nullptr;
    QTimer* timer = nullptr;
    QTimer* timeout = nullptr;
    QString executable;
};
