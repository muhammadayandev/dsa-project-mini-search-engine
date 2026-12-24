#include "Button.h"
#include "../theme/Theme.h"
#include "../theme/Type.h"
#include "Painting.h"
#include <QEvent>
#include <QFocusEvent>
#include <cmath>

ClickableWidget::ClickableWidget(QWidget* parent)
    : QAbstractButton(parent),
      hoverAmount(this, 0.0, [this]{ update(); }),
      pressAmount(this, 0.0, [this]{ update(); }){
    setAttribute(Qt::WA_Hover);
    setFocusPolicy(Qt::StrongFocus);
    connect(this, &QAbstractButton::pressed, this, [this]{ pressAmount.animateTo(1.0, Motion::PRESS); });
    connect(this, &QAbstractButton::released, this, [this]{ pressAmount.animateTo(0.0, Motion::PRESS); });
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
}

bool ClickableWidget::event(QEvent* event){
    if(event->type() == QEvent::HoverEnter && isEnabled()){
        hoverAmount.animateTo(1.0, Motion::HOVER);
    }
    else if(event->type() == QEvent::HoverLeave || event->type() == QEvent::Hide){
        hoverAmount.animateTo(0.0, Motion::HOVER);
    }
    return QAbstractButton::event(event);
}

void ClickableWidget::focusInEvent(QFocusEvent* event){
    keyboardFocus = event->reason() == Qt::TabFocusReason || event->reason() == Qt::BacktabFocusReason
        || event->reason() == Qt::ShortcutFocusReason;
    QAbstractButton::focusInEvent(event);
    update();
}

void ClickableWidget::focusOutEvent(QFocusEvent* event){
    keyboardFocus = false;
    QAbstractButton::focusOutEvent(event);
    update();
}

void ClickableWidget::changeEvent(QEvent* event){
    if(event->type() == QEvent::EnabledChange && !isEnabled()){
        hoverAmount.jumpTo(0.0);
        pressAmount.jumpTo(0.0);
    }
    QAbstractButton::changeEvent(event);
}

Button::Button(const QString& text, ButtonKind buttonKind, QWidget* parent)
    : ClickableWidget(parent), kind(buttonKind){
    setText(text);
    setFont(Type::font(TextStyle::Label));
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void Button::setIconShape(Icon shape){
    icon = shape;
    updateGeometry();
    update();
}

void Button::setShape(int height, int padding, qreal cornerRadius){
    buttonHeight = height;
    sidePadding = padding;
    radius = cornerRadius;
    updateGeometry();
}

QSize Button::sizeHint() const{
    int width = (int)std::ceil(QFontMetricsF(font()).horizontalAdvance(text())) + 2 * sidePadding;
    if(icon != Icon::None){
        width += 17 + (text().isEmpty() ? 0 : 7);
    }
    return QSize(width + 2 * MARGIN, buttonHeight + 2 * MARGIN);
}

QSize Button::minimumSizeHint() const{
    return sizeHint();
}

void Button::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    if(!isEnabled()){
        painter.setOpacity(0.42);
    }

    qreal scale = 1.0 - 0.025 * pressAmount.value();
    QPointF centre = QRectF(rect()).center();
    painter.translate(centre);
    painter.scale(scale, scale);
    painter.translate(-centre);

    QRectF box = QRectF(rect()).adjusted(MARGIN, MARGIN, -MARGIN, -MARGIN);
    qreal hover = hoverAmount.value();
    QColor ink = c.ink;
    painter.setPen(Qt::NoPen);

    if(kind == ButtonKind::Primary){
        painter.setBrush(Theme::blend(c.button, c.buttonHover, hover));
        painter.drawRoundedRect(box, radius, radius);
        ink = c.buttonInk;
    }
    else if(kind == ButtonKind::Secondary){
        Painting::softShadow(painter, box, radius, 3, 1, 0.5);
        painter.setBrush(c.raised);
        painter.drawRoundedRect(box, radius, radius);
        painter.setBrush(Theme::blend(QColor(0, 0, 0, 0), c.hover, hover));
        painter.drawRoundedRect(box, radius, radius);
        Painting::outline(painter, box, radius, c.line2);
    }
    else{
        painter.setBrush(isChecked() ? c.selected : Theme::blend(QColor(0, 0, 0, 0), c.selected, hover));
        painter.drawRoundedRect(box, radius, radius);
        ink = kind == ButtonKind::Danger ? c.danger : isChecked() ? c.ink : Theme::blend(c.ink2, c.ink, hover);
    }

    QRectF content = box.adjusted(sidePadding, 0, -sidePadding, 0);
    if(icon != Icon::None){
        QRectF iconArea(text().isEmpty() ? box.center().x() - 8.5 : content.left(), box.center().y() - 8.5, 17, 17);
        Icons::paint(painter, icon, iconArea, ink);
        content.setLeft(iconArea.right() + 7);
    }
    painter.setPen(ink);
    painter.setFont(font());
    painter.drawText(content, Qt::AlignVCenter | (icon == Icon::None ? Qt::AlignHCenter : Qt::AlignLeft), text());

    if(keyboardFocus){
        Painting::focusRing(painter, box, radius);
    }
}
