#pragma once
#include <QProgressBar>
#include <QPropertyAnimation>
#include <QEasingCurve>
#include <QColor>

class AetherProgressBar : public QProgressBar
{
public:
    explicit AetherProgressBar(QColor color, QWidget* parent = nullptr) : QProgressBar(parent)
    {
        setRange(0, 100);
        setTextVisible(false);
        setStyleSheet(QString("QProgressBar::chunk { background: qlineargradient("
                              "x1:0,y1:0,x2:1,y2:0,stop:0 %1,stop:1 %2); "
                              "border-radius: 4px; }")
                          .arg(color.darker(145).name(), color.name()));
        animation_ = new QPropertyAnimation(this, "value", this);
        animation_->setDuration(220);
        animation_->setEasingCurve(QEasingCurve::OutCubic);
    }
    void setSmoothValue(int value)
    {
        animation_->stop();
        if (reducedMotion_ || !isVisible()) { setValue(value); return; }
        animation_->setStartValue(this->value());
        animation_->setEndValue(value);
        animation_->start();
    }
    void setReducedMotion(bool reduced) { reducedMotion_ = reduced; }
private:
    QPropertyAnimation* animation_ = nullptr;
    bool reducedMotion_ = false;
};
