#include "ChoiceButton.h"
#include "../theme/Theme.h"
#include "../theme/Type.h"
#include "Painting.h"
#include <QActionGroup>
#include <QKeyEvent>
#include <QMenu>
#include <cmath>

ChoiceButton::ChoiceButton(const QString& what, const QStringList& options, bool withFrame, QWidget* parent)
    : ClickableWidget(parent), name(what), choices(options), framed(withFrame){
    setFont(framed ? Type::font(13, QFont::Normal, -0.003) : Type::font(TextStyle::Label));
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    connect(this, &QAbstractButton::clicked, this, &ChoiceButton::openMenu);
    setSelectedIndex(0);
}

int ChoiceButton::selectedIndex() const{
    return current;
}

void ChoiceButton::setSelectedIndex(int index){
    current = index;
    setText(choices[index]);
    setAccessibleName(name + ": " + choices[index]);
    updateGeometry();
    update();
}

void ChoiceButton::choose(int index){
    if(index != current && index >= 0 && index < choices.size()){
        setSelectedIndex(index);
        emit chosen(index);
    }
}

QSize ChoiceButton::sizeHint() const{
    QFontMetricsF metrics(font());
    qreal width = metrics.horizontalAdvance(text());
    if(framed){
        for(const QString& choice : choices){
            width = qMax(width, metrics.horizontalAdvance(choice));   // Does not jump when the choice changes
        }
    }
    return QSize((int)std::ceil(width) + 11 + 4 + 15 + 8 + 2 * MARGIN, 34 + 2 * MARGIN);
}

QSize ChoiceButton::minimumSizeHint() const{
    return sizeHint();
}

void ChoiceButton::openMenu(){
    const Palette& c = Theme::colors();
    auto css = [](const QColor& color){
        return QString("rgba(%1,%2,%3,%4)").arg(color.red()).arg(color.green()).arg(color.blue()).arg(color.alpha());
    };
    QMenu* menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setAttribute(Qt::WA_TranslucentBackground);
    menu->setWindowFlags(menu->windowFlags() | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
    menu->setFont(font());
    menu->setStyleSheet(QString(
        "QMenu{background:%1;border:1px solid %2;border-radius:9px;padding:5px;}"
        "QMenu::item{color:%3;padding:7px 26px 7px 11px;border-radius:6px;}"
        "QMenu::item:selected{background:%4;}"
        "QMenu::item:checked{font-weight:600;}"
        "QMenu::indicator{width:0;height:0;}"
    ).arg(c.raised.name(), css(c.line2), c.ink.name(), css(c.selected)));

    QActionGroup* group = new QActionGroup(menu);
    for(int i = 0; i < choices.size(); i++){
        QAction* action = menu->addAction(choices[i]);
        action->setCheckable(true);
        action->setChecked(i == current);
        group->addAction(action);
        connect(action, &QAction::triggered, this, [this, i]{ choose(i); });
    }
    menu->setActiveAction(menu->actions()[current]);
    menu->popup(mapToGlobal(QPoint(MARGIN, height() - MARGIN + 4)));
}

void ChoiceButton::keyPressEvent(QKeyEvent* event){
    if(event->key() == Qt::Key_Down || event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter){
        click();
        return;
    }
    ClickableWidget::keyPressEvent(event);
}

void ChoiceButton::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    QRectF box = QRectF(rect()).adjusted(MARGIN, MARGIN, -MARGIN, -MARGIN);
    qreal hover = hoverAmount.value();
    painter.setPen(Qt::NoPen);
    painter.setBrush(framed ? c.raised : Theme::blend(QColor(0, 0, 0, 0), c.selected, hover));
    painter.drawRoundedRect(box, 7, 7);
    if(framed){
        Painting::outline(painter, box, 7, Theme::blend(c.line2, c.ink3, hover));
    }
    QColor ink = framed ? c.ink : Theme::blend(c.ink2, c.ink, hover);
    painter.setPen(ink);
    painter.setFont(font());
    painter.drawText(box.adjusted(11, 0, -23, 0), Qt::AlignVCenter | Qt::AlignLeft, text());
    Icons::paint(painter, Icon::ChevronDown, QRectF(box.right() - 23, box.center().y() - 7.5, 15, 15), ink);
    if(keyboardFocus){
        Painting::focusRing(painter, box, 7);
    }
}
