#include "AetherSidebar.h"
#include "AetherTheme.h"
#include "../../i18n/AetherI18n.h"
#include <QEnterEvent>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QVariantAnimation>
#include <QVBoxLayout>
#include <QStringList>
#include <cmath>

AetherNavButton::AetherNavButton(const QString& title, int icon, QWidget* parent)
    : QPushButton(title, parent), icon_(icon)
{
    setObjectName("navButton");
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setMinimumHeight(44);
    setToolTip(title);
    setAccessibleName(title);
    hoverAnimation_ = new QVariantAnimation(this);
    selectedAnimation_ = new QVariantAnimation(this);
    connect(hoverAnimation_, &QVariantAnimation::valueChanged, this,
            [this](const QVariant& value) { hover_ = value.toReal(); update(); });
    connect(selectedAnimation_, &QVariantAnimation::valueChanged, this,
            [this](const QVariant& value) { selected_ = value.toReal(); update(); });
}

void AetherNavButton::setSelected(bool selected)
{
    setChecked(selected);
    selectedAnimation_->stop();
    if (reduced_) { selected_ = selected ? 1 : 0; update(); return; }
    selectedAnimation_->setStartValue(selected_);
    selectedAnimation_->setEndValue(selected ? 1.0 : 0.0);
    selectedAnimation_->setDuration(150);
    selectedAnimation_->start();
}

void AetherNavButton::setCompact(bool compact) { compact_ = compact; update(); }
void AetherNavButton::setReducedMotion(bool reduced)
{
    reduced_ = reduced;
    if (reduced) {
        hoverAnimation_->stop(); selectedAnimation_->stop();
        hover_ = underMouse() ? 1 : 0;
        selected_ = isChecked() ? 1 : 0;
        update();
    }
}

void AetherNavButton::animateHover(qreal target)
{
    hoverAnimation_->stop();
    if (reduced_) { hover_ = target; update(); return; }
    hoverAnimation_->setStartValue(hover_);
    hoverAnimation_->setEndValue(target);
    hoverAnimation_->setDuration(140);
    hoverAnimation_->start();
}

void AetherNavButton::enterEvent(QEnterEvent* event)
{
    QPushButton::enterEvent(event);
    animateHover(1);
}

void AetherNavButton::leaveEvent(QEvent* event)
{
    QPushButton::leaveEvent(event);
    animateHover(0);
}

