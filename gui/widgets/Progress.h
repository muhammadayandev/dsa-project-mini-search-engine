#ifndef PROGRESS_H
#define PROGRESS_H

#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>
#include "../theme/Motion.h"

// A thin bar that follows real progress
class ProgressBar : public QWidget{
    Q_OBJECT

private:
    AnimatedValue shown;

public:
    explicit ProgressBar(QWidget* parent = nullptr);
    void setProgress(int done, int total);
    void reset();

protected:
    void paintEvent(QPaintEvent* event) override;
};

// A line that sweeps along the top edge while waiting. It appears only if the wait
// is noticeable, and its animation runs only while it is visible.
class WaitingLine : public QWidget{
    Q_OBJECT

private:
    QTimer delay;
    QVariantAnimation sweep;

public:
    explicit WaitingLine(QWidget* parent = nullptr);
    void setWaiting(bool waiting);
    bool isAnimating() const;

protected:
    void paintEvent(QPaintEvent* event) override;
};

#endif
