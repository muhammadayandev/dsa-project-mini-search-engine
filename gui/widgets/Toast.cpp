#include "Toast.h"
#include "../theme/Icons.h"
#include "../theme/Theme.h"
#include "../theme/Type.h"
#include "Painting.h"
#include <QAccessible>
#include <cmath>

Toast::Toast(QWidget* parent)
    : QWidget(parent),
      presence(this, 0.0, [this]{
          if(presence.value() <= 0.0 && presence.targetValue() <= 0.0){
              hide();
          }
          update();
      }),
      tick(this, 0.0, [this]{ update(); }){
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setFont(Type::font(TextStyle::Label));
    action = new Action(this);
    action->hide();
    connect(action, &QAbstractButton::clicked, this, [this]{
        action->hide();
        presence.animateTo(0.0, 180);
        emit actionChosen();
    });
    leaveTimer.setSingleShot(true);
    connect(&leaveTimer, &QTimer::timeout, this, [this]{
        action->hide();
        presence.animateTo(0.0, 180);
    });
    hide();
}

QAbstractButton* Toast::actionButton() const{
    return action;
}

void Toast::showMessage(const QString& text, bool success, const QString& actionText){
    message = text;
    showsTick = success;
    setAccessibleName(text);
    int width = (int)std::ceil(QFontMetricsF(font()).horizontalAdvance(text)) + 32 + (success ? 27 : 0);
    const bool answerable = !actionText.isEmpty();
    int actionWidth = answerable ? (int)std::ceil(QFontMetricsF(Type::font(13, QFont::DemiBold, -0.003)).horizontalAdvance(actionText)) + 20 : 0;
    width = qMin(width, qMax(200, parentWidget()->width() - 40 - actionWidth));   // Long searches are shortened
    width += answerable ? actionWidth - 4 : 0;
    setAttribute(Qt::WA_TransparentForMouseEvents, !answerable);
    action->setText(actionText);
    action->setAccessibleName(actionText);
    action->setGeometry(MARGIN + width - 8 - actionWidth, MARGIN + 7, actionWidth, 30);
    action->setVisible(answerable);
    resize(width + 2 * MARGIN, 44 + 2 * MARGIN);
    place();
    show();
    raise();
    presence.jumpTo(0.0);
    show();   // jumpTo(0) hides it
    presence.animateTo(1.0, Motion::ENTER);
    tick.jumpTo(0.0);
    tick.animateTo(1.0, 420, 120);
    leaveTimer.start(answerable ? 6000 : success ? 2800 : 5000);   // Problems stay a little longer

    QAccessibleEvent announcement(this, QAccessible::Alert);
    QAccessible::updateAccessibility(&announcement);
}

QString Toast::currentMessage() const{
    return isVisible() ? message : QString();
}

void Toast::place(){
    QSize space = parentWidget()->size();
    move(space.width() - width() - 20 + MARGIN, space.height() - height() - 20 + MARGIN);
}

void Toast::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    qreal here = presence.value();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setOpacity(here);
    bool leaving = presence.targetValue() <= 0.0;
    painter.translate(0, (1.0 - here) * (leaving ? 6.0 : 14.0));

    QRectF box = QRectF(rect()).adjusted(MARGIN, MARGIN, -MARGIN, -MARGIN);
    Painting::softShadow(painter, box, 10, 20, 6, 1.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(c.button);
    painter.drawRoundedRect(box, 10, 10);

    qreal textLeft = box.left() + 16;
    if(showsTick){
        Icons::paint(painter, Icon::Check, QRectF(box.left() + 13, box.center().y() - 8.5, 17, 17), c.buttonInk, tick.value());
        textLeft = box.left() + 13 + 17 + 10;
    }
    painter.setPen(c.buttonInk);
    painter.setFont(font());
    qreal textRight = action->isHidden() ? box.right() - 16 : action->x() - 6;
    painter.drawText(QRectF(textLeft, box.top(), textRight - textLeft + 1, box.height()), Qt::AlignVCenter | Qt::AlignLeft,
                     QFontMetricsF(font()).elidedText(message, Qt::ElideMiddle, textRight - textLeft + 1));
    if(!action->isHidden()){
        QRectF area(action->geometry());
        QColor shade = c.buttonInk;
        shade.setAlphaF(0.14 * action->hover());
        painter.setPen(Qt::NoPen);
        painter.setBrush(shade);
        painter.drawRoundedRect(area, 6, 6);
        QFont strong = Type::font(13, QFont::DemiBold, -0.003);
        strong.setUnderline(true);
        painter.setFont(strong);
        painter.setPen(c.buttonInk);
        painter.drawText(area, Qt::AlignCenter, action->text());
        if(action->isHighlighted()){
            Painting::outline(painter, area.adjusted(1, 1, -1, -1), 5, c.buttonInk, 1.75);
        }
    }
}
