#include "Label.h"
#include "../theme/Theme.h"
#include <QPainter>
#include <QTextLayout>
#include <cmath>

Label::Label(const QString& text, TextStyle textStyle, TextColor textColor, QWidget* parent)
    : QLabel(text, parent), style(textStyle), color(textColor){
    setFont(Type::font(style));
    setTextFormat(Qt::PlainText);
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
}

QSize Label::sizeHint() const{
    if(wordWrap()){
        int width = qMin(380, (int)std::ceil(QFontMetricsF(font()).horizontalAdvance(text())) + 1);
        return QSize(width, heightForWidth(width));
    }
    return QSize((int)std::ceil(QFontMetricsF(font()).horizontalAdvance(text())) + 1, Type::lineHeight(style));
}

QSize Label::minimumSizeHint() const{
    return QSize(24, Type::lineHeight(style));
}

bool Label::hasHeightForWidth() const{
    return wordWrap();
}

int Label::heightForWidth(int width) const{
    return wordWrap() ? layoutText(width, nullptr) : Type::lineHeight(style);
}

int Label::layoutText(int width, QPainter* painter) const{
    const int lineHeight = Type::lineHeight(style);
    // A line break in the text starts a new line on the screen
    QTextLayout layout(QString(text()).replace('\n', QChar::LineSeparator), font());
    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    layout.setTextOption(option);
    layout.beginLayout();
    int height = 0;
    for(QTextLine line = layout.createLine(); line.isValid(); line = layout.createLine()){
        line.setLineWidth(qMax(1, width));
        line.setPosition(QPointF(0, height + (lineHeight - line.height()) / 2.0));
        height += lineHeight;
    }
    layout.endLayout();
    if(painter != nullptr){
        layout.draw(painter, QPointF(0, 0));
    }
    return qMax(height, lineHeight);
}

void Label::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    QPainter painter(this);
    painter.setPen(color == TextColor::Ink ? c.ink : color == TextColor::Ink2 ? c.ink2 : c.ink3);
    painter.setFont(font());
    if(wordWrap()){
        layoutText(width(), &painter);
        return;
    }
    QString shown = QFontMetricsF(font()).elidedText(text(), Qt::ElideRight, width());
    painter.drawText(rect(), Qt::AlignVCenter | Qt::AlignLeft | Qt::TextSingleLine, shown);
}
