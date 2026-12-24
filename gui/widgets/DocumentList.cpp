#include "DocumentList.h"
#include "../service/DisplayText.h"
#include "../theme/Theme.h"
#include "../theme/Type.h"
#include "Painting.h"
#include <QScrollBar>

static const int CELL = 12;
static const int SCROLL_BAR = 10;    // Kept free, so numbers never sit under the scroll bar

DocumentColumns DocumentColumns::in(const QRectF& row){
    // The numbers need a fixed width; long names get whatever is left
    const qreal words = 84;
    const qreal size = 92;
    const qreal index = row.width() < 620 ? 118 : 152;
    DocumentColumns columns;
    qreal right = row.right() - SCROLL_BAR;
    columns.index = QRectF(right - index, row.top(), index - CELL, row.height());
    columns.size = QRectF(columns.index.left() - size, row.top(), size - 28, row.height());
    columns.words = QRectF(columns.size.left() - words, row.top(), words - CELL, row.height());
    columns.name = QRectF(row.left() + CELL, row.top(), columns.words.left() - row.left() - 2 * CELL, row.height());
    return columns;
}

// ----------------------------------------------------------------- DocumentModel

void DocumentModel::setDocuments(const QVector<DocumentSummary>& documents){
    beginResetModel();
    rows.clear();
    rows.reserve(documents.size());
    for(const DocumentSummary& document : documents){
        Row row;
        row.document = document;
        rows.append(row);
    }
    endResetModel();
}

void DocumentModel::setIndexed(int done){
    if(done != indexed){
        indexed = done;
        if(!rows.isEmpty()){
            emit dataChanged(index(0), index((int)rows.size() - 1));
        }
    }
}

const DocumentModel::Row& DocumentModel::row(int index) const{
    Row& wanted = rows[index];
    if(!wanted.drawn){
        const QString& text = wanted.document.openingText;
        wanted.picture = DocumentPicture::of(text);
        wanted.scanned = DocumentPicture::of(text, {{0, text.size()}});
        wanted.drawn = true;
    }
    return wanted;
}

int DocumentModel::rowOfDocument(int documentId) const{
    for(int i = 0; i < rows.size(); i++){
        if(rows[i].document.id == documentId){
            return i;
        }
    }
    return -1;
}

bool DocumentModel::isBeingRead(int row) const{
    return row == indexed;
}

QString DocumentModel::stateOf(int row) const{
    if(indexed < 0 || row < indexed){
        return tr("Up to date");
    }
    return row == indexed ? tr("Reading words") : tr("Waiting");
}

int DocumentModel::rowCount(const QModelIndex& parent) const{
    return parent.isValid() ? 0 : (int)rows.size();
}

QVariant DocumentModel::data(const QModelIndex& index, int role) const{
    if(!index.isValid() || index.row() >= rows.size()){
        return QVariant();
    }
    const DocumentSummary& document = rows[index.row()].document;
    switch(role){
        case Qt::DisplayRole:
            return document.title;
        case Qt::ToolTipRole:
            return document.fileName;
        case Qt::AccessibleTextRole:
            return document.title + ", " + DisplayText::count(document.words, tr("word"), tr("words")) + ", "
                + DisplayText::fileSize(document.bytes) + ", " + stateOf(index.row());
        default:
            return QVariant();
    }
}

// ------------------------------------------------------------------ DocumentList

DocumentList::Delegate::Delegate(DocumentList* parent) : QStyledItemDelegate(parent), list(parent){
}

QSize DocumentList::Delegate::sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const{
    return QSize(200, ROW_HEIGHT);
}

