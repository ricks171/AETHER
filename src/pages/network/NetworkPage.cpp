#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#include <netioapi.h>
#include "NetworkPage.h"
#include "../../ui/widgets/PageWidgets.h"
#include <QDateTime>
#include <QHBoxLayout>
#include <QLabel>
#include <QNetworkInterface>
#include <QTimer>
#include <QVBoxLayout>
#include <QSet>
#include <QGridLayout>
#include <QResizeEvent>
#include <algorithm>

NetworkPage::NetworkPage(QWidget* parent) : QWidget(parent)
{
    auto* body = PageWidgets::page(this, "Network", "Network adapters and live traffic");
    summary = new QGridLayout;
    summary->setSpacing(12);
    summaryCards = {PageWidgets::card("Download", download, this),
                    PageWidgets::card("Upload", upload, this),
                    PageWidgets::card("Received", received, this),
                    PageWidgets::card("Sent", sent, this)};
    body->addLayout(summary);
    graphSection = new QWidget(this);
    auto* graphs = new QVBoxLayout(graphSection);
    graphs->setContentsMargins(0, 0, 0, 0);
    graphs->addWidget(PageWidgets::section("Download · Last 60 seconds (MB/s)", graphSection));
    downloadGraph = new AetherChartWidget(AetherTheme::primary, 0, graphSection);
    downloadGraph->setUnit(" MB/s");
    graphs->addWidget(downloadGraph);
    graphs->addWidget(PageWidgets::section("Upload · Last 60 seconds (MB/s)", graphSection));
    uploadGraph = new AetherChartWidget(AetherTheme::upload, 0, graphSection);
    uploadGraph->setUnit(" MB/s");
    graphs->addWidget(uploadGraph);
    body->addWidget(graphSection);
    body->addWidget(PageWidgets::section("Adapters", this));
    status = new QLabel(AetherI18n::text("Collecting samples..."), this);
    status->setObjectName("pageHint");
    body->addWidget(status);
    adapters = new QGridLayout;
    adapters->setSpacing(10);
    body->addLayout(adapters);
    body->addStretch();
    timer = new QTimer(this);
    timer->setInterval(1000);
    connect(timer, &QTimer::timeout, this, [this] { updateMetrics(); });
    updateMetrics();
    timer->start();
}

void NetworkPage::setRefreshInterval(int milliseconds) { timer->setInterval(milliseconds); }
void NetworkPage::setShowGraphs(bool show) { graphSection->setVisible(show); }

