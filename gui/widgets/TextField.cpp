#include "TextField.h"
#include "../theme/Theme.h"
#include "../theme/Type.h"
#include "Painting.h"

TextField::TextField(const QString& name, QWidget* parent) : QLineEdit(parent), focusAmount(this, 0.0, [this]{ update(); }){
    setFrame(false);
    setFont(Type::font(13, QFont::Normal, -0.003));
    setPlaceholderText(name);
    setAccessibleName(name);
    setTextMargins(MARGIN + 9, 0, MARGIN + 9, 0);
    setFixedHeight(34 + 2 * MARGIN);
    connect(&Theme::instance(), &Theme::changed, this, &TextField::applyTheme);
    applyTheme();
}

void TextField::applyTheme(){
    QPalette colors = palette();
    colors.setColor(QPalette::Base, Qt::transparent);
    colors.setColor(QPalette::Text, Theme::colors().ink);
    colors.setColor(QPalette::PlaceholderText, Theme::colors().ink3);
    setPalette(colors);
    update();
}

QSize TextField::sizeHint() const{
    return QSize(180, 34 + 2 * MARGIN);
}

void TextField::focusInEvent(QFocusEvent* event){
    focusAmount.animateTo(1.0, Motion::FOCUS);
    QLineEdit::focusInEvent(event);
}

void TextField::focusOutEvent(QFocusEvent* event){
    focusAmount.animateTo(0.0, Motion::FOCUS);
    QLineEdit::focusOutEvent(event);
}

void TextField::paintEvent(QPaintEvent* event){
    {
        const Palette& c = Theme::colors();
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        QRectF box = QRectF(rect()).adjusted(MARGIN, MARGIN, -MARGIN, -MARGIN);
        qreal focus = focusAmount.value();
        if(focus > 0.0){
            Painting::outline(painter, box.adjusted(-1, -1, 1, 1), 8, Theme::blend(QColor(0, 0, 0, 0), c.ring, focus), 3.0 * focus);
        }
        painter.setPen(Qt::NoPen);
        painter.setBrush(c.raised);
        painter.drawRoundedRect(box, 7, 7);
        Painting::outline(painter, box, 7, Theme::blend(c.line2, c.ink, focus));
    }
    QLineEdit::paintEvent(event);
}
