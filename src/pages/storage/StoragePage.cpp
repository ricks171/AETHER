#include "StoragePage.h"
#include "../../ui/widgets/PageWidgets.h"
#include "../../ui/widgets/AetherProgressBar.h"
#include <QDateTime>
#include <QFutureWatcher>
#include <QLabel>
#include <QProgressBar>
#include <QStorageInfo>
#include <QTimer>
#include <QGridLayout>
#include <QResizeEvent>
#include <QVBoxLayout>
#include <QSet>
#include <QtConcurrent>
#include <windows.h>
#include <winioctl.h>

namespace {
QVector<VolumeSample> readVolumes()
{
    QVector<VolumeSample> result;
    for (const QStorageInfo& volume : QStorageInfo::mountedVolumes()) {
        if (!volume.isReady() || volume.bytesTotal() <= 0) continue;
        VolumeSample sample;
        sample.root = volume.rootPath();
        sample.label = volume.name().isEmpty() ? sample.root : volume.name();
        sample.total = static_cast<quint64>(volume.bytesTotal());
        sample.available = static_cast<quint64>(std::max<qint64>(0, volume.bytesAvailable()));
        const QString root = QDir::toNativeSeparators(sample.root);
        const UINT driveType = GetDriveTypeW(reinterpret_cast<LPCWSTR>(root.utf16()));
        sample.type = driveType == DRIVE_FIXED ? "Fixed drive" :
                      driveType == DRIVE_REMOVABLE ? "Removable drive" :
                      driveType == DRIVE_REMOTE ? "Network drive" : "N/A";
        if (sample.root.size() >= 2 && sample.root[1] == QLatin1Char(':')) {
            const QString device = QStringLiteral("\\\\.\\") + sample.root.left(2);
            HANDLE handle = CreateFileW(reinterpret_cast<LPCWSTR>(device.utf16()), 0,
                FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
            if (handle != INVALID_HANDLE_VALUE) {
                STORAGE_PROPERTY_QUERY query{};
                query.PropertyId = StorageDeviceSeekPenaltyProperty;
                query.QueryType = PropertyStandardQuery;
                DEVICE_SEEK_PENALTY_DESCRIPTOR seek{};
                DWORD returned = 0;
                if (DeviceIoControl(handle, IOCTL_STORAGE_QUERY_PROPERTY, &query, sizeof(query),
                    &seek, sizeof(seek), &returned, nullptr) && returned >= sizeof(seek))
                    sample.type = seek.IncursSeekPenalty ? "HDD" : "SSD";
                DISK_PERFORMANCE activity{};
                if (DeviceIoControl(handle, IOCTL_DISK_PERFORMANCE, nullptr, 0, &activity,
                    sizeof(activity), &returned, nullptr)) {
                    sample.read = static_cast<quint64>(activity.BytesRead.QuadPart);
                    sample.written = static_cast<quint64>(activity.BytesWritten.QuadPart);
                    sample.hasIo = true;
                }
                CloseHandle(handle);
            }
        }
        result.append(sample);
    }
    return result;
}
}

StoragePage::StoragePage(QWidget* parent) : QWidget(parent)
{
    auto* body = PageWidgets::page(this, "Storage", "Mounted drives and volume activity");
    status = new QLabel(AetherI18n::text("Scanning drives..."), this);
    status->setObjectName("pageHint");
    body->addWidget(status);
    list = new QGridLayout;
    list->setSpacing(12);
    body->addLayout(list);
    body->addStretch();
    watcher = new QFutureWatcher<QVector<VolumeSample>>(this);
    connect(watcher, &QFutureWatcher<QVector<VolumeSample>>::finished, this,
            [this] { render(watcher->result()); });
    timer = new QTimer(this);
    timer->setInterval(1000);
    connect(timer, &QTimer::timeout, this, [this] { scan(); });
    scan();
    timer->start();
}

void StoragePage::setRefreshInterval(int milliseconds) { timer->setInterval(milliseconds); }
void StoragePage::setReducedMotion(bool reduced)
{
    reducedMotion = reduced;
    for (auto& view : views) view.bar->setReducedMotion(reduced);
}

void StoragePage::scan()
{
    if (!watcher->isRunning()) watcher->setFuture(QtConcurrent::run(readVolumes));
}

void StoragePage::render(const QVector<VolumeSample>& samples)
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const double seconds = previousTime ? (now - previousTime) / 1000.0 : 0;
    QSet<QString> present;
    status->setText(samples.isEmpty() ? AetherI18n::text("No ready drives found") :
        AetherI18n::text("%1 mounted drive(s)").arg(samples.size()));
    quint64 totalBytes = 0, usedBytes = 0;
    double readRate = 0, writeRate = 0;
    bool hasActivity = false;
    for (const auto& sample : samples) {
        present.insert(sample.root);
        if (!views.contains(sample.root)) {
            VolumeView view;
            view.frame = new QFrame(this);
            view.frame->setObjectName("sensorCard");
            auto* box = new QVBoxLayout(view.frame);
            view.title = PageWidgets::section("", view.frame);
            box->addWidget(PageWidgets::metricHeader(view.title,
                "Capacità totale, spazio occupato, spazio disponibile e attività dell'unità.", view.frame));
            view.details = new QLabel(view.frame);
            view.details->setObjectName("pageHint");
            view.details->setWordWrap(true);
            box->addWidget(view.details);
            view.bar = new AetherProgressBar(AetherTheme::primary, view.frame);
            view.bar->setReducedMotion(reducedMotion);
            box->addWidget(view.bar);
            view.activity = new QLabel(view.frame);
            view.activity->setObjectName("pageHint");
            box->addWidget(view.activity);
            views.insert(sample.root, view);
        }
        const VolumeView view = views.value(sample.root);
        const QString label = sample.label == sample.root ? QString() : "  " + sample.label;
        view.title->setText(sample.root + label + " · " + AetherI18n::text(sample.type));
        const quint64 used = sample.total - std::min(sample.total, sample.available);
        totalBytes += sample.total;
        usedBytes += used;
        view.details->setText(AetherI18n::text("Total %1   Used %2   Available %3")
            .arg(PageWidgets::bytes(sample.total), PageWidgets::bytes(used),
                 PageWidgets::bytes(sample.available)));
        view.bar->setSmoothValue(static_cast<int>(100.0 * used / sample.total + 0.5));
        QString activity = AetherI18n::text("Read N/A   Write N/A");
        for (const auto& old : previous)
            if (old.root == sample.root && old.hasIo && sample.hasIo && seconds > 0 &&
                sample.read >= old.read && sample.written >= old.written) {
                readRate += (sample.read - old.read) / seconds;
                writeRate += (sample.written - old.written) / seconds;
                hasActivity = true;
                activity = AetherI18n::text("Read %1/s   Write %2/s")
                    .arg(PageWidgets::bytes(static_cast<quint64>((sample.read - old.read) / seconds)),
                         PageWidgets::bytes(static_cast<quint64>((sample.written - old.written) / seconds)));
                break;
            }
        view.activity->setText(activity);
    }
    for (auto it = views.begin(); it != views.end();) {
        if (!present.contains(it.key())) {
            delete it.value().frame;
            it = views.erase(it);
        } else ++it;
    }
    previous = samples;
    previousTime = now;
    volumeOrder.clear();
    for (const auto& sample : samples) volumeOrder.append(sample.root);
    reflow();
    emit sampleUpdated(usedBytes, totalBytes, readRate, writeRate,
                       hasActivity, static_cast<int>(samples.size()));
}

void StoragePage::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    reflow();
}

void StoragePage::reflow()
{
    if (!list) return;
    const int columns = width() >= 1050 ? 2 : 1;
    if (columns == gridColumns && list->count() == volumeOrder.size()) return;
    gridColumns = columns;
    for (const auto& view : views) list->removeWidget(view.frame);
    for (int i = 0; i < volumeOrder.size(); ++i)
        if (views.contains(volumeOrder[i]))
            list->addWidget(views.value(volumeOrder[i]).frame, i / columns, i % columns);
    list->setColumnStretch(0, 1);
    list->setColumnStretch(1, columns == 2 ? 1 : 0);
    list->invalidate();
}
