#include "AetherChartWidget.h"
#include "AetherTheme.h"
#include "../../i18n/AetherI18n.h"
#include <QDateTime>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>
#include <QTimer>
#include <algorithm>
#include <cmath>

AetherChartWidget::AetherChartWidget(QColor color, double maximum, QWidget* parent)
    : QWidget(parent), color_(color), maximum_(maximum)
{
    setMinimumHeight(190);
    setMouseTracking(true);
    setAttribute(Qt::WA_OpaquePaintEvent);
    clock_ = new QTimer(this);
    clock_->setInterval(33);
    connect(clock_, &QTimer::timeout, this, [this] {
        prune(QDateTime::currentMSecsSinceEpoch());
        update();
    });
}

AetherChartWidget::Sample AetherChartWidget::at(int index) const
{
    return samples_[(head_ + index) % capacity];
}

void AetherChartWidget::prune(qint64 now)
{
    while (count_ && at(0).time < now - 60000) {
        head_ = (head_ + 1) % capacity;
        --count_;
        hover_ = -1;
    }
}

void AetherChartWidget::add(double value)
{
    if (!std::isfinite(value)) return;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    prune(now);
    animationFrom_ = count_ ? at(count_ - 1).value : value;
    animationStart_ = now;
    if (count_ == capacity) {
        head_ = (head_ + 1) % capacity;
        --count_;
    }
    samples_[(head_ + count_) % capacity] = {now, std::max(0.0, value)};
    ++count_;
    current_ = QString::number(value, 'f', maximum_ == 100 ? 1 : 2) + unit_;
    if (isVisible()) update();
}

void AetherChartWidget::setUnit(const QString& unit) { unit_ = unit; update(); }
void AetherChartWidget::setCurrentText(const QString& text) { current_ = text; update(); }
void AetherChartWidget::setMaximum(double maximum) { maximum_ = maximum; update(); }
void AetherChartWidget::setCompactMode(bool compact)
{
    compact_ = compact;
    setMinimumHeight(compact ? 54 : 190);
    setMaximumHeight(compact ? 54 : QWIDGETSIZE_MAX);
    update();
}

void AetherChartWidget::setReducedMotion(bool reduced)
{
    reducedMotion_ = reduced;
    clock_->setInterval(reduced ? 1000 : 33);
    update();
}

double AetherChartWidget::scale() const
{
    if (maximum_ > 0) return maximum_;
    double peak = 0;
    for (int i = 0; i < count_; ++i) peak = std::max(peak, at(i).value);
    if (peak <= 0) return 1;
    const double exponent = std::pow(10.0, std::floor(std::log10(peak)));
    for (double step : {1.0, 2.0, 5.0, 10.0})
        if (peak <= step * exponent) return step * exponent;
    return 10 * exponent;
}

