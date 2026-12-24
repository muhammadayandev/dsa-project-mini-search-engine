#ifndef SWITCH_H
#define SWITCH_H

#include "Button.h"

// On or off. The knob slides to its new side.
class Switch : public ClickableWidget{
    Q_OBJECT

private:
    AnimatedValue knob;

public:
    static constexpr int MARGIN = 4;   // Room for the focus ring

    Switch(const QString& name, bool on, QWidget* parent = nullptr);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
};

#endif
