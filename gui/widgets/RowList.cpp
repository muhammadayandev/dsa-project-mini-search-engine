#include "RowList.h"
#include "../pages/ScrollPage.h"
#include "../theme/Theme.h"
#include <QKeyEvent>
#include <QMouseEvent>

RowList::RowList(QWidget* parent)
    : QListView(parent), hoverIn(this, 0.0, [this]{ viewport()->update(); }), hoverOut(this, 0.0, [this]{ viewport()->update(); }){
    setFrameShape(QFrame::NoFrame);
    setUniformItemSizes(true);
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setSelectionMode(QAbstractItemView::SingleSelection);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setTabKeyNavigation(false);
    setMouseTracking(true);
    viewport()->setAutoFillBackground(false);
    verticalScrollBar()->setSingleStep(24);

    auto applyTheme = [this]{
        ScrollPage::styleScrollBar(verticalScrollBar());
        viewport()->update();
    };
    connect(&Theme::instance(), &Theme::changed, this, applyTheme);
    connect(this, &QListView::clicked, this, [this](const QModelIndex& index){
        if(opensAt(index.row(), clickedAt)){
            emit rowOpened(index.row());
        }
    });
    applyTheme();
}

void RowList::forgetHover(){
    hoveredRow = leftRow = -1;
}

void RowList::selectQuietly(int row){
    quiet = true;
    setCurrentIndex(row < 0 ? QModelIndex() : model()->index(row, 0));
    quiet = false;
}

void RowList::currentChanged(const QModelIndex& current, const QModelIndex& previous){
    QListView::currentChanged(current, previous);
    if(!quiet && current.isValid()){
        emit rowSelected(current.row());
    }
}

qreal RowList::hoverOf(int row) const{
    return row == hoveredRow ? hoverIn.value() : row == leftRow ? hoverOut.value() : 0.0;
}

bool RowList::showsFocusOn(int row) const{
    return keyboardFocus && hasFocus() && row == currentIndex().row();
}

void RowList::setHoveredRow(int row){
    if(row == hoveredRow){
        return;
    }
    leftRow = hoveredRow;
    hoverOut.jumpTo(hoverIn.value());
    hoverOut.animateTo(0.0, Motion::HOVER);
    hoveredRow = row;
    hoverIn.jumpTo(0.0);
    if(row >= 0){
        hoverIn.animateTo(1.0, Motion::HOVER);
    }
}

void RowList::mouseMoveEvent(QMouseEvent* event){
    setHoveredRow(indexAt(event->position().toPoint()).row());
    QListView::mouseMoveEvent(event);
}

void RowList::mouseReleaseEvent(QMouseEvent* event){
    clickedAt = event->position().toPoint();
    QListView::mouseReleaseEvent(event);   // Emits clicked()
}

bool RowList::opensAt(int, const QPoint&) const{
    return true;
}

void RowList::leaveEvent(QEvent* event){
    setHoveredRow(-1);
    QListView::leaveEvent(event);
}

void RowList::keyPressEvent(QKeyEvent* event){
    if(event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter){
        if(currentIndex().isValid()){
            emit rowOpened(currentIndex().row());
        }
        return;
    }
    keyboardFocus = true;
    QListView::keyPressEvent(event);
}

void RowList::focusInEvent(QFocusEvent* event){
    keyboardFocus = event->reason() != Qt::MouseFocusReason && event->reason() != Qt::PopupFocusReason
        && event->reason() != Qt::ActiveWindowFocusReason;
    QListView::focusInEvent(event);
    viewport()->update();
}

void RowList::focusOutEvent(QFocusEvent* event){
    keyboardFocus = false;
    QListView::focusOutEvent(event);
    viewport()->update();
}
