#ifndef DOCUMENT_LIST_H
#define DOCUMENT_LIST_H

#include <QAbstractListModel>
#include <QStyledItemDelegate>
#include "../service/EngineTypes.h"
#include "DocumentShelf.h"
#include "RowList.h"

// The table columns, shared by the headings and the rows
struct DocumentColumns{
    QRectF name;
    QRectF words;
    QRectF size;
    QRectF index;

    static DocumentColumns in(const QRectF& row);
};

class DocumentModel : public QAbstractListModel{
    Q_OBJECT

public:
    struct Row{
        DocumentSummary document;
        DocumentPicture picture;
        DocumentPicture scanned;    // All words lit, while the index is reading them
        bool drawn = false;
    };

private:
    mutable QVector<Row> rows;      // Pictures are made when a row is first shown
    int indexed = -1;               // While indexing: how many documents are done

public:
    using QAbstractListModel::QAbstractListModel;
    void setDocuments(const QVector<DocumentSummary>& documents);
    void setIndexed(int done);      // -1 when no indexing is going on
    const Row& row(int index) const;
    int rowOfDocument(int documentId) const;
    QString stateOf(int row) const;
    bool isBeingRead(int row) const;

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
};

// Every document of the library. Only the rows on the screen are drawn.
class DocumentList : public RowList{
    Q_OBJECT

private:
    class Delegate : public QStyledItemDelegate{
    private:
        DocumentList* list;
    public:
        explicit Delegate(DocumentList* parent);
        void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
        QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    };

    DocumentModel* rows;
    AnimatedValue arrival;          // Of documents that have just been added
    int firstNewRow = -1;

public:
    static constexpr int ROW_HEIGHT = 64;

    explicit DocumentList(QWidget* parent = nullptr);
    void setDocuments(const QVector<DocumentSummary>& documents, int newOnes);
    void setIndexed(int done);
    void selectDocument(int documentId);     // 0 for none
    int documentAt(int row) const;
    DocumentModel* documentModel() const;
    qreal arrivalOf(int row) const;

    // As tall as its rows if there is room, so that what follows stays close
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
};

class DocumentHeadings : public QWidget{
    Q_OBJECT

public:
    explicit DocumentHeadings(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
};

#endif
