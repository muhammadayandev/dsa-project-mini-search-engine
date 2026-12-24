#include "Progress.h"
#include "../theme/Theme.h"
#include <QPainter>

ProgressBar::ProgressBar(QWidget* parent) : QWidget(parent), shown(this, 0.0, [this]{ update(); }){
    setFixedHeight(4);
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
}

void ProgressBar::setProgress(int done, int total){
    shown.animateLinearTo(total <= 0 ? 0.0 : (qreal)done / total, 160);
}

void ProgressBar::reset(){
    shown.jumpTo(0.0);
}

void ProgressBar::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(c.line2);
    painter.drawRoundedRect(rect(), 2, 2);
    if(shown.value() > 0.0){
        painter.setBrush(c.ink);
        painter.drawRoundedRect(QRectF(0, 0, qMax(4.0, width() * shown.value()), height()), 2, 2);
    }
}

WaitingLine::WaitingLine(QWidget* parent) : QWidget(parent){
    setFixedHeight(2);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    hide();
    delay.setSingleShot(true);
    delay.setInterval(150);
    connect(&delay, &QTimer::timeout, this, [this]{
        show();
        raise();
        if(!Motion::isReduced()){
            sweep.start();
        }
    });
    QEasingCurve curve(QEasingCurve::BezierSpline);
    curve.addCubicBezierSegment(QPointF(0.5, 0.1), QPointF(0.4, 0.9), QPointF(1.0, 1.0));
    sweep.setStartValue(-0.34);
    sweep.setEndValue(1.0);
    sweep.setDuration(900);
    sweep.setLoopCount(-1);
    sweep.setEasingCurve(curve);
    connect(&sweep, &QVariantAnimation::valueChanged, this, [this]{ update(); });
}

void WaitingLine::setWaiting(bool waiting){
    if(waiting){
        if(!isVisible() && !delay.isActive()){
            delay.start();
        }
        return;
    }
    delay.stop();
    sweep.stop();
    hide();
}

bool WaitingLine::isAnimating() const{
    return sweep.state() == QAbstractAnimation::Running;
}

void WaitingLine::paintEvent(QPaintEvent*){
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::colors().ink);
    qreal left = isAnimating() ? sweep.currentValue().toReal() : 0.33;
    painter.drawRoundedRect(QRectF(left * width(), 0, 0.34 * width(), 2), 1, 1);
}
