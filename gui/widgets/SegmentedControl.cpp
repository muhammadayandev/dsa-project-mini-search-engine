#include "SegmentedControl.h"
#include "../theme/Theme.h"
#include "../theme/Type.h"
#include "Painting.h"
#include <QHBoxLayout>
#include <cmath>

SegmentedControl::Segment::Segment(const QString& text, QWidget* parent) : ClickableWidget(parent){
    setText(text);
    setAccessibleName(text);
    setCheckable(true);
    setFont(Type::font(12.5, QFont::Medium, 0));
}

QSize SegmentedControl::Segment::sizeHint() const{
    return QSize((int)std::ceil(QFontMetricsF(font()).horizontalAdvance(text())) + 22, 28);
}

void SegmentedControl::Segment::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setFont(font());
    painter.setPen(isChecked() ? c.ink : Theme::blend(c.ink3, c.ink, hoverAmount.value()));
    painter.drawText(rect(), Qt::AlignCenter, text());
    if(keyboardFocus){
        Painting::outline(painter, QRectF(rect()).adjusted(2, 2, -2, -2), 5, c.ink, 1.75);
    }
}

SegmentedControl::SegmentedControl(const QString& name, const QStringList& choices, int selectedChoice, QWidget* parent)
    : QWidget(parent),
      thumbLeft(this, 0.0, [this]{ update(); }),
      thumbWidth(this, 0.0, [this]{ update(); }){
    setAccessibleName(name);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(3, 3, 3, 3);
    layout->setSpacing(0);
    for(int i = 0; i < choices.size(); i++){
        Segment* segment = new Segment(choices[i], this);
        segments.append(segment);
        group.addButton(segment, i);   // Arrow keys move between the choices
        layout->addWidget(segment);
    }
    segments[selectedChoice]->setChecked(true);
    connect(&group, &QButtonGroup::idToggled, this, [this](int id, bool checked){
        if(checked){
            placeThumb(true);
            emit selected(id);
        }
    });
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
}

int SegmentedControl::selectedIndex() const{
    return group.checkedId();
}

void SegmentedControl::setSelectedIndex(int index){
    segments[index]->setChecked(true);
}

void SegmentedControl::placeThumb(bool animated){
    QRect target = segments[group.checkedId()]->geometry();
    if(animated && isVisible()){
        thumbLeft.animateTo(target.left(), Motion::PAGE);
        thumbWidth.animateTo(target.width(), Motion::PAGE);
    }
    else{
        thumbLeft.jumpTo(target.left());
        thumbWidth.jumpTo(target.width());
    }
}

void SegmentedControl::resizeEvent(QResizeEvent* event){
    QWidget::resizeEvent(event);
    layout()->activate();
    placeThumb(false);
}

void SegmentedControl::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(c.hover);
    painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 8, 8);
    QRectF thumb(thumbLeft.value(), 3, thumbWidth.value(), height() - 6);
    Painting::softShadow(painter, thumb, 6, 3, 1, 0.5);
    painter.setPen(Qt::NoPen);
    painter.setBrush(c.raised);
    painter.drawRoundedRect(thumb, 6, 6);
    Painting::outline(painter, thumb, 6, c.line);
}
