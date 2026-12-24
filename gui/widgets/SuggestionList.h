#ifndef SUGGESTION_LIST_H
#define SUGGESTION_LIST_H

#include <QVector>
#include <QWidget>
#include "../service/EngineTypes.h"
#include "../theme/Motion.h"

// Words from the index, shown below the search field. The field keeps the keyboard and
// passes the arrow keys on, so typing never stops.
class SuggestionList : public QWidget{
    Q_OBJECT

private:
    static constexpr int MARGIN = 22;    // Room for the shadow
    static constexpr int PADDING = 6;
    static constexpr int ROW = 36;

    QVector<WordSuggestion> words;
    int typedLength = 0;
    int current = -1;
    AnimatedValue shown;

    QRectF rowArea(int row) const;
    int rowAt(const QPointF& point) const;
    void setCurrent(int row);

public:
    explicit SuggestionList(QWidget* parent = nullptr);
    void open(const QVector<WordSuggestion>& suggestions, int typed, const QPoint& corner, int width);
    void close();
    bool isOpen() const;
    void move(int step);
    void clearCurrent();
    QString currentWord() const;     // Empty if none is highlighted
    int count() const;
    QPoint rowCentre(int row) const;

signals:
    void chosen(const QString& word);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
};

#endif
