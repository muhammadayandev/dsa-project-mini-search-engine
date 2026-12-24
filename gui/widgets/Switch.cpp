#include "Switch.h"
#include "../theme/Theme.h"
#include "Painting.h"

Switch::Switch(const QString& name, bool on, QWidget* parent)
    : ClickableWidget(parent), knob(this, on ? 1.0 : 0.0, [this]{ update(); }){
    setAccessibleName(name);
    setCheckable(true);
    setChecked(on);
    setFixedSize(sizeHint());
    connect(this, &QAbstractButton::toggled, this, [this](bool checked){ knob.animateTo(checked ? 1.0 : 0.0, Motion::PAGE); });
}

QSize Switch::sizeHint() const{
    return QSize(36 + 2 * MARGIN, 21 + 2 * MARGIN);
}

void Switch::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    const qreal on = knob.value();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    QRectF box = QRectF(rect()).adjusted(MARGIN, MARGIN, -MARGIN, -MARGIN);
    // The off state needs an outline to be recognised in both themes
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::blend(c.line2, c.button, on));
    painter.drawRoundedRect(box, 10.5, 10.5);
    if(on < 1.0){
        QColor edge = c.ink3;
        edge.setAlphaF((1.0 - on) * (0.75 + 0.25 * hoverAmount.value()));
        Painting::outline(painter, box.adjusted(1, 1, -1, -1), 9.5, edge);
    }
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::blend(c.ink3, c.buttonInk, on));
    painter.drawEllipse(QRectF(box.left() + 3 + 15 * on, box.top() + 3, 15, 15));
    if(keyboardFocus){
        Painting::focusRing(painter, box, 10.5);
    }
}