void DocumentList::Delegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const{
    const Palette& c = Theme::colors();
    const DocumentModel::Row& row = list->documentModel()->row(index.row());
    const bool selected = option.state & QStyle::State_Selected;
    const bool reading = list->documentModel()->isBeingRead(index.row());
    const qreal arrived = list->arrivalOf(index.row());
    const QRectF box(option.rect);
    // Measured from the whole list, so a scroll bar does not move the columns
    const DocumentColumns columns = DocumentColumns::in(QRectF(box.left(), box.top(), list->width(), box.height()));

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->fillRect(box, selected ? c.selected : Theme::blend(QColor(0, 0, 0, 0), c.hover, list->hoverOf(index.row())));
    painter->fillRect(QRectF(box.left(), box.bottom() - 1, box.width(), 1), c.line);
    painter->setOpacity(arrived);
    painter->translate(0, (1.0 - arrived) * 10.0);

    (reading ? row.scanned : row.picture).paint(*painter, QRectF(columns.name.left(), box.top() + 9, 34, 45), 1.0, 3.0);

    const qreal left = columns.name.left() + 34 + 15;
    const qreal width = columns.name.right() - left;
    QFont title = Type::font(14, QFont::Medium, -0.006);
    QFont meta = Type::font(TextStyle::Meta);
    painter->setFont(title);
    painter->setPen(c.ink);
    painter->drawText(QRectF(left, box.top() + 11, width, 22), Qt::AlignVCenter | Qt::AlignLeft,
                      QFontMetricsF(title).elidedText(row.document.title, Qt::ElideRight, width));
    painter->setFont(meta);
    painter->setPen(selected ? c.ink2 : c.ink3);
    painter->drawText(QRectF(left, box.top() + 33, width, 18), Qt::AlignVCenter | Qt::AlignLeft,
                      QFontMetricsF(meta).elidedText(row.document.fileName, Qt::ElideMiddle, width));
    painter->drawText(columns.index, Qt::AlignVCenter | Qt::AlignLeft, list->documentModel()->stateOf(index.row()));

    painter->setFont(Type::font(TextStyle::Body));
    painter->setPen(c.ink);
    painter->drawText(columns.words, Qt::AlignVCenter | Qt::AlignRight, QLocale(QLocale::English).toString(row.document.words));
    painter->setPen(c.ink2);
    painter->drawText(columns.size, Qt::AlignVCenter | Qt::AlignRight, DisplayText::fileSize(row.document.bytes));

    if(list->showsFocusOn(index.row())){
        Painting::outline(*painter, box.adjusted(2, 2, -2, -3), 5, c.ink, 1.75);
    }
    painter->restore();
}

DocumentList::DocumentList(QWidget* parent) : RowList(parent), arrival(this, 1.0, [this]{ viewport()->update(); }){
    rows = new DocumentModel(this);
    setModel(rows);
    setItemDelegate(new Delegate(this));
    setAccessibleName(tr("Documents"));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Maximum);
}

void DocumentList::setDocuments(const QVector<DocumentSummary>& documents, int newOnes){
    const int position = verticalScrollBar()->value();
    forgetHover();
    rows->setDocuments(documents);
    updateGeometry();
    verticalScrollBar()->setValue(position);
    firstNewRow = -1;
    if(newOnes > 0){
        firstNewRow = (int)documents.size() - newOnes;
        arrival.jumpTo(0.0);
        arrival.animateTo(1.0, Motion::ENTER, 1);
        scrollTo(rows->index(firstNewRow), QAbstractItemView::PositionAtCenter);
    }
}

void DocumentList::setIndexed(int done){
    rows->setIndexed(done);
}

void DocumentList::selectDocument(int documentId){
    int row = documentId == 0 ? -1 : rows->rowOfDocument(documentId);
    selectQuietly(row);
    if(row >= 0){
        scrollTo(rows->index(row));
    }
}

int DocumentList::documentAt(int row) const{
    return row >= 0 && row < rows->rowCount() ? rows->row(row).document.id : 0;
}

DocumentModel* DocumentList::documentModel() const{
    return rows;
}

qreal DocumentList::arrivalOf(int row) const{
    return firstNewRow >= 0 && row >= firstNewRow ? arrival.value() : 1.0;
}

QSize DocumentList::sizeHint() const{
    return QSize(400, qBound(ROW_HEIGHT, rows->rowCount() * ROW_HEIGHT, 1000000));
}

QSize DocumentList::minimumSizeHint() const{
    return QSize(200, ROW_HEIGHT);
}

// -------------------------------------------------------------- DocumentHeadings

DocumentHeadings::DocumentHeadings(QWidget* parent) : QWidget(parent){
    setFixedHeight(31);
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
}

void DocumentHeadings::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    QPainter painter(this);
    DocumentColumns columns = DocumentColumns::in(QRectF(0, 0, width(), 30));
    painter.fillRect(QRectF(0, 30, width(), 1), c.line);
    painter.setFont(Type::font(TextStyle::Meta));
    painter.setPen(c.ink3);
    painter.drawText(columns.name, Qt::AlignVCenter | Qt::AlignLeft, tr("Name"));
    painter.drawText(columns.words, Qt::AlignVCenter | Qt::AlignRight, tr("Words"));
    painter.drawText(columns.size, Qt::AlignVCenter | Qt::AlignRight, tr("Size"));
    painter.drawText(columns.index, Qt::AlignVCenter | Qt::AlignLeft, tr("Index"));
}
