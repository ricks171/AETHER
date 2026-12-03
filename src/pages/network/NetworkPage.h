#pragma once
#include <QWidget>
#include <QHash>
#include <QVector>
class QFrame;
class QLabel;
class QTimer;
class QGridLayout;
class AetherChartWidget;

class NetworkPage : public QWidget
{
    Q_OBJECT
public:
    explicit NetworkPage(QWidget* parent = nullptr);
    void setRefreshInterval(int milliseconds);
    void setShowGraphs(bool show);
protected:
    void resizeEvent(QResizeEvent* event) override;
signals:
    void sampleUpdated(double downloadBytesPerSecond, double uploadBytesPerSecond,
                       quint64 receivedBytes, quint64 sentBytes, bool valid);
private:
    void updateMetrics();
    void reflow();
    QLabel *download = nullptr, *upload = nullptr, *received = nullptr, *sent = nullptr;
    QLabel* status = nullptr;
    QWidget* graphSection = nullptr;
    AetherChartWidget *downloadGraph = nullptr, *uploadGraph = nullptr;
    QGridLayout* summary = nullptr;
    QGridLayout* adapters = nullptr;
    QVector<QWidget*> summaryCards;
    QVector<int> adapterOrder;
    int summaryColumns = 0;
    int adapterColumns = 0;
    QTimer* timer = nullptr;
    struct Counters { quint64 received, sent; };
    QHash<int, Counters> previous;
    qint64 previousTime = 0;
    struct AdapterView {
        QFrame* frame = nullptr;
        QLabel* title = nullptr;
        QLabel* ip = nullptr;
        QLabel* traffic = nullptr;
    };
    QHash<int, AdapterView> views;
};
