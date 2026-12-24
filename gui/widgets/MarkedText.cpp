#include "MarkedText.h"
#include "../theme/Theme.h"
#include "../theme/Type.h"
#include <algorithm>

QTextCharFormat MarkedText::format(){
    QTextCharFormat format;
    format.setForeground(Theme::colors().markerInk);
    return format;
}

void MarkedText::paintMarkers(QPainter& painter, const QTextLayout& layout, const QFont& font, const QPointF& offset,
                              const QVector<TextMark>& marks, qsizetype textStart, qsizetype textLength){
    const qsizetype textEnd = textStart + textLength;
    QFontMetricsF metrics(font);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::colors().marker);
    auto mark = std::lower_bound(marks.begin(), marks.end(), textStart, [](const TextMark& m, qsizetype position){ return m.end() <= position; });
    for(; mark != marks.end() && mark->start < textEnd; ++mark){
        int from = (int)(qMax(mark->start, textStart) - textStart);
        int to = (int)(qMin(mark->end(), textEnd) - textStart);
        for(int i = layout.lineForTextPosition(from).lineNumber(); i >= 0 && i < layout.lineCount(); i++){
            QTextLine line = layout.lineAt(i);
            int lineEnd = line.textStart() + line.textLength();
            if(line.textStart() >= to){
                break;
            }
            qreal left = line.cursorToX(qMax(from, line.textStart()));
            qreal right = line.cursorToX(qMin(to, lineEnd));
            qreal baseline = line.y() + line.ascent();
            QRectF box(left - 2, baseline - metrics.ascent() - 0.5, right - left + 4, metrics.ascent() + metrics.descent() + 1);
            painter.drawRoundedRect(box.translated(offset), 3, 3);
        }
    }
}

void MarkedText::paint(QPainter& painter, const QRectF& area, const QString& text, const QVector<TextMark>& marks,
                       const QFont& font, const QColor& color, int lineHeight, int lines){
    QVector<TextMark> shownMarks = marks;
    auto prepare = [&](QTextLayout& layout){
        QTextOption option;
        option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        layout.setTextOption(option);
        QList<QTextLayout::FormatRange> formats;
        for(const TextMark& mark : std::as_const(shownMarks)){
            formats.append({(int)mark.start, (int)mark.length, format()});
        }
        layout.setFormats(formats);
        layout.beginLayout();
        for(int i = 0; i < lines; i++){
            QTextLine line = layout.createLine();
            if(!line.isValid()){
                break;
            }
            line.setLineWidth(area.width());
            line.setPosition(QPointF(0, i * lineHeight + (lineHeight - line.height()) / 2.0));
        }
        layout.endLayout();
    };

    QTextLayout layout(text, font);
    prepare(layout);
    if(layout.lineCount() > 0){
        QTextLine last = layout.lineAt(layout.lineCount() - 1);
        int shown = last.textStart() + last.textLength();
        if(shown < text.size()){
            // Shorten the last line. The marks before the cut keep their places.
            QString line = text.mid(last.textStart(), last.textLength()).trimmed();
            QString ellipsis = QStringLiteral(" \u2026");
            QFontMetricsF metrics(font);
            while(!line.isEmpty() && metrics.horizontalAdvance(line + ellipsis) > area.width() - 6){
                qsizetype space = line.lastIndexOf(' ');
                line.truncate(space > 0 ? space : line.size() - 1);
            }
            const qsizetype kept = last.textStart() + line.size();
            shownMarks.removeIf([kept](const TextMark& mark){ return mark.end() > kept; });
            layout.setText(text.left(last.textStart()) + line + ellipsis);
            prepare(layout);
        }
    }
    paintMarkers(painter, layout, font, area.topLeft(), shownMarks, 0, layout.text().size());
    painter.setPen(color);
    layout.draw(&painter, area.topLeft());
}
