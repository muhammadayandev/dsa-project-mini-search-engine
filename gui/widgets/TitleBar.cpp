#include "TitleBar.h"
#include "../platform/WindowFrame.h"
#include "../theme/Icons.h"
#include "../theme/Theme.h"
#include "../theme/Type.h"
#include <QApplication>

TitleBar::TitleBar(QWidget* parent) : QWidget(parent){
    setFixedHeight(HEIGHT);
    setAttribute(Qt::WA_ContentsMarginsRespectsSafeArea, false);
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
}

void TitleBar::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    // Line up with the window buttons, whose height Windows decides
    const qreal buttonsHeight = WindowFrame::buttonsHeight(window());
    qreal centre = (buttonsHeight > 0 ? buttonsHeight : HEIGHT) / 2.0;
    Icons::paintLogo(painter, QRectF(18, centre - 9, 18, 18), c.ink);
    painter.setPen(c.ink);
    painter.setFont(Type::font(13, QFont::DemiBold, -0.008));
    painter.drawText(QRectF(45, centre - 10, 300, 20), Qt::AlignVCenter | Qt::AlignLeft, QApplication::applicationDisplayName());
}
