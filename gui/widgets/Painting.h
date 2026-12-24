#ifndef PAINTING_H
#define PAINTING_H

#include <QPainter>
#include <QWidget>

// Small drawing helpers shared by the custom controls
class Painting{
public:
    static void softShadow(QPainter& painter, const QRectF& box, qreal radius, int spread, int offset, qreal strength);
    static void outline(QPainter& painter, const QRectF& box, qreal radius, const QColor& color, qreal width = 1.0);
    static void focusRing(QPainter& painter, const QRectF& box, qreal radius);
};

#endif
