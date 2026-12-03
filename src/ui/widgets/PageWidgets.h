#pragma once
#include "AetherTheme.h"
#include "AetherMetricCard.h"
#include "AetherChartWidget.h"
#include "AetherInfoButton.h"
#include "../../i18n/AetherI18n.h"
#include <QLabel>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QVBoxLayout>

namespace PageWidgets {
inline constexpr quint64 bytesPerMB = 1'000'000;
inline constexpr quint64 bytesPerMiB = 1'048'576;

inline double megabytes(double byteCount) { return byteCount / bytesPerMB; }
inline quint64 mebibytesToBytes(double mebibytes)
{
    return static_cast<quint64>(mebibytes * bytesPerMiB);
}

inline QVBoxLayout* page(QWidget* owner, const QString& title, const QString& hint)
{
    owner->setObjectName("monitorPage");
    auto* outer = new QVBoxLayout(owner);
    outer->setContentsMargins(30, 26, 30, 26);
    outer->setSpacing(10);
    auto* heading = new QLabel(AetherI18n::text(title), owner);
    heading->setObjectName("pageTitle");
    outer->addWidget(heading);
    auto* subtitle = new QLabel(AetherI18n::text(hint), owner);
    subtitle->setObjectName("pageHint");
    outer->addWidget(subtitle);
    auto* scroll = new QScrollArea(owner);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    auto* content = new QWidget(scroll);
    content->setObjectName("pageContent");
    auto* body = new QVBoxLayout(content);
    body->setContentsMargins(0, 6, 8, 0);
    body->setSpacing(14);
    scroll->setWidget(content);
    outer->addWidget(scroll, 1);
    return body;
}

inline QFrame* card(const QString& title, QLabel*& value, QWidget* parent)
{
    auto* frame = new AetherMetricCard(title, parent);
    value = frame->valueLabel();
    return frame;
}

inline QLabel* section(const QString& title, QWidget* parent)
{
    auto* label = new QLabel(AetherI18n::text(title), parent);
    label->setObjectName("sectionTitle");
    return label;
}

inline QWidget* metricHeader(QLabel* title, const QString& description, QWidget* parent)
{
    auto* header = new QWidget(parent);
    auto* row = new QHBoxLayout(header);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(6);
    row->addWidget(title);
    row->addStretch();
    row->addWidget(new AetherInfoButton(description, header));
    return header;
}

inline QString bytes(quint64 value)
{
    double amount = static_cast<double>(value);
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    int unit = 0;
    while (amount >= 1000 && unit < 4) { amount /= 1000; ++unit; }
    return QString::number(amount, 'f', unit ? 1 : 0) + " " + units[unit];
}
}
