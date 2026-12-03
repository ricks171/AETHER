#pragma once
#include <QPushButton>
#include <QVector>
#include <QWidget>
class QPainter;
class QEnterEvent;
class QLabel;
class QVariantAnimation;

class AetherNavButton : public QPushButton
{
public:
    AetherNavButton(const QString& title, int icon, QWidget* parent = nullptr);
    void setSelected(bool selected);
    void setCompact(bool compact);
    void setReducedMotion(bool reduced);
protected:
    void paintEvent(QPaintEvent*) override;
    void enterEvent(QEnterEvent*) override;
    void leaveEvent(QEvent*) override;
private:
    void drawIcon(QPainter& painter, const QRectF& rect);
    void animateHover(qreal target);
    int icon_ = 0;
    qreal hover_ = 0;
    qreal selected_ = 0;
    bool compact_ = false;
    bool reduced_ = false;
    QVariantAnimation* hoverAnimation_ = nullptr;
    QVariantAnimation* selectedAnimation_ = nullptr;
};

class AetherSidebar : public QWidget
{
public:
    explicit AetherSidebar(QWidget* parent = nullptr);
    void setCurrentIndex(int index);
    void setCompact(bool compact);
    void setReducedMotion(bool reduced);
    int currentIndex() const { return currentIndex_; }
    const QVector<AetherNavButton*>& buttons() const { return buttons_; }
private:
    QVector<AetherNavButton*> buttons_;
    QLabel* logo_ = nullptr;
    QLabel* caption_ = nullptr;
    int currentIndex_ = 0;
    bool compact_ = false;
};
