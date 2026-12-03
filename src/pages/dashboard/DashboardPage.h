#pragma once
#include <QWidget>
class QLabel;
class AetherProgressBar;
class QGridLayout;
class QFrame;
class AetherChartWidget;
class AetherGauge;

class DashboardPage : public QWidget
{
public:
    explicit DashboardPage(QWidget* parent = nullptr);
    void setRefreshInterval(int milliseconds);
    void setShowGraphs(bool show);
    void setCpuName(const QString& name);
    void onCpuUsage(double percent);
    void onCpuFrequency(const QString& frequency);
    void onGpuSample(const QString& model, double usage, double temperature,
                     double usedMiB, double totalMiB);
    void onGpuUnavailable();
    void onRamSample(quint64 usedBytes, quint64 totalBytes, double percent);
    void onStorageSample(quint64 usedBytes, quint64 totalBytes, double readBytesPerSecond,
                         double writeBytesPerSecond, bool hasActivity, int driveCount);
    void onNetworkSample(double downloadBytesPerSecond, double uploadBytesPerSecond,
                         quint64 receivedBytes, quint64 sentBytes, bool valid);
protected:
    void resizeEvent(QResizeEvent* event) override;
private:
    void reflow();
    QGridLayout* cards_ = nullptr;
    QFrame *cpuPanel_ = nullptr, *gpuPanel_ = nullptr, *ramPanel_ = nullptr;
    QFrame *storagePanel_ = nullptr, *networkPanel_ = nullptr;
    AetherGauge *cpuGauge_ = nullptr, *gpuGauge_ = nullptr;
    AetherChartWidget *cpuMini_ = nullptr, *gpuMini_ = nullptr, *ramMini_ = nullptr;
    AetherChartWidget *storageMini_ = nullptr, *networkMini_ = nullptr;
    AetherProgressBar *ramBar_ = nullptr, *storageBar_ = nullptr;
    QLabel *monitoring_ = nullptr, *cpuFrequency_ = nullptr, *gpuTemperature_ = nullptr;
    QLabel *gpuMemory_ = nullptr, *ramValue_ = nullptr, *ramAmount_ = nullptr;
    QLabel *storageValue_ = nullptr, *storageAmount_ = nullptr;
    QLabel *networkValue_ = nullptr, *networkUpload_ = nullptr;
    QLabel *overviewCpu_ = nullptr, *overviewGpu_ = nullptr;
    QLabel *overviewRam_ = nullptr, *overviewStorage_ = nullptr;
    int layoutMode_ = -1;
};
