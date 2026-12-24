#ifndef ROW_LIST_H
#define ROW_LIST_H

#include <QListView>
#include "../theme/Motion.h"

// What the lists of results and documents have in common: soft hover, a focus ring for
// the keyboard, smooth scrolling, and rows that are opened by a click or Enter.
class RowList : public QListView{
    Q_OBJECT

private:
    AnimatedValue hoverIn;
    AnimatedValue hoverOut;
    int hoveredRow = -1;
    int leftRow = -1;
    QPoint clickedAt;
    bool keyboardFocus = false;
    bool quiet = false;          // The selection is being set by the program

    void setHoveredRow(int row);

protected:
    void forgetHover();          // The rows are about to change
    void selectQuietly(int row); // Without rowSelected()
    virtual bool opensAt(int row, const QPoint& point) const;   // Whether a click there opens the row

public:
    explicit RowList(QWidget* parent = nullptr);
    qreal hoverOf(int row) const;
    bool showsFocusOn(int row) const;

signals:
    void rowSelected(int row);   // By the user
    void rowOpened(int row);     // Clicked, or Enter pressed

protected:
    void currentChanged(const QModelIndex& current, const QModelIndex& previous) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
};

#endif
