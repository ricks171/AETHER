#include "AetherGauge.h"
#include "../../i18n/AetherI18n.h"
#include <QPainter>
#include <QPen>
#include <QDateTime>
#include <QTimer>
#include <algorithm>
#include <cmath>

AetherGauge::AetherGauge(QColor accent, QWidget* parent)
    : QWidget(parent), accent_(accent)
{
    setMinimumSize(92, 92);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    animation_ = new QTimer(this);
    animation_->setInterval(16);
    connect(animation_, &QTimer::timeout, this, [this] {
        const double progress = std::clamp(
            (QDateTime::currentMSecsSinceEpoch() - animationStart_) / 420.0, 0.0, 1.0);
        const double eased = progress * progress * (3.0 - 2.0 * progress);
        displayed_ = animationFrom_ + (percent_ - animationFrom_) * eased;
        update();
        if (progress >= 1.0) animation_->stop();
    });
}

void AetherGauge::setPercent(double percent)
{
    const double next = std::isfinite(percent) && percent >= 0
                            ? std::clamp(percent, 0.0, 100.0) : -1;
    if (next == percent_) return;
    percent_ = next;
    if (reducedMotion_ || !isVisible() || displayed_ < 0 || next < 0) {
        animation_->stop();
        displayed_ = next;
        update();
        return;
    }
    animationFrom_ = displayed_;
    animationStart_ = QDateTime::currentMSecsSinceEpoch();
    animation_->start();
}

void AetherGauge::setReducedMotion(bool reduced)
{
    reducedMotion_ = reduced;
    if (reduced) {
        animation_->stop();
        displayed_ = percent_;
        update();
    }
}

void AetherGauge::setCaption(const QString& caption)
{
    caption_ = AetherI18n::text(caption);
    update();
}

void AetherGauge::setAccentColor(const QColor& color)
{
    accent_ = color;
    update();
}

void AetherGauge::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const qreal size = std::min(width(), height()) - 18.0;
    const QRectF ring((width() - size) / 2, (height() - size) / 2, size, size);
    constexpr int start = 225 * 16;
    constexpr int sweep = -270 * 16;
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(AetherTheme::border, 8, Qt::SolidLine, Qt::RoundCap));
    painter.drawArc(ring, start, sweep);
    if (displayed_ >= 0) {
        painter.setPen(QPen(accent_, 8, Qt::SolidLine, Qt::RoundCap));
        painter.drawArc(ring, start, static_cast<int>(sweep * displayed_ / 100.0));
    }
    painter.setPen(AetherTheme::text);
    QFont valueFont = painter.font();
    valueFont.setBold(true);
    valueFont.setPixelSize(std::max(17, static_cast<int>(size * 0.24)));
    painter.setFont(valueFont);
    const QString value = displayed_ >= 0 ? QString::number(displayed_, 'f', 0) + "%" : "N/A";
    painter.drawText(QRectF(ring.left(), ring.top() + size * 0.26, size, size * 0.34),
                     Qt::AlignCenter, value);
    valueFont.setBold(false);
    valueFont.setPixelSize(10);
    painter.setFont(valueFont);
    painter.setPen(AetherTheme::muted);
    painter.drawText(QRectF(ring.left(), ring.top() + size * 0.56, size, size * 0.18),
                     Qt::AlignCenter, caption_);
}
