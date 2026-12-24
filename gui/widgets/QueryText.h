#ifndef QUERY_TEXT_H
#define QUERY_TEXT_H

#include <QPainter>
#include <QString>

// Writes a query with AND and OR smaller and quieter than the words around them
class QueryText{
public:
    static void paint(QPainter& painter, const QRectF& area, const QString& query);
};

#endif
