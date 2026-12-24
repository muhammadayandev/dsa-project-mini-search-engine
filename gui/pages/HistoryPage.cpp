#include "HistoryPage.h"
#include "../widgets/Button.h"
#include "../widgets/HistoryList.h"
#include "../widgets/Label.h"
#include <QHBoxLayout>

HistoryPage::HistoryPage(QWidget* parent) : QWidget(parent){
    facts = new Label("", TextStyle::Meta, TextColor::Ink3);
    QVBoxLayout* titles = new QVBoxLayout();
    titles->setSpacing(2);
    titles->addWidget(new Label(tr("History"), TextStyle::Title));
    titles->addWidget(facts);
    removeLatest = new Button(tr("Remove latest"), ButtonKind::Ghost);
    clearAll = new Button(tr("Clear all"), ButtonKind::Danger);
    QHBoxLayout* header = new QHBoxLayout();
    header->setContentsMargins(4, 0, 0, 0);
    header->setSpacing(0);
    header->addLayout(titles, 1);
    header->addStrut(48);
    header->addWidget(removeLatest);
    header->addWidget(clearAll);

    headings = new HistoryHeadings();
    list = new HistoryList();

    // The first visit, or everything removed
    empty = new QWidget();
    QWidget* message = new QWidget();
    message->setFixedWidth(390);
    QVBoxLayout* texts = new QVBoxLayout();
    texts->setContentsMargins(Button::MARGIN, 0, 0, 0);
    texts->setSpacing(6);
    texts->addWidget(new Label(tr("No searches yet"), TextStyle::Head));
    Label* explanation = new Label(tr("Everything you search for is kept here so you can run it again."), TextStyle::Body, TextColor::Ink2);
    explanation->setWordWrap(true);
    texts->addWidget(explanation);
    Button* start = new Button(tr("Start searching"), ButtonKind::Primary);
    QVBoxLayout* messageRows = new QVBoxLayout(message);
    messageRows->setContentsMargins(0, 0, 0, 0);
    messageRows->setSpacing(12);
    messageRows->addLayout(texts);
    messageRows->addWidget(start, 0, Qt::AlignLeft);
    QVBoxLayout* emptyRows = new QVBoxLayout(empty);
    emptyRows->setContentsMargins(0, 96, 0, 0);
    emptyRows->addWidget(message, 0, Qt::AlignHCenter);
    emptyRows->addStretch(1);

    QVBoxLayout* table = new QVBoxLayout();
    table->setContentsMargins(4, 0, 4, 0);
    table->setSpacing(0);
    table->addWidget(headings);
    table->addWidget(list);
    table->addWidget(empty, 1);
    QVBoxLayout* rows = new QVBoxLayout(this);
    rows->setContentsMargins(36 - 4, 24, 36 - 4, 16);
    rows->setSpacing(0);
    rows->addLayout(header);
    rows->addSpacing(18);
    rows->addLayout(table);
    rows->addStretch(1);
    setHistory({}, false);

    connect(removeLatest, &QAbstractButton::clicked, this, &HistoryPage::removeLatestRequested);
    connect(clearAll, &QAbstractButton::clicked, this, &HistoryPage::clearRequested);
    connect(start, &QAbstractButton::clicked, this, &HistoryPage::startSearchingRequested);
    connect(list, &HistoryList::searchAgain, this, &HistoryPage::searchAgainRequested);
}

void HistoryPage::setHistory(const QVector<HistoryItem>& items, bool libraryIsOpen){
    const bool filled = !items.isEmpty();
    list->setItems(items);
    list->setVisible(filled);
    headings->setVisible(filled);
    removeLatest->setVisible(filled);
    clearAll->setVisible(filled);
    empty->setVisible(!filled && libraryIsOpen);
}

void HistoryPage::setFacts(const QString& text){
    facts->setText(text);
}

QString HistoryPage::factsText() const{
    return facts->text();
}

HistoryList* HistoryPage::historyList() const{
    return list;
}
