#include "QueryText.h"
#include "../theme/Theme.h"
#include "../theme/Type.h"
#include <QRegularExpression>

void QueryText::paint(QPainter& painter, const QRectF& area, const QString& query){
    static const QRegularExpression operators("\\b(AND|OR)\\b");
    const Palette& c = Theme::colors();
    const QFont word = Type::font(14, QFont::Medium, -0.003);
    const QFont op = Type::font(11.2, QFont::Medium, 0.03);
    const QFontMetricsF metrics(word);
    const QString text = metrics.elidedText(query, Qt::ElideRight, area.width());
    const qreal baseline = area.top() + (area.height() + metrics.ascent() - metrics.descent()) / 2.0;
    qreal x = area.left();
    qsizetype position = 0;
    auto draw = [&](const QString& part, const QFont& font, const QColor& color){
        painter.setFont(font);
        painter.setPen(color);
        painter.drawText(QPointF(x, baseline), part);
        x += QFontMetricsF(font).horizontalAdvance(part);
    };
    QRegularExpressionMatchIterator matches = operators.globalMatch(text);
    while(matches.hasNext()){
        QRegularExpressionMatch match = matches.next();
        draw(text.mid(position, match.capturedStart() - position), word, c.ink);
        draw(match.captured(), op, c.ink3);
        position = match.capturedEnd();
    }
    draw(text.mid(position), word, c.ink);
}
