#ifndef MARKED_TEXT_H
#define MARKED_TEXT_H

#include <QPainter>
#include <QTextLayout>
#include "../service/TextMarks.h"

// Draws the marker behind words that the search found
class MarkedText{
public:
    static QTextCharFormat format();     // How marked words themselves are written
    // textStart and textLength say which part of the marked text the layout holds
    static void paintMarkers(QPainter& painter, const QTextLayout& layout, const QFont& font, const QPointF& offset,
                             const QVector<TextMark>& marks, qsizetype textStart, qsizetype textLength);

    // A few lines of text; the last one is shortened if there is more
    static void paint(QPainter& painter, const QRectF& area, const QString& text, const QVector<TextMark>& marks,
                      const QFont& font, const QColor& color, int lineHeight, int lines);
};

#endif
