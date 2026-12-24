#ifndef SEGMENTED_CONTROL_H
#define SEGMENTED_CONTROL_H

#include <QButtonGroup>
#include <QStringList>
#include <QVector>
#include <QWidget>
#include "../theme/Motion.h"
#include "Button.h"

// One of a few choices. The raised part slides to the chosen one.
class SegmentedControl : public QWidget{
    Q_OBJECT

private:
    class Segment : public ClickableWidget{
    public:
        Segment(const QString& text, QWidget* parent);
        QSize sizeHint() const override;
    protected:
        void paintEvent(QPaintEvent* event) override;
    };

    QButtonGroup group;
    QVector<Segment*> segments;
    AnimatedValue thumbLeft;
    AnimatedValue thumbWidth;

    void placeThumb(bool animated);

public:
    SegmentedControl(const QString& name, const QStringList& choices, int selected, QWidget* parent = nullptr);
    int selectedIndex() const;
    void setSelectedIndex(int index);

signals:
    void selected(int index);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
};

#endif