void AetherChartWidget::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    QLinearGradient background(0, 0, 0, height());
    background.setColorAt(0, AetherTheme::elevated);
    background.setColorAt(1, AetherTheme::surface);
    painter.fillRect(rect(), background);
    const QRectF plot = compact_ ? rect().adjusted(3, 3, -3, -3)
                                 : rect().adjusted(49, 39, -15, -28);
    if (plot.width() <= 0 || plot.height() <= 0) return;
    const double top = scale();
    painter.fillRect(plot, AetherTheme::background);
    painter.setPen(QPen(AetherTheme::border, 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(plot);
    for (int column = 1; column < 6; ++column) {
        const qreal x = plot.left() + column * plot.width() / 6;
        painter.setPen(QPen(AetherTheme::border, 1, Qt::DotLine));
        painter.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
    }
    if (!compact_) {
    painter.setPen(AetherTheme::muted);
    painter.drawText(QRectF(16, 8, 170, 25), Qt::AlignVCenter,
                     AetherI18n::text("LAST 60 SECONDS"));
    QFont valueFont = painter.font();
    valueFont.setBold(true);
    valueFont.setPixelSize(19);
    painter.setFont(valueFont);
    painter.setPen(color_);
    painter.drawText(QRectF(width() - 230, 6, 215, 30), Qt::AlignRight, current_);
    valueFont.setBold(false);
    valueFont.setPixelSize(11);
    painter.setFont(valueFont);
    for (int row = 0; row <= 4; ++row) {
        const qreal y = plot.top() + row * plot.height() / 4;
        painter.setPen(AetherTheme::border);
        painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        painter.setPen(AetherTheme::muted);
        painter.drawText(QRectF(0, y - 9, 43, 18), Qt::AlignRight,
                         QString::number(top * (4 - row) / 4, 'g', 3));
    }
    painter.setPen(AetherTheme::muted);
    painter.drawText(QRectF(plot.left(), plot.bottom() + 5, 65, 17), "-60s");
    painter.drawText(QRectF(plot.right() - 60, plot.bottom() + 5, 60, 17), Qt::AlignRight,
                     AetherI18n::text("NOW"));
    }
    if (!count_) return;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (count_ == 1) {
        const auto sample = at(0);
        const QPointF point(plot.right() - (now - sample.time) * plot.width() / 60000.0,
                            plot.bottom() - std::clamp(sample.value / top, 0.0, 1.0) * plot.height());
        painter.setPen(QPen(color_, 1, Qt::DotLine));
        painter.drawLine(QPointF(point.x(), plot.bottom()), point);
        painter.setPen(QPen(color_, 2));
        painter.setBrush(color_);
        painter.drawEllipse(point, 3, 3);
        return;
    }
    QPainterPath line;
    QPointF first, last;
    for (int i = 0; i < count_; ++i) {
        const auto sample = at(i);
        double value = sample.value;
        if (!reducedMotion_ && i == count_ - 1) {
            const double progress = std::clamp((now - animationStart_) / 420.0, 0.0, 1.0);
            const double eased = progress * progress * (3.0 - 2.0 * progress);
            value = animationFrom_ + (value - animationFrom_) * eased;
        }
        const QPointF point(plot.right() - (now - sample.time) * plot.width() / 60000.0,
                            plot.bottom() - std::clamp(value / top, 0.0, 1.0) * plot.height());
        if (i == 0) { line.moveTo(point); first = point; }
        else if (reducedMotion_) line.lineTo(point);
        else {
            const qreal middle = (last.x() + point.x()) / 2;
            line.cubicTo(QPointF(middle, last.y()), QPointF(middle, point.y()), point);
        }
        last = point;
    }
    QPainterPath fill = line;
    fill.lineTo(last.x(), plot.bottom());
    fill.lineTo(first.x(), plot.bottom());
    fill.closeSubpath();
    QLinearGradient gradient(0, plot.top(), 0, plot.bottom());
    QColor high = color_, low = color_;
    high.setAlpha(70); low.setAlpha(0);
    gradient.setColorAt(0, high);
    gradient.setColorAt(1, low);
    painter.save();
    painter.setClipRect(plot);
    painter.fillPath(fill, gradient);
    painter.setPen(QPen(color_, 2));
    painter.drawPath(line);
    painter.restore();
    painter.setPen(QPen(color_, 1, Qt::DotLine));
    painter.drawLine(QPointF(first.x(), plot.bottom()), first);
    painter.setPen(QPen(color_, 2));
    painter.setBrush(color_);
    painter.drawEllipse(first, 3, 3);
    painter.setBrush(Qt::NoBrush);
    if (!compact_ && hover_ >= 0 && hover_ < count_) {
        const auto sample = at(hover_);
        const qreal x = plot.right() - (now - sample.time) * plot.width() / 60000.0;
        const qreal y = plot.bottom() - std::clamp(sample.value / top, 0.0, 1.0) * plot.height();
        painter.setPen(QPen(AetherTheme::muted, 1, Qt::DashLine));
        painter.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
        painter.setPen(QPen(color_, 2));
        painter.setBrush(AetherTheme::surface);
        painter.drawEllipse(QPointF(x, y), 5, 5);
    }
}

void AetherChartWidget::mouseMoveEvent(QMouseEvent* event)
{
    const QRectF plot = compact_ ? rect().adjusted(3, 3, -3, -3)
                                 : rect().adjusted(49, 39, -15, -28);
    if (!plot.contains(event->position()) || count_ == 0) { hover_ = -1; update(); return; }
    const qint64 target = QDateTime::currentMSecsSinceEpoch() -
        static_cast<qint64>((plot.right() - event->position().x()) * 60000 / plot.width());
    qint64 distance = 61000;
    int closest = -1;
    for (int i = 0; i < count_; ++i) {
        const qint64 delta = std::abs(at(i).time - target);
        if (delta < distance) { distance = delta; closest = i; }
    }
    if (closest != hover_) { hover_ = closest; update(); }
    if (closest >= 0) {
        const auto sample = at(closest);
        QToolTip::showText(event->globalPosition().toPoint(),
            QDateTime::fromMSecsSinceEpoch(sample.time).toString("HH:mm:ss") + "  ·  " +
            QString::number(sample.value, 'g', 4) + unit_, this);
    }
}

void AetherChartWidget::leaveEvent(QEvent*)
{
    hover_ = -1;
    QToolTip::hideText();
    update();
}

void AetherChartWidget::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    clock_->start();
}

void AetherChartWidget::hideEvent(QHideEvent* event)
{
    clock_->stop();
    QWidget::hideEvent(event);
}