void AetherNavButton::drawIcon(QPainter& p, const QRectF& box)
{
    p.save();
    p.translate(box.topLeft());
    p.scale(box.width() / 24, box.height() / 24);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(selected_ > 0.5 ? AetherTheme::primary : AetherTheme::muted, 1.8,
                  Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    switch (icon_) {
    case 0: // Dashboard
        for (int x : {3, 13}) for (int y : {3, 13}) p.drawRoundedRect(QRectF(x, y, 8, 8), 1.5, 1.5);
        break;
    case 1: // CPU
        p.drawRoundedRect(QRectF(5, 5, 14, 14), 2, 2);
        p.drawRect(QRectF(9, 9, 6, 6));
        for (int i : {8, 16}) {
            p.drawLine(QPointF(i, 2), QPointF(i, 5)); p.drawLine(QPointF(i, 19), QPointF(i, 22));
            p.drawLine(QPointF(2, i), QPointF(5, i)); p.drawLine(QPointF(19, i), QPointF(22, i));
        }
        break;
    case 2: // GPU
        p.drawRoundedRect(QRectF(2, 5, 19, 14), 2, 2);
        p.drawEllipse(QPointF(11, 12), 4, 4);
        p.drawLine(QPointF(21, 9), QPointF(23, 9)); p.drawLine(QPointF(21, 15), QPointF(23, 15));
        break;
    case 3: // RAM
        p.drawRoundedRect(QRectF(2, 7, 20, 10), 2, 2);
        for (int x : {6, 10, 14, 18}) p.drawLine(QPointF(x, 10), QPointF(x, 14));
        break;
    case 4: // Storage
        p.drawRoundedRect(QRectF(3, 4, 18, 16), 3, 3);
        p.drawLine(QPointF(5, 10), QPointF(19, 10));
        p.drawEllipse(QPointF(17, 15), 1, 1);
        break;
    case 5: // Network
        p.drawLine(QPointF(5, 17), QPointF(12, 6));
        p.drawLine(QPointF(12, 6), QPointF(19, 17));
        p.drawLine(QPointF(5, 17), QPointF(19, 17));
        for (QPointF point : {QPointF(5, 17), QPointF(12, 6), QPointF(19, 17)})
            p.drawEllipse(point, 2, 2);
        break;
    default: // Settings
        p.drawEllipse(QPointF(12, 12), 8, 8);
        p.drawEllipse(QPointF(12, 12), 3, 3);
        for (int i = 0; i < 8; ++i) {
            const qreal angle = i * 3.141592653589793 / 4;
            p.drawLine(QPointF(12 + std::cos(angle) * 8, 12 + std::sin(angle) * 8),
                       QPointF(12 + std::cos(angle) * 11, 12 + std::sin(angle) * 11));
        }
    }
    p.restore();
}

void AetherNavButton::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF area = rect().adjusted(3, 1, -3, -1);
    QColor top = AetherTheme::elevated;
    QColor bottom = AetherTheme::surface;
    top.setAlphaF(0.08 + 0.66 * selected_ + 0.28 * hover_);
    bottom.setAlphaF(0.08 + 0.55 * selected_ + 0.18 * hover_);
    QLinearGradient background(area.topLeft(), area.bottomLeft());
    background.setColorAt(0, top);
    background.setColorAt(1, bottom);
    p.setPen(Qt::NoPen);
    p.setBrush(background);
    p.drawRoundedRect(area, 8, 8);
    if (selected_ > 0) {
        QColor indicator = AetherTheme::primary;
        indicator.setAlphaF(selected_);
        p.setBrush(indicator);
        p.drawRoundedRect(QRectF(1, 11, 3, height() - 22), 1.5, 1.5);
    }
    const QRectF iconRect(compact_ ? (width() - 22) / 2.0 : 18, (height() - 22) / 2.0, 22, 22);
    drawIcon(p, iconRect);
    if (!compact_) {
        p.setPen(selected_ > 0.5 ? AetherTheme::text : AetherTheme::muted);
        p.drawText(QRectF(54, 0, width() - 62, height()), Qt::AlignVCenter, text());
    }
}

AetherSidebar::AetherSidebar(QWidget* parent) : QWidget(parent)
{
    setObjectName("sidebar");
    setFixedWidth(200);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(11, 23, 11, 18);
    layout->setSpacing(5);
    logo_ = new QLabel("AETHER", this);
    logo_->setObjectName("logo");
    logo_->setContentsMargins(10, 0, 0, 0);
    caption_ = new QLabel(AetherI18n::text("HARDWARE INTELLIGENCE"), this);
    caption_->setObjectName("logoCaption");
    caption_->setContentsMargins(11, 0, 0, 0);
    layout->addWidget(logo_);
    layout->addWidget(caption_);
    layout->addSpacing(26);
    const QStringList names{"Dashboard", "CPU", "GPU", "RAM", "Storage", "Network", "Settings"};
    for (int i = 0; i < names.size(); ++i) {
        auto* button = new AetherNavButton(AetherI18n::text(names[i]), i, this);
        buttons_.append(button);
        layout->addWidget(button);
    }
    layout->addStretch();
    setCurrentIndex(0);
}

void AetherSidebar::setCurrentIndex(int index)
{
    if (index < 0 || index >= buttons_.size()) return;
    currentIndex_ = index;
    for (int i = 0; i < buttons_.size(); ++i) buttons_[i]->setSelected(i == index);
}

void AetherSidebar::setCompact(bool compact)
{
    if (compact_ == compact) return;
    compact_ = compact;
    setFixedWidth(compact ? 72 : 200);
    logo_->setText(compact ? "A" : "AETHER");
    logo_->setContentsMargins(compact ? 11 : 10, 0, 0, 0);
    caption_->setVisible(!compact);
    for (auto* button : buttons_) button->setCompact(compact);
}

void AetherSidebar::setReducedMotion(bool reduced)
{
    for (auto* button : buttons_) button->setReducedMotion(reduced);
}
