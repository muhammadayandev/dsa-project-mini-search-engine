#include "ResultsList.h"
#include "../service/DisplayText.h"
#include "../theme/Theme.h"
#include "../theme/Type.h"
#include "MarkedText.h"
#include "Painting.h"
#include <QScrollBar>
#include <QTimer>

// ------------------------------------------------------------------ ResultsModel

void ResultsModel::describe(Row& row, const ResultDetail& detail){
    row.snippet = detail.snippet;
    row.marks = detail.snippetMarks;
    row.picture = DocumentPicture::of(detail.openingText, detail.openingMarks);
    row.described = true;
}

void ResultsModel::setOutcome(const SearchOutcome& outcome, const QVector<int>& newOrder){
    beginResetModel();
    rows.clear();
    rows.reserve(outcome.items.size());
    for(const SearchItem& item : outcome.items){
        Row row;
        row.item = item;
        rows.append(row);
    }
    for(qsizetype i = 0; i < outcome.details.size() && i < rows.size(); i++){
        describe(rows[i], outcome.details[i]);
    }
    best = rows.isEmpty() ? 1.0 : qMax(0.01, rows.first().item.score);
    order = newOrder;
    endResetModel();
}

void ResultsModel::setOrder(const QVector<int>& newOrder){
    beginResetModel();
    order = newOrder;
    endResetModel();
}

void ResultsModel::setDetails(const QVector<ResultDetail>& details){
    QHash<int, const ResultDetail*> byDocument;
    for(const ResultDetail& detail : details){
        byDocument[detail.documentId] = &detail;
    }
    for(Row& row : rows){
        const ResultDetail* detail = byDocument.value(row.item.documentId);
        if(detail != nullptr){
            describe(row, *detail);
        }
    }
    if(!order.isEmpty()){
        emit dataChanged(index(0), index((int)order.size() - 1));
    }
}

QVector<int> ResultsModel::takeMissing(int firstRow, int lastRow){
    QVector<int> documents;
    for(int i = qMax(0, firstRow); i <= lastRow && i < order.size(); i++){
        Row& row = rows[order[i]];
        if(!row.described && !row.requested){
            row.requested = true;
            documents.append(row.item.documentId);
        }
    }
    return documents;
}

const ResultsModel::Row& ResultsModel::row(int index) const{
    return rows[order[index]];
}

double ResultsModel::bestScore() const{
    return best;
}

int ResultsModel::rowOfDocument(int documentId) const{
    for(int i = 0; i < order.size(); i++){
        if(rows[order[i]].item.documentId == documentId){
            return i;
        }
    }
    return -1;
}

int ResultsModel::rowCount(const QModelIndex& parent) const{
    return parent.isValid() ? 0 : (int)order.size();
}

QVariant ResultsModel::data(const QModelIndex& index, int role) const{
    if(!index.isValid() || index.row() >= order.size()){
        return QVariant();
    }
    const Row& shown = row(index.row());
    if(role == Qt::DisplayRole){
        return shown.item.title;
    }
    if(role == Qt::AccessibleTextRole){
        return tr("%1, relevance %2, %3").arg(shown.item.title, QString::number(shown.item.score, 'f', 2),
                                               DisplayText::count(shown.item.matches, tr("match"), tr("matches")));
    }
    if(role == Qt::AccessibleDescriptionRole){
        return shown.snippet;
    }
    return QVariant();
}

// --------------------------------------------------------------- ResultsDelegate

ResultsDelegate::ResultsDelegate(ResultsList* parent) : QStyledItemDelegate(parent), list(parent){
}

QSize ResultsDelegate::sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const{
    return QSize(200, ResultsList::ROW_HEIGHT);
}

void ResultsDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const{
    const Palette& c = Theme::colors();
    const ResultsModel::Row& row = list->resultsModel()->row(index.row());
    qreal arrived = list->arrivalOf(index.row());
    if(arrived <= 0.0){
        return;
    }
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setOpacity(arrived);
    painter->translate(0, (1.0 - arrived) * 10.0);

    QRectF box = QRectF(option.rect).adjusted(0, 0, 0, -2);
    bool selected = option.state & QStyle::State_Selected;
    painter->setPen(Qt::NoPen);
    painter->setBrush(selected ? c.selected : Theme::blend(QColor(0, 0, 0, 0), c.hover, list->hoverOf(index.row())));
    painter->drawRoundedRect(box, 10, 10);

    row.picture.paint(*painter, QRectF(box.left() + 16, box.top() + 17, 50, 66), 1.0, 3.0);

    // The score and a bar that compares it with the best result
    const qreal right = box.right() - 16;
    painter->setFont(Type::font(TextStyle::Head));
    painter->setPen(c.ink);
    painter->drawText(QRectF(right - 90, box.top() + 16, 90, 22), Qt::AlignVCenter | Qt::AlignRight, QString::number(row.item.score, 'f', 2));
    painter->setPen(Qt::NoPen);
    painter->setBrush(c.line2);
    painter->drawRoundedRect(QRectF(right - 52, box.top() + 44, 52, 3), 1.5, 1.5);
    painter->setBrush(c.ink);
    painter->drawRoundedRect(QRectF(right - 52, box.top() + 44, qMax(3.0, 52 * qMin(1.0, row.item.score / list->resultsModel()->bestScore())), 3), 1.5, 1.5);

    const qreal left = box.left() + 82;
    const qreal width = right - 52 - 16 - left;
    QFont title = Type::font(TextStyle::Head);
    painter->setFont(title);
    painter->setPen(c.ink);
    painter->drawText(QRectF(left, box.top() + 15, width - 20, 22), Qt::AlignVCenter | Qt::AlignLeft,
                      QFontMetricsF(title).elidedText(row.item.title, Qt::ElideRight, width - 20));
    MarkedText::paint(*painter, QRectF(left, box.top() + 40, width, 44), row.snippet, row.marks, Type::font(TextStyle::Body), c.ink2, 22, 2);

    QFont meta = Type::font(TextStyle::Meta);
    QString facts = DisplayText::count(row.item.matches, tr("match"), tr("matches")) + QStringLiteral("  \u00B7  ")
        + DisplayText::count(row.item.words, tr("word"), tr("words")) + QStringLiteral("  \u00B7  ") + row.item.fileName;
    painter->setFont(meta);
    painter->setPen(c.ink3);
    painter->drawText(QRectF(left, box.top() + 89, width, 18), Qt::AlignVCenter | Qt::AlignLeft, QFontMetricsF(meta).elidedText(facts, Qt::ElideRight, width));

    if(list->showsFocusOn(index.row())){
        Painting::outline(*painter, box.adjusted(2, 2, -2, -2), 8, c.ink, 1.75);
    }
    painter->restore();
}

// ------------------------------------------------------------------- ResultsList

ResultsList::ResultsList(QWidget* parent) : RowList(parent){
    rows = new ResultsModel(this);
    setModel(rows);
    setItemDelegate(new ResultsDelegate(this));
    setAccessibleName(tr("Results"));

    arrival.setStartValue(0.0);
    arrival.setEndValue(1.0);
    arrival.setDuration(Motion::ENTER + (Motion::STAGGER_LIMIT - 1) * Motion::STAGGER);
    connect(&arrival, &QVariantAnimation::valueChanged, this, [this]{ viewport()->update(); });

    connect(this, &RowList::rowSelected, this, [this]{ emit documentSelected(currentDocument()); });
    connect(this, &RowList::rowOpened, this, [this]{ emit documentOpened(currentDocument()); });
}

void ResultsList::showOutcome(const SearchOutcome& outcome, const QVector<int>& order, bool animated){
    forgetHover();
    rows->setOutcome(outcome, order);
    arrival.stop();
    if(animated && !Motion::isReduced()){
        verticalScrollBar()->setValue(0);
        arrival.start();
    }
}

void ResultsList::setOrder(const QVector<int>& order){
    forgetHover();
    rows->setOrder(order);
}

void ResultsList::setDetails(const QVector<ResultDetail>& details){
    rows->setDetails(details);
}

void ResultsList::selectDocument(int documentId){
    selectQuietly(qMax(0, rows->rowOfDocument(documentId)));
}

int ResultsList::currentDocument() const{
    return currentIndex().isValid() ? rows->row(currentIndex().row()).item.documentId : 0;
}

int ResultsList::count() const{
    return rows->rowCount();
}

ResultsModel* ResultsList::resultsModel() const{
    return rows;
}

qreal ResultsList::arrivalOf(int row) const{
    if(arrival.state() != QAbstractAnimation::Running){
        return 1.0;
    }
    // Rows start one after another, counted from the first one on the screen
    static const QEasingCurve curve = Motion::easing();
    int first = qMax(0, indexAt(QPoint(20, 1)).row());
    int position = qBound(0, row - first, Motion::STAGGER_LIMIT - 1);
    qreal progress = (arrival.currentTime() - position * Motion::STAGGER) / (qreal)Motion::ENTER;
    return curve.valueForProgress(qBound(0.0, progress, 1.0));
}

void ResultsList::paintEvent(QPaintEvent* event){
    RowList::paintEvent(event);
    askForDetails();
}

// Called while drawing, so the request itself waits until the drawing is done
void ResultsList::askForDetails(){
    if(rows->rowCount() == 0){
        return;
    }
    int first = qMax(0, indexAt(QPoint(20, 1)).row());
    int last = first + viewport()->height() / ROW_HEIGHT + 3;
    QVector<int> missing = rows->takeMissing(first, last);
    if(!missing.isEmpty()){
        QTimer::singleShot(0, this, [this, missing]{ emit detailsNeeded(missing); });
    }
}
