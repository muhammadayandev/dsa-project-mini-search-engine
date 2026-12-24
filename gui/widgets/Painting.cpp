#include "Painting.h"
#include "../theme/Theme.h"

// Layered outlines that fade outwards: cheap, and only drawn where needed
void Painting::softShadow(QPainter& painter, const QRectF& box, qreal radius, int spread, int offset, qreal strength){
    if(strength <= 0.0 || spread <= 0){
        return;
    }
    QColor color = Theme::colors().shadow;
    painter.save();
    painter.setPen(Qt::NoPen);
    const qreal total = color.alphaF() * strength;
    for(int i = spread; i >= 1; i -= 2){
        qreal nearness = 1.0 - (qreal)i / (spread + 1);
        color.setAlphaF(qBound(0.0, total * nearness * 2.0 / spread * 1.6, 1.0));
        painter.setBrush(color);
        qreal grow = i * 0.55;
        painter.drawRoundedRect(box.adjusted(-grow, -grow + offset, grow, grow + offset), radius + grow, radius + grow);
    }
    painter.restore();
}

// A crisp line just outside the box, like the hairlines in the design
void Painting::outline(QPainter& painter, const QRectF& box, qreal radius, const QColor& color, qreal width){
    painter.save();
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(color, width));
    qreal half = width / 2.0;
    painter.drawRoundedRect(box.adjusted(-half, -half, half, half), radius + half, radius + half);
    painter.restore();
}

void Painting::focusRing(QPainter& painter, const QRectF& box, qreal radius){
    outline(painter, box.adjusted(-1.5, -1.5, 1.5, 1.5), radius + 1.5, Theme::colors().ink, 1.75);
}
