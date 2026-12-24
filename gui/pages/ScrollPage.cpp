#include "ScrollPage.h"
#include "../theme/Theme.h"
#include <QScrollBar>

ScrollPage::ScrollPage(QWidget* parent) : QScrollArea(parent){
    setFrameShape(QFrame::NoFrame);
    setWidgetResizable(true);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setFocusPolicy(Qt::NoFocus);
    content = new QWidget();
    column = new QVBoxLayout(content);
    column->setContentsMargins(32, 24, 32, 32);
    column->setSpacing(0);
    setWidget(content);
    connect(&Theme::instance(), &Theme::changed, this, &ScrollPage::applyTheme);
    applyTheme();
}

void ScrollPage::applyTheme(){
    styleScrollBar(verticalScrollBar());
}

void ScrollPage::styleScrollBar(QScrollBar* bar){
    auto css = [](const QColor& c){
        return QString("rgba(%1,%2,%3,%4)").arg(c.red()).arg(c.green()).arg(c.blue()).arg(c.alpha());
    };
    const Palette& c = Theme::colors();
    // Only the scroll bar uses a style sheet; everything else is painted by its own class
    bar->setStyleSheet(QString(
        "QScrollBar:vertical{background:transparent;width:10px;margin:2px;}"
        "QScrollBar::handle:vertical{background:%1;border-radius:3px;min-height:36px;}"
        "QScrollBar::handle:vertical:hover{background:%2;}"
        "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;}"
        "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:transparent;}"
    ).arg(css(c.line2), css(c.ink3)));
}
