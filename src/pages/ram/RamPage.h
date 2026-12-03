#pragma once
#include <QWidget>
class QLabel;
class QTimer;
class AetherChartWidget;
class AetherProgressBar;
class QFrame;
class QToolButton;

class RamPage : public QWidget
{
    Q_OBJECT
public:
    explicit RamPage(QWidget* parent = nullptr);
    void setRefreshInterval(int milliseconds);
    void setShowGraphs(bool show);
    void setReducedMotion(bool reduced);
signals:
    void sampleUpdated(quint64 usedBytes, quint64 totalBytes, double percent);
private:
    void updateMetrics();
    QLabel *total = nullptr, *used = nullptr, *available = nullptr, *percentage = nullptr;
    QLabel *commit = nullptr, *commitLimit = nullptr, *memoryLoad = nullptr;
    AetherChartWidget* graph = nullptr;
    QWidget* graphSection = nullptr;
    AetherProgressBar* usageBar = nullptr;
    QFrame* advancedFrame = nullptr;
    QToolButton* advancedToggle = nullptr;
    QTimer* timer = nullptr;
};
