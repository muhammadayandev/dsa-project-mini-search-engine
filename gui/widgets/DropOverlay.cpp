#include "DropOverlay.h"
#include "../theme/Icons.h"
#include "../theme/Theme.h"
#include "../theme/Type.h"
#include "Painting.h"

DropOverlay::DropOverlay(QWidget* parent) : QWidget(parent), shown(this, 0.0, [this]{
          if(shown.value() <= 0.0 && shown.targetValue() <= 0.0){
              hide();
          }
          update();
      }){
    setAttribute(Qt::WA_TransparentForMouseEvents);
    hide();
}

void DropOverlay::appear(const QString& text, bool canDrop){
    message = text;
    possible = canDrop;
    setAccessibleName(text);
    show();
    raise();
    shown.animateTo(1.0, Motion::HOVER);
    update();
}

void DropOverlay::leave(){
    shown.animateTo(0.0, Motion::HOVER);
}

QString DropOverlay::currentMessage() const{
    return shown.targetValue() > 0.0 ? message : QString();
}

void DropOverlay::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setOpacity(shown.value());
    QColor cover = c.surface;
    cover.setAlphaF(0.94f);
    painter.setPen(Qt::NoPen);
    painter.setBrush(cover);
    painter.drawRoundedRect(rect(), 9, 9);

    const QColor ink = possible ? c.ink : c.ink3;
    QPen dashes(possible ? c.ink3 : c.line2, 1.5, Qt::CustomDashLine, Qt::RoundCap);
    dashes.setDashPattern({4, 4});
    painter.setPen(dashes);
    painter.setBrush(Qt::NoBrush);
    qreal inset = 18 + (1.0 - shown.value()) * 6;
    painter.drawRoundedRect(QRectF(rect()).adjusted(inset, inset, -inset, -inset), 12, 12);

    QPointF centre = QRectF(rect()).center();
    Icons::paint(painter, possible ? Icon::Plus : Icon::Close, QRectF(centre.x() - 14, centre.y() - 34, 28, 28), ink);
    painter.setPen(ink);
    painter.setFont(Type::font(TextStyle::Head));
    painter.drawText(QRectF(0, centre.y() + 4, width(), 24), Qt::AlignCenter, message);
}
