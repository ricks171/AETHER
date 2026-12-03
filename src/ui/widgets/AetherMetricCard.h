#pragma once
#include <QFrame>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include "AetherInfoButton.h"
#include "../../i18n/AetherI18n.h"

class AetherMetricCard : public QFrame
{
public:
    explicit AetherMetricCard(const QString& title, QWidget* parent = nullptr)
        : QFrame(parent)
    {
        setObjectName("sensorCard");
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Maximum);
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(16, 13, 16, 13);
        layout->setSpacing(5);
        auto* header = new QWidget(this);
        auto* headerLayout = new QHBoxLayout(header);
        headerLayout->setContentsMargins(0, 0, 0, 0);
        headerLayout->setSpacing(6);
        auto* caption = new QLabel(AetherI18n::text(title), header);
        caption->setObjectName("sensorTitle");
        headerLayout->addWidget(caption);
        headerLayout->addStretch();
        const QString description = MetricDescriptions::forTitle(title);
        if (!description.isEmpty()) headerLayout->addWidget(new AetherInfoButton(description, header));
        value_ = new QLabel("N/A", this);
        value_->setObjectName("sensorValue");
        value_->setWordWrap(true);
        detail_ = new QLabel(this);
        detail_->setObjectName("metricDetail");
        detail_->setWordWrap(true);
        layout->addWidget(header);
        layout->addWidget(value_);
        layout->addWidget(detail_);
        layout->addStretch();
        setMinimumHeight(92);
    }
    QLabel* valueLabel() const { return value_; }
    QLabel* detailLabel() const { return detail_; }
    QVBoxLayout* contentLayout() const { return qobject_cast<QVBoxLayout*>(layout()); }
    QSize sizeHint() const override { return QSize(180, 112); }
private:
    QLabel* value_ = nullptr;
    QLabel* detail_ = nullptr;
};
