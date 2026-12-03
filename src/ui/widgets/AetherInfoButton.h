#pragma once
#include <QSettings>
#include <QToolButton>
#include <QToolTip>
#include "../../i18n/AetherI18n.h"

class AetherInfoButton : public QToolButton
{
public:
    explicit AetherInfoButton(const QString& description, QWidget* parent = nullptr)
        : QToolButton(parent)
    {
        setObjectName("metricInfo");
        setText("i");
        setToolTip(AetherI18n::text(description));
        setAccessibleName(toolTip());
        setCursor(Qt::PointingHandCursor);
        setFixedSize(20, 20);
        const QSettings settings("AETHER", "Hardware Monitor");
        setVisible(settings.value("showDescriptions", true).toBool());
        connect(this, &QToolButton::clicked, this, [this] {
            QToolTip::showText(mapToGlobal(rect().bottomLeft()), toolTip(), this);
        });
    }
};

namespace MetricDescriptions {
inline QString forTitle(const QString& title)
{
    if (title == "CPU Usage") return "Indica la percentuale di capacità del processore attualmente utilizzata.";
    if (title == "Current Frequency") return "Mostra la frequenza media attuale dei processori logici.";
    if (title == "Base Reference · Windows") return "Valore di riferimento MaxMhz fornito da Windows; non è il turbo massimo.";
    if (title == "Turbo Maximum") return "Frequenza turbo massima, se disponibile da una fonte affidabile.";
    if (title == "Processor") return "Nome del processore rilevato dal sistema.";
    if (title == "Physical Cores") return "Numero di nuclei fisici del processore.";
    if (title == "Logical Processors") return "Numero di processori logici visibili a Windows.";
    if (title == "Total RAM") return "Capacità totale della memoria fisica installata.";
    if (title == "Model") return "Nome e modello della prima GPU NVIDIA rilevata.";
    if (title == "GPU Usage") return "Percentuale di lavoro della GPU in questo momento.";
    if (title == "Temperature") return "Mostra la temperatura attuale del processore grafico.";
    if (title == "VRAM Used / Total") return "Memoria video occupata e capacità totale della GPU.";
    if (title == "GPU Clock") return "Frequenza attuale del processore grafico.";
    if (title == "Memory Clock") return "Frequenza attuale della memoria video.";
    if (title == "Power Draw") return "Potenza elettrica assorbita dalla GPU, quando disponibile.";
    if (title == "Used RAM") return "Memoria fisica attualmente occupata.";
    if (title == "Available RAM") return "Memoria fisica disponibile per nuove attività.";
    if (title == "Usage") return "Quota di RAM fisica occupata rispetto alla capacità totale.";
    if (title == "Committed") return "Memoria impegnata dai processi, anche se non tutta risiede nella RAM.";
    if (title == "Commit Limit") return "Limite complessivo della memoria impegnabile da Windows.";
    if (title == "Windows Memory Load") return "Stima di Windows della pressione sulla memoria fisica.";
    if (title == "Download") return "Quantità di dati ricevuti ogni secondo dalle schede attive.";
    if (title == "Upload") return "Quantità di dati inviati ogni secondo dalle schede attive.";
    if (title == "Received") return "Dati ricevuti dalle schede di rete attive dall'avvio dei contatori.";
    if (title == "Sent") return "Dati inviati dalle schede di rete attive dall'avvio dei contatori.";
    return {};
}
}
