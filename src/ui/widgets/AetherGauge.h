#pragma once

#include "AetherTheme.h"
#include <QWidget>
class QTimer;

class AetherGauge : public QWidget
{
public:
    explicit AetherGauge(QColor accent = AetherTheme::primary, QWidget* parent = nullptr);
    void setPercent(double percent);
    double percent() const { return percent_; }
    void setCaption(const QString& caption);
    void setAccentColor(const QColor& color);
    void setReducedMotion(bool reduced);
    QSize sizeHint() const override { return QSize(120, 120); }
protected:
    void paintEvent(QPaintEvent* event) override;
private:
    double percent_ = -1;
    double displayed_ = -1;
    double animationFrom_ = -1;
    qint64 animationStart_ = 0;
    bool reducedMotion_ = false;
    QTimer* animation_ = nullptr;
    QString caption_ = "LOAD";
    QColor accent_;
};
