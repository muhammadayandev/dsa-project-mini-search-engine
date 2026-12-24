#ifndef BAR_CHART_H
#define BAR_CHART_H

#include <QVariantAnimation>
#include <QVector>
#include <QWidget>

struct Bar{
    QString label;
    int value = 0;
    QString hint;     // Shown when the mouse rests on the bar
};

// Horizontal bars with their numbers. They grow one after another.
class BarChart : public QWidget{
    Q_OBJECT

private:
    int rowHeight;
    bool quietLabels;
    QVector<Bar> bars;
    QVariantAnimation growth;

    qreal growthOf(int row) const;

public:
    BarChart(const QString& name, int heightOfRow, bool quiet, QWidget* parent = nullptr);
    void setBars(const QVector<Bar>& newBars);
    void grow(int delay);              // Start again from nothing
    const QVector<Bar>& shownBars() const;

protected:
    void paintEvent(QPaintEvent* event) override;
    bool event(QEvent* event) override;
};

#endif