void NetworkPage::updateMetrics()
{
    MIB_IF_TABLE2* table = nullptr;
    if (GetIfTable2(&table) != NO_ERROR || !table) {
        for (auto* label : {download, upload, received, sent}) label->setText("N/A");
        status->setText(AetherI18n::text("Network counters unavailable"));
        return;
    }
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const double seconds = previousTime ? (now - previousTime) / 1000.0 : 0;
    QHash<int, Counters> current;
    quint64 totalIn = 0, totalOut = 0;
    double rateIn = 0, rateOut = 0;
    int active = 0;
    int measured = 0;
    QSet<int> present;
    for (const QNetworkInterface& adapter : QNetworkInterface::allInterfaces()) {
        if (!(adapter.flags() & QNetworkInterface::IsUp) ||
            (adapter.flags() & QNetworkInterface::IsLoopBack)) continue;
        const int index = adapter.index();
        const MIB_IF_ROW2* row = nullptr;
        for (ULONG i = 0; i < table->NumEntries; ++i)
            if (static_cast<int>(table->Table[i].InterfaceIndex) == index) {
                row = &table->Table[i]; break;
            }
        if (!row) continue;
        ++active;
        present.insert(index);
        const quint64 in = row->InOctets, out = row->OutOctets;
        current.insert(index, Counters{in, out});
        totalIn += in;
        totalOut += out;
        QString rates = AetherI18n::text("Download N/A   Upload N/A");
        if (seconds > 0 && previous.contains(index) &&
            in >= previous[index].received && out >= previous[index].sent) {
            const double down = (in - previous[index].received) / seconds;
            const double up = (out - previous[index].sent) / seconds;
            rateIn += down;
            rateOut += up;
            ++measured;
            rates = AetherI18n::text("Download %1/s   Upload %2/s")
                .arg(PageWidgets::bytes(static_cast<quint64>(down)),
                     PageWidgets::bytes(static_cast<quint64>(up)));
        }
        QStringList addresses;
        for (const QNetworkAddressEntry& address : adapter.addressEntries())
            addresses << address.ip().toString();
        if (!views.contains(index)) {
            AdapterView view;
            view.frame = new QFrame(this);
            view.frame->setObjectName("sensorCard");
            auto* box = new QVBoxLayout(view.frame);
            view.title = PageWidgets::section("", view.frame);
            box->addWidget(PageWidgets::metricHeader(view.title,
                "Scheda di rete attiva con indirizzi locali, velocità e dati trasferiti.", view.frame));
            view.ip = new QLabel(view.frame);
            view.ip->setObjectName("pageHint");
            view.ip->setWordWrap(true);
            box->addWidget(view.ip);
            view.traffic = new QLabel(view.frame);
            view.traffic->setObjectName("pageHint");
            view.traffic->setWordWrap(true);
            box->addWidget(view.traffic);
            views.insert(index, view);
        }
        const AdapterView view = views.value(index);
        view.title->setText(adapter.humanReadableName());
        view.ip->setText(AetherI18n::text("Local IP: %1").arg(
            addresses.isEmpty() ? QString("N/A") : addresses.join(", ")));
        view.traffic->setText(rates + AetherI18n::text("   Received %1   Sent %2")
            .arg(PageWidgets::bytes(in), PageWidgets::bytes(out)));
    }
    FreeMibTable(table);
    for (auto it = views.begin(); it != views.end();) {
        if (!present.contains(it.key())) {
            delete it.value().frame;
            it = views.erase(it);
        } else ++it;
    }
    received->setText(active ? PageWidgets::bytes(totalIn) : "N/A");
    sent->setText(active ? PageWidgets::bytes(totalOut) : "N/A");
    if (seconds > 0 && measured > 0) {
        download->setText(PageWidgets::bytes(static_cast<quint64>(rateIn)) + "/s");
        upload->setText(PageWidgets::bytes(static_cast<quint64>(rateOut)) + "/s");
        downloadGraph->add(PageWidgets::megabytes(rateIn));
        uploadGraph->add(PageWidgets::megabytes(rateOut));
    } else {
        download->setText("N/A");
        upload->setText("N/A");
    }
    status->setText(active ? AetherI18n::text("%1 active adapter(s)").arg(active) :
                             AetherI18n::text("No active adapters"));
    adapterOrder = present.values().toVector();
    std::sort(adapterOrder.begin(), adapterOrder.end());
    reflow();
    previous = current;
    previousTime = now;
    emit sampleUpdated(rateIn, rateOut, totalIn, totalOut, active > 0 && measured > 0);
}

void NetworkPage::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    reflow();
}

void NetworkPage::reflow()
{
    if (!summary || !adapters) return;
    const int topColumns = width() >= 1050 ? 4 : 2;
    const int bottomColumns = width() >= 1050 ? 2 : 1;
    if (topColumns != summaryColumns) {
        summaryColumns = topColumns;
        for (auto* card : summaryCards) summary->removeWidget(card);
        for (int i = 0; i < summaryCards.size(); ++i)
            summary->addWidget(summaryCards[i], i / topColumns, i % topColumns);
        for (int i = 0; i < 4; ++i) summary->setColumnStretch(i, i < topColumns ? 1 : 0);
    }
    if (bottomColumns != adapterColumns || adapters->count() != adapterOrder.size()) {
        adapterColumns = bottomColumns;
        for (const auto& view : views) adapters->removeWidget(view.frame);
        for (int i = 0; i < adapterOrder.size(); ++i)
            if (views.contains(adapterOrder[i]))
                adapters->addWidget(views.value(adapterOrder[i]).frame,
                                    i / bottomColumns, i % bottomColumns);
        adapters->setColumnStretch(0, 1);
        adapters->setColumnStretch(1, bottomColumns == 2 ? 1 : 0);
    }
}
