#ifndef BUTTON_H
#define BUTTON_H

#include <QAbstractButton>
#include "../theme/Icons.h"
#include "../theme/Motion.h"

enum class ButtonKind{
    Primary,
    Secondary,
    Ghost,
    Danger      // Quiet like Ghost, in the warning colour
};

// Shared behaviour of everything clickable: soft hover, small press feedback, and a
// focus ring that appears only when the keyboard is used.
class ClickableWidget : public QAbstractButton{
    Q_OBJECT

protected:
    AnimatedValue hoverAmount;
    AnimatedValue pressAmount;
    bool keyboardFocus = false;

    bool event(QEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void changeEvent(QEvent* event) override;

public:
    explicit ClickableWidget(QWidget* parent = nullptr);
};

class Button : public ClickableWidget{
    Q_OBJECT

private:
    ButtonKind kind;
    Icon icon = Icon::None;
    int buttonHeight = 34;
    int sidePadding = 13;
    qreal radius = 7;

public:
    static constexpr int MARGIN = 4;   // Room around the shape for the focus ring

    Button(const QString& text, ButtonKind buttonKind, QWidget* parent = nullptr);
    void setIconShape(Icon shape);
    void setShape(int height, int padding, qreal cornerRadius);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
};

#endif
