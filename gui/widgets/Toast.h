#ifndef TOAST_H
#define TOAST_H

#include <QTimer>
#include <QWidget>
#include "../theme/Motion.h"
#include "Button.h"

// A short confirmation in the lower right corner that leaves by itself
class Toast : public QWidget{
    Q_OBJECT

private:
    static constexpr int MARGIN = 24;   // Room for the shadow
    QString message;
    bool showsTick = true;
    AnimatedValue presence;
    AnimatedValue tick;
    QTimer leaveTimer;

    // Takes the clicks and the keyboard for the action; the toast draws it
    class Action : public ClickableWidget{
    public:
        using ClickableWidget::ClickableWidget;
        bool isHighlighted() const{ return keyboardFocus; }
        qreal hover() const{ return hoverAmount.value(); }
    protected:
        void paintEvent(QPaintEvent*) override{}   // Repainting it repaints the toast below
    };
    Action* action;

public:
    explicit Toast(QWidget* parent);
    // With an action, the message stays longer and can be answered
    void showMessage(const QString& text, bool success = true, const QString& actionText = QString());
    QAbstractButton* actionButton() const;
    QString currentMessage() const;
    void place();

signals:
    void actionChosen();

protected:
    void paintEvent(QPaintEvent* event) override;
};

#endif
