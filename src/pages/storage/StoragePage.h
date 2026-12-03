#pragma once
#include <QWidget>
#include <QVector>
#include <QHash>
class QLabel;
class QTimer;
class QGridLayout;
class QFrame;
class AetherProgressBar;
template<class T> class QFutureWatcher;

struct VolumeSample
{
    QString root, label, type;
    quint64 total = 0, available = 0, read = 0, written = 0;
    bool hasIo = false;
};

class StoragePage : public QWidget
{
    Q_OBJECT
public:
    explicit StoragePage(QWidget* parent = nullptr);
    void setRefreshInterval(int milliseconds);
    void setReducedMotion(bool reduced);
protected:
    void resizeEvent(QResizeEvent* event) override;
signals:
    void sampleUpdated(quint64 usedBytes, quint64 totalBytes, double readBytesPerSecond,
                       double writeBytesPerSecond, bool hasActivity, int driveCount);
private:
    void scan();
    void render(const QVector<VolumeSample>& samples);
    void reflow();
    QGridLayout* list = nullptr;
    QVector<QString> volumeOrder;
    int gridColumns = 0;
    QLabel* status = nullptr;
    QTimer* timer = nullptr;
    QFutureWatcher<QVector<VolumeSample>>* watcher = nullptr;
    QVector<VolumeSample> previous;
    qint64 previousTime = 0;
    bool reducedMotion = false;
    struct VolumeView {
        QFrame* frame = nullptr;
        QLabel* title = nullptr;
        QLabel* details = nullptr;
        QLabel* activity = nullptr;
        AetherProgressBar* bar = nullptr;
    };
    QHash<QString, VolumeView> views;
};
