#ifndef MOTION_H
#define MOTION_H

#include <QEasingCurve>
#include <QObject>
#include <QVariantAnimation>
#include <functional>

enum class MotionMode{
    System,    // Follow "Animation effects" in the Windows accessibility settings
    Full,
    Reduced
};

// One place that decides whether things move. With motion reduced, every animation
// jumps straight to its end; progress is still shown because it carries information.
class Motion{
private:
    static MotionMode currentMode;

public:
    // Durations from the approved Motion board, in milliseconds
    static constexpr int HOVER = 140;
    static constexpr int PRESS = 100;
    static constexpr int FADE = 200;
    static constexpr int FOCUS = 200;
    static constexpr int PAGE = 220;
    static constexpr int GLIDE = 260;
    static constexpr int ENTER = 280;
    static constexpr int STAGGER = 35;
    static constexpr int STAGGER_LIMIT = 8;

    static void setMode(MotionMode mode);
    static MotionMode mode();
    static bool isReduced();
    static QEasingCurve easing();   // Quick start, long soft landing
};

// A number that moves smoothly to its target. Keeps no timer running while at rest.
class AnimatedValue : public QObject{
    Q_OBJECT

private:
    QVariantAnimation animation;
    qreal current;
    qreal target;
    std::function<void()> onChange;

public:
    AnimatedValue(QObject* parent, qreal start, std::function<void()> changed);

    void animateTo(qreal newTarget, int duration, int delay = 0);
    void animateLinearTo(qreal newTarget, int duration);
    void jumpTo(qreal value);
    qreal value() const;
    qreal targetValue() const;
    bool isRunning() const;

private:
    void start(qreal newTarget, int duration, const QEasingCurve& curve);
    int pendingDelay = 0;
};

#endif
