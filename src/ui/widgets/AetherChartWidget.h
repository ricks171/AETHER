#pragma once
#include <QColor>
#include <QWidget>
#include <array>
class QTimer;
class QShowEvent;
class QHideEvent;

class AetherChartWidget : public QWidget
{
public:
    explicit AetherChartWidget(QColor color = QColor("#52C7FF"), double maximum = 100,
                               QWidget* parent = nullptr);
    void add(double value);
    void setUnit(const QString& unit);
    void setCurrentText(const QString& text);
    void setMaximum(double maximum);
    void setCompactMode(bool compact);
    void setReducedMotion(bool reduced);
    int sampleCount() const { return count_; }
protected:
    void paintEvent(QPaintEvent*) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent*) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
private:
    struct Sample { qint64 time = 0; double value = 0; };
    static constexpr int capacity = 512;
    std::array<Sample, capacity> samples_{};
    int head_ = 0;
    int count_ = 0;
    int hover_ = -1;
    QColor color_;
    double maximum_ = 100;
    QString unit_ = "%";
    QString current_ = "N/A";
    bool compact_ = false;
    bool reducedMotion_ = false;
    qint64 animationStart_ = 0;
    double animationFrom_ = 0;
    QTimer* clock_ = nullptr;
    Sample at(int index) const;
    void prune(qint64 now);
    double scale() const;
};
