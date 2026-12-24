#include "Motion.h"
#include <QPointF>
#include <QTimer>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

MotionMode Motion::currentMode = MotionMode::System;

void Motion::setMode(MotionMode mode){
    currentMode = mode;
}

MotionMode Motion::mode(){
    return currentMode;
}

bool Motion::isReduced(){
    if(currentMode != MotionMode::System){
        return currentMode == MotionMode::Reduced;
    }
#ifdef Q_OS_WIN
    BOOL animationsEnabled = TRUE;
    if(SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animationsEnabled, 0)){
        return !animationsEnabled;
    }
#endif
    return false;
}

QEasingCurve Motion::easing(){
    QEasingCurve curve(QEasingCurve::BezierSpline);
    curve.addCubicBezierSegment(QPointF(0.2, 0.8), QPointF(0.2, 1.0), QPointF(1.0, 1.0));
    return curve;
}

AnimatedValue::AnimatedValue(QObject* parent, qreal start, std::function<void()> changed)
    : QObject(parent), current(start), target(start), onChange(std::move(changed)){
    connect(&animation, &QVariantAnimation::valueChanged, this, [this](const QVariant& value){
        // Stopping or re-aiming an animation can emit one stale value
        if(animation.state() == QAbstractAnimation::Running){
            current = value.toReal();
            onChange();
        }
    });
    connect(&animation, &QVariantAnimation::finished, this, [this]{
        current = target;
        onChange();
    });
}

void AnimatedValue::start(qreal newTarget, int duration, const QEasingCurve& curve){
    animation.stop();
    target = newTarget;
    if(duration <= 0 || qFuzzyCompare(1.0 + current, 1.0 + target)){
        current = target;
        onChange();
        return;
    }
    animation.setStartValue(current);
    animation.setEndValue(target);
    animation.setDuration(duration);
    animation.setEasingCurve(curve);
    animation.start();
}

void AnimatedValue::animateTo(qreal newTarget, int duration, int delay){
    if(Motion::isReduced()){
        start(newTarget, 0, QEasingCurve());
        return;
    }
    if(delay > 0){
        target = newTarget;
        int ticket = ++pendingDelay;
        QTimer::singleShot(delay, this, [this, newTarget, duration, ticket]{
            if(ticket == pendingDelay){
                start(newTarget, duration, Motion::easing());
            }
        });
        return;
    }
    pendingDelay++;
    start(newTarget, duration, Motion::easing());
}

// For progress: kept even with reduced motion, because it shows real work
void AnimatedValue::animateLinearTo(qreal newTarget, int duration){
    pendingDelay++;
    start(newTarget, duration, QEasingCurve(QEasingCurve::Linear));
}

void AnimatedValue::jumpTo(qreal value){
    pendingDelay++;
    start(value, 0, QEasingCurve());
}

qreal AnimatedValue::value() const{
    return current;
}

qreal AnimatedValue::targetValue() const{
    return target;
}

bool AnimatedValue::isRunning() const{
    return animation.state() == QAbstractAnimation::Running;
}
