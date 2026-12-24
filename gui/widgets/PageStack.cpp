#include "PageStack.h"
#include "../theme/Theme.h"
#include "Painting.h"

FadingPicture::FadingPicture(QWidget* parent)
    : QWidget(parent), amount(this, 0.0, [this]{
          if(!amount.isRunning() && amount.value() == amount.targetValue()){
              hide();
              picture = QPixmap();   // Do not hold the memory between transitions
          }
          update();
      }){
    setAttribute(Qt::WA_TransparentForMouseEvents);
    hide();
}

void FadingPicture::arrive(const QPixmap& newPicture, int duration){
    amount.jumpTo(0.0);
    picture = newPicture;
    arriving = true;
    show();
    raise();
    amount.animateTo(1.0, duration);
}

void FadingPicture::leave(const QPixmap& oldPicture, int duration){
    amount.jumpTo(1.0);
    picture = oldPicture;
    arriving = false;
    show();
    raise();
    amount.animateTo(0.0, duration);
}

void FadingPicture::paintEvent(QPaintEvent*){
    QPainter painter(this);
    if(arriving){
        painter.fillRect(rect(), Theme::colors().surface);
    }
    painter.setOpacity(amount.value());
    painter.drawPixmap(QPointF(0, arriving ? (1.0 - amount.value()) * 6.0 : 0.0), picture);
}

PageStack::PageStack(QWidget* parent) : QWidget(parent){
    transition = new FadingPicture(this);
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
}

int PageStack::addPage(QWidget* page){
    page->setParent(this);
    page->hide();
    pages.append(page);
    return (int)pages.size() - 1;
}

// One pixel is kept for the outline, and the corners stay clear of the page
QRect PageStack::contentArea() const{
    return rect().adjusted(4, 4, -4, -4);
}

void PageStack::showPage(int index, PageChange change){
    if(index == current || index < 0 || index >= pages.size()){
        return;
    }
    QWidget* previous = current >= 0 ? pages[current] : nullptr;
    QWidget* next = pages[index];
    current = index;
    next->setGeometry(contentArea());

    bool animated = previous != nullptr && isVisible() && !Motion::isReduced();
    QPixmap before = animated && change == PageChange::Reveal ? previous->grab() : QPixmap();
    next->show();
    if(animated){
        transition->setGeometry(contentArea());
        if(change == PageChange::Reveal){
            transition->leave(before, Motion::PRESS);
        }
        else{
            transition->arrive(next->grab(), Motion::PAGE);
        }
    }
    if(previous != nullptr){
        previous->hide();
    }
}

int PageStack::currentIndex() const{
    return current;
}

bool PageStack::isMoving() const{
    return transition->isVisible();
}

void PageStack::resizeEvent(QResizeEvent* event){
    QWidget::resizeEvent(event);
    if(current >= 0){
        pages[current]->setGeometry(contentArea());
    }
    transition->hide();   // A picture of the old size would look wrong
    emit resized();
}

void PageStack::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    QRectF sheet = QRectF(rect()).adjusted(1, 1, -1, -2);
    painter.setPen(Qt::NoPen);
    QColor shade = c.shadow;
    shade.setAlphaF(shade.alphaF() * 0.35);
    painter.setBrush(shade);
    painter.drawRoundedRect(sheet.translated(0, 1), 10, 10);
    painter.setBrush(c.surface);
    painter.drawRoundedRect(sheet, 10, 10);
    Painting::outline(painter, sheet, 10, c.line);
}
