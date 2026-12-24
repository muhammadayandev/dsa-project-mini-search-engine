#ifndef HISTORY_LIST_H
#define HISTORY_LIST_H

#include <QAbstractListModel>
#include <QStyledItemDelegate>
#include "../service/EngineTypes.h"
#include "RowList.h"

struct HistoryColumns{
    QRectF query;
    QRectF kind;
    QRectF found;
    QRectF again;

    static HistoryColumns in(const QRectF& row);
};

class HistoryModel : public QAbstractListModel{
    Q_OBJECT

private:
    QVector<HistoryItem> items;

public:
    using QAbstractListModel::QAbstractListModel;
    void setItems(const QVector<HistoryItem>& newItems);
    const HistoryItem& item(int row) const;
    static QString nameOf(const QString& type);   // "BOOLEAN_AND" -> "All words"

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
};

// Every saved search. "Search again" appears on the row under the mouse or the keyboard;
// only that button and Enter run a search, so a stray click changes nothing.
class HistoryList : public RowList{
    Q_OBJECT

private:
    class Delegate : public QStyledItemDelegate{
    private:
        HistoryList* list;
    public:
        explicit Delegate(HistoryList* parent);
        void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
        QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    };

    HistoryModel* rows;
    bool overAgain = false;

public:
    static constexpr int ROW_HEIGHT = 41;

    explicit HistoryList(QWidget* parent = nullptr);
    void setItems(const QVector<HistoryItem>& items);
    HistoryModel* historyModel() const;
    QRect againArea(int row) const;     // In the coordinates of the viewport

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void searchAgain(const QString& query);

protected:
    bool opensAt(int row, const QPoint& point) const override;
    void mouseMoveEvent(QMouseEvent* event) override;
};

class HistoryHeadings : public QWidget{
    Q_OBJECT

public:
    explicit HistoryHeadings(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
};

#endif
