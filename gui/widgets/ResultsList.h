#ifndef RESULTS_LIST_H
#define RESULTS_LIST_H

#include <QAbstractListModel>
#include <QStyledItemDelegate>
#include <QVariantAnimation>
#include "../service/EngineTypes.h"
#include "../theme/Motion.h"
#include "DocumentShelf.h"
#include "RowList.h"

// The found documents, in the order and selection that the page asks for
class ResultsModel : public QAbstractListModel{
    Q_OBJECT

public:
    struct Row{
        SearchItem item;
        QString snippet;
        QVector<TextMark> marks;
        DocumentPicture picture;
        bool described = false;
        bool requested = false;
    };

private:
    QVector<Row> rows;       // As the engine ranked them
    QVector<int> order;      // The rows that are shown
    double best = 1.0;

    void describe(Row& row, const ResultDetail& detail);

public:
    using QAbstractListModel::QAbstractListModel;
    void setOutcome(const SearchOutcome& outcome, const QVector<int>& newOrder);
    void setOrder(const QVector<int>& newOrder);
    void setDetails(const QVector<ResultDetail>& details);
    QVector<int> takeMissing(int firstRow, int lastRow);   // Documents whose details are still needed
    const Row& row(int index) const;
    double bestScore() const;
    int rowOfDocument(int documentId) const;               // -1 if it is not shown

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
};

class ResultsList;

class ResultsDelegate : public QStyledItemDelegate{
    Q_OBJECT

private:
    ResultsList* list;

public:
    explicit ResultsDelegate(ResultsList* parent);
    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;
};

// Only the rows on the screen are drawn and described, so thousands of results are fine
class ResultsList : public RowList{
    Q_OBJECT

private:
    ResultsModel* rows;
    QVariantAnimation arrival;

    void askForDetails();

public:
    static constexpr int ROW_HEIGHT = 124;

    explicit ResultsList(QWidget* parent = nullptr);
    void showOutcome(const SearchOutcome& outcome, const QVector<int>& order, bool animated);
    void setOrder(const QVector<int>& order);
    void setDetails(const QVector<ResultDetail>& details);
    void selectDocument(int documentId);       // The first row if it is not shown
    int currentDocument() const;               // 0 if nothing is shown
    int count() const;
    ResultsModel* resultsModel() const;

    qreal arrivalOf(int row) const;            // 0 before, 1 after the row has arrived

signals:
    void documentSelected(int documentId);     // By the user
    void documentOpened(int documentId);       // Clicked, or Enter pressed
    void detailsNeeded(const QVector<int>& documentIds);

protected:
    void paintEvent(QPaintEvent* event) override;
};

#endif
