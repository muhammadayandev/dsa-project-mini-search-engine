#ifndef HISTORY_PAGE_H
#define HISTORY_PAGE_H

#include <QWidget>
#include "../service/EngineTypes.h"

class Button;
class HistoryHeadings;
class HistoryList;
class Label;

// Every saved search, newest first
class HistoryPage : public QWidget{
    Q_OBJECT

private:
    Label* facts;
    Button* removeLatest;
    Button* clearAll;
    HistoryHeadings* headings;
    HistoryList* list;
    QWidget* empty;

public:
    explicit HistoryPage(QWidget* parent = nullptr);
    void setHistory(const QVector<HistoryItem>& items, bool libraryIsOpen);
    void setFacts(const QString& text);
    QString factsText() const;
    HistoryList* historyList() const;

signals:
    void searchAgainRequested(const QString& query);
    void removeLatestRequested();
    void clearRequested();
    void startSearchingRequested();
};

#endif
