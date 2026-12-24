#include "HistoryList.h"
#include "../theme/Theme.h"
#include "../theme/Type.h"
#include "Painting.h"
#include "QueryText.h"
#include <QLocale>
#include <QMouseEvent>
#include <QScrollBar>

static const int CELL = 12;
static const int SCROLL_BAR = 10;

HistoryColumns HistoryColumns::in(const QRectF& row){
    const qreal kind = row.width() < 620 ? 110 : 170;
    const qreal found = 70;
    const qreal again = 126;
    HistoryColumns columns;
    qreal right = row.right() - SCROLL_BAR;
    columns.again = QRectF(right - again, row.top(), again - CELL, row.height());
    columns.found = QRectF(columns.again.left() - found, row.top(), found - CELL, row.height());
    columns.kind = QRectF(columns.found.left() - kind, row.top(), kind - CELL, row.height());
    columns.query = QRectF(row.left() + CELL, row.top(), columns.kind.left() - row.left() - 2 * CELL, row.height());
    return columns;
}

// ------------------------------------------------------------------ HistoryModel

void HistoryModel::setItems(const QVector<HistoryItem>& newItems){
    beginResetModel();
    items = newItems;
    endResetModel();
}

const HistoryItem& HistoryModel::item(int row) const{
    return items[row];
}

QString HistoryModel::nameOf(const QString& type){
    return type == "KEYWORD" ? tr("One word")
        : type == "BOOLEAN_AND" ? tr("All words")
        : type == "BOOLEAN_OR" ? tr("Any word")
        : type == "PHRASE" ? tr("Exact phrase") : type;
}

int HistoryModel::rowCount(const QModelIndex& parent) const{
    return parent.isValid() ? 0 : (int)items.size();
}

QVariant HistoryModel::data(const QModelIndex& index, int role) const{
    if(!index.isValid() || index.row() >= items.size()){
        return QVariant();
    }
    const HistoryItem& entry = items[index.row()];
    if(role == Qt::DisplayRole){
        return entry.query;
    }
    if(role == Qt::AccessibleTextRole){
        return tr("%1, matched as %2, %3 found").arg(entry.query, nameOf(entry.type)).arg(entry.results);
    }
    return QVariant();
}

// ------------------------------------------------------------------- HistoryList

HistoryList::Delegate::Delegate(HistoryList* parent) : QStyledItemDelegate(parent), list(parent){
}

QSize HistoryList::Delegate::sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const{
    return QSize(200, ROW_HEIGHT);
}

void HistoryList::Delegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const{
    const Palette& c = Theme::colors();
    const HistoryItem& entry = list->historyModel()->item(index.row());
    const QRectF box(option.rect);
    const HistoryColumns columns = HistoryColumns::in(QRectF(box.left(), box.top(), list->width(), box.height() - 1));
    const bool focused = list->showsFocusOn(index.row());
    const qreal hover = list->hoverOf(index.row());

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->fillRect(box, Theme::blend(QColor(0, 0, 0, 0), c.hover, focused ? 1.0 : hover));
    painter->fillRect(QRectF(box.left(), box.bottom() - 1, box.width(), 1), c.line);

    QueryText::paint(*painter, columns.query, entry.query);
    painter->setFont(Type::font(TextStyle::Meta));
    painter->setPen(c.ink3);
    painter->drawText(columns.kind, Qt::AlignVCenter | Qt::AlignLeft, HistoryModel::nameOf(entry.type));
    painter->setFont(Type::font(TextStyle::Body));
    painter->setPen(entry.results > 0 ? c.ink : c.ink3);
    painter->drawText(columns.found, Qt::AlignVCenter | Qt::AlignRight, QLocale(QLocale::English).toString(entry.results));

    painter->setOpacity(focused ? 1.0 : hover);
    QFont action = Type::font(TextStyle::Label);
    action.setUnderline(list->overAgain && hover > 0.0);
    painter->setFont(action);
    painter->setPen(c.ink);
    painter->drawText(columns.again, Qt::AlignVCenter | Qt::AlignRight, tr("Search again"));
    painter->setOpacity(1.0);

    if(focused){
        Painting::outline(*painter, box.adjusted(2, 2, -2, -3), 5, c.ink, 1.75);
    }
    painter->restore();
}

HistoryList::HistoryList(QWidget* parent) : RowList(parent){
    rows = new HistoryModel(this);
    setModel(rows);
    setItemDelegate(new Delegate(this));
    setAccessibleName(tr("Saved searches"));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Maximum);
    connect(this, &RowList::rowOpened, this, [this](int row){ emit searchAgain(rows->item(row).query); });
}

void HistoryList::setItems(const QVector<HistoryItem>& items){
    const int position = verticalScrollBar()->value();
    forgetHover();
    rows->setItems(items);
    updateGeometry();
    verticalScrollBar()->setValue(position);
}

HistoryModel* HistoryList::historyModel() const{
    return rows;
}

QRect HistoryList::againArea(int row) const{
    QRect area = visualRect(rows->index(row));
    return HistoryColumns::in(QRectF(area.left(), area.top(), width(), area.height())).again.toRect();
}

bool HistoryList::opensAt(int row, const QPoint& point) const{
    return againArea(row).adjusted(-6, 0, 6, 0).contains(point);
}

void HistoryList::mouseMoveEvent(QMouseEvent* event){
    QModelIndex index = indexAt(event->position().toPoint());
    bool over = index.isValid() && opensAt(index.row(), event->position().toPoint());
    if(over != overAgain){
        overAgain = over;
        viewport()->setCursor(over ? Qt::PointingHandCursor : Qt::ArrowCursor);
        viewport()->update();
    }
    RowList::mouseMoveEvent(event);
}

QSize HistoryList::sizeHint() const{
    return QSize(400, qMax(1, rows->rowCount()) * ROW_HEIGHT);
}

QSize HistoryList::minimumSizeHint() const{
    return QSize(200, ROW_HEIGHT);
}

// --------------------------------------------------------------- HistoryHeadings

HistoryHeadings::HistoryHeadings(QWidget* parent) : QWidget(parent){
    setFixedHeight(31);
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
}

void HistoryHeadings::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    QPainter painter(this);
    HistoryColumns columns = HistoryColumns::in(QRectF(0, 0, width(), 30));
    painter.fillRect(QRectF(0, 30, width(), 1), c.line);
    painter.setFont(Type::font(TextStyle::Meta));
    painter.setPen(c.ink3);
    painter.drawText(columns.query, Qt::AlignVCenter | Qt::AlignLeft, tr("Search"));
    painter.drawText(columns.kind, Qt::AlignVCenter | Qt::AlignLeft, tr("Matched as"));
    painter.drawText(columns.found, Qt::AlignVCenter | Qt::AlignRight, tr("Found"));
}
