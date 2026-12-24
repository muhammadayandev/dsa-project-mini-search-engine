#ifndef PAGE_STACK_H
#define PAGE_STACK_H

#include <QPixmap>
#include <QVector>
#include <QWidget>
#include "../theme/Motion.h"

// Draws a still picture that fades, on top of the real widgets. Animating one picture
// is far cheaper than redrawing a whole screen of controls for every frame.
class FadingPicture : public QWidget{
    Q_OBJECT

private:
    QPixmap picture;
    AnimatedValue amount;
    bool arriving = false;

public:
    explicit FadingPicture(QWidget* parent);
    void arrive(const QPixmap& newPicture, int duration);   // Fade in and rise into place
    void leave(const QPixmap& oldPicture, int duration);    // Fade out over the new content

protected:
    void paintEvent(QPaintEvent* event) override;
};

enum class PageChange{
    Rise,      // The new page fades in while rising into place
    Reveal     // The old page fades away over the new one, whose own parts may already move
};

// The rounded sheet that shows one screen at a time
class PageStack : public QWidget{
    Q_OBJECT

private:
    QVector<QWidget*> pages;
    int current = -1;
    FadingPicture* transition;

    QRect contentArea() const;

public:
    explicit PageStack(QWidget* parent = nullptr);
    int addPage(QWidget* page);
    void showPage(int index, PageChange change = PageChange::Rise);
    int currentIndex() const;
    bool isMoving() const;

signals:
    void resized();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
};

#endif
