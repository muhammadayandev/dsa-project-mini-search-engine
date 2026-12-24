#ifndef STATISTICS_PAGE_H
#define STATISTICS_PAGE_H

#include "../service/EngineTypes.h"
#include "SectionPage.h"

class BarChart;
class QBoxLayout;
class Switch;

// Numbers about the library, all from the engine
class StatisticsPage : public SectionPage{
    Q_OBJECT

private:
    class Total;

    Statistics statistics;
    QWidget* filled;
    QVector<Total*> totals;
    QBoxLayout* columns;
    BarChart* words;
    Switch* hideShort;
    BarChart* spread;
    Label* searchTime;
    Label* indexTime;

    void showWords();

public:
    explicit StatisticsPage(QWidget* parent = nullptr);
    void setLibrary(const LibrarySnapshot& library, bool open);
    void setSearchCount(int searches);
    void setStatistics(const Statistics& newStatistics);
    void setSearchTime(double milliseconds);
    void setIndexTime(double milliseconds);
    void growBars(int delay);

    BarChart* wordChart() const;
    BarChart* spreadChart() const;
    Switch* shortWordSwitch() const;
    QString searchTimeText() const;
    QString indexTimeText() const;

    // With many documents, neighbouring counts share a bar: 1, 2, 3-4, 5-8 and so on
    static QVector<QPair<QString, int>> spreadRows(const QVector<int>& spread);

protected:
    void resizeEvent(QResizeEvent* event) override;
};

#endif
