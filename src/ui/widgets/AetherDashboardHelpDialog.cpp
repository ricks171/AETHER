#include "AetherDashboardHelpDialog.h"
#include "AetherInfoButton.h"
#include "../../i18n/AetherI18n.h"
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace {
void addExplanation(QVBoxLayout* list, const QString& title, const QString& description,
                    QWidget* parent)
{
    auto* card = new QFrame(parent);
    card->setObjectName("dashboardHelpItem");
    auto* content = new QVBoxLayout(card);
    content->setContentsMargins(14, 11, 14, 12);
    content->setSpacing(4);
    auto* heading = new QLabel(AetherI18n::text(title), card);
    heading->setObjectName("dashboardHelpItemTitle");
    auto* detail = new QLabel(AetherI18n::text(description), card);
    detail->setObjectName("dashboardHelpItemBody");
    detail->setWordWrap(true);
    content->addWidget(heading);
    content->addWidget(detail);
    list->addWidget(card);
}
}

AetherDashboardHelpDialog::AetherDashboardHelpDialog(QWidget* parent) : QDialog(parent)
{
    setObjectName("dashboardHelpDialog");
    setWindowTitle(AetherI18n::text("Dashboard help"));
    setMinimumSize(420, 360);
    resize(620, 560);
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(12);
    auto* title = new QLabel(AetherI18n::text("Dashboard help"), this);
    title->setObjectName("dashboardHelpTitle");
    root->addWidget(title);

    auto* scroll = new QScrollArea(this);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    auto* host = new QWidget(scroll);
    auto* list = new QVBoxLayout(host);
    list->setContentsMargins(0, 0, 7, 0);
    list->setSpacing(8);
    const auto explain = [list, host](const QString& heading, const QString& body) {
        addExplanation(list, heading, body, host);
    };
    explain("CPU Usage", MetricDescriptions::forTitle("CPU Usage"));
    explain("Current Frequency", MetricDescriptions::forTitle("Current Frequency"));
    explain("GPU Usage", MetricDescriptions::forTitle("GPU Usage"));
    explain("Temperature", MetricDescriptions::forTitle("Temperature"));
    explain("VRAM Used / Total", MetricDescriptions::forTitle("VRAM Used / Total"));
    explain("Total RAM", "La capacità installata è nominale; memoria usata e percentuale sono calcolate dai byte letti da Windows.");
    explain("Storage", "Mostra lo spazio utilizzato nelle unità montate.");
    explain("Download", MetricDescriptions::forTitle("Download"));
    explain("Upload", MetricDescriptions::forTitle("Upload"));
    explain("Usage", "I cerchi e le barre rappresentano la percentuale di utilizzo della rispettiva risorsa.");
    explain("LAST 60 SECONDS", "Ogni mini-grafico mostra i campioni reali degli ultimi 60 secondi; all'avvio la traccia cresce man mano che arrivano i dati.");
    explain("N/A", "N/A significa che il sensore non è disponibile o non ha ancora restituito un dato.");
    list->addStretch();
    scroll->setWidget(host);
    root->addWidget(scroll, 1);

    auto* footer = new QHBoxLayout;
    footer->addStretch();
    auto* close = new QPushButton(AetherI18n::text("Close"), this);
    close->setObjectName("dashboardHelpClose");
    footer->addWidget(close);
    root->addLayout(footer);
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
}
