#include "ResultsPage.h"
#include "../service/DisplayText.h"
#include "../theme/Theme.h"
#include "../widgets/Button.h"
#include "../widgets/ChoiceButton.h"
#include "../widgets/DocumentShelf.h"
#include "../widgets/Label.h"
#include "../widgets/PageStack.h"
#include "../widgets/PreviewPane.h"
#include "../widgets/ResultsList.h"
#include "../widgets/SearchField.h"
#include "../widgets/SegmentedControl.h"
#include "../widgets/TextField.h"
#include <QPainter>
#include <QVBoxLayout>
#include <algorithm>

namespace{

const int MINIMUM_MATCHES[] = {1, 2, 5};

// A quiet box behind a short explanation
class NoteBox : public QWidget{
public:
    explicit NoteBox(const QString& text){
        Label* label = new Label(text, TextStyle::Meta, TextColor::Ink2);
        label->setWordWrap(true);
        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->setContentsMargins(12, 10, 12, 10);
        layout->addWidget(label);
    }
protected:
    void paintEvent(QPaintEvent*) override{
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(Theme::colors().hover);
        painter.drawRoundedRect(rect(), 8, 8);
    }
};

// The picture above "Nothing matches": a page on which nothing is lit
class EmptyPicture : public QWidget{
private:
    DocumentPicture picture;
public:
    EmptyPicture(){
        setFixedSize(70, 92);
        QString text;
        for(int length : {5, 11, 8, 6, 9, 3, 7, 12, 4, 8, 6, 10, 5, 9, 7, 3, 8, 11, 6, 4, 9, 7, 10, 5, 8, 6, 12, 4, 7, 9, 5, 8}){
            text += QString(length, 'x') + (length == 4 ? "\n" : " ");
        }
        picture = DocumentPicture::of(text);
        connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
    }
protected:
    void paintEvent(QPaintEvent*) override{
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        picture.paint(painter, QRectF(4, 4, 62, 82));
    }
};

QString nameOf(SearchMode mode, bool singleWord){
    if(singleWord){
        return ResultsPage::tr("one word");
    }
    switch(mode){
        case SearchMode::AllWords: return ResultsPage::tr("all words");
        case SearchMode::AnyWord:  return ResultsPage::tr("any word");
        default:                   return ResultsPage::tr("exact phrase");
    }
}

QString labelOf(const SearchOutcome& outcome){
    if(outcome.singleWord){
        return outcome.terms.first();
    }
    switch(outcome.readAs){
        case SearchMode::AllWords: return outcome.terms.join(" AND ");
        case SearchMode::AnyWord:  return outcome.terms.join(" OR ");
        default:                   return "\"" + outcome.terms.join(" ") + "\"";
    }
}

}

ResultsPage::ResultsPage(QWidget* parent) : QWidget(parent){
    // Search field and match modes
    field = new SearchField(SearchFieldSize::Compact);
    field->setSuggestionArea(this);
    modes = new SegmentedControl(tr("How to match"), {tr("Smart"), tr("All words"), tr("Any word"), tr("Phrase")}, 0);
    QHBoxLayout* top = new QHBoxLayout();
    top->setContentsMargins(16 - SearchField::MARGIN, 12 - SearchField::MARGIN, 16, 12 - SearchField::MARGIN);
    top->setSpacing(0);
    top->addWidget(field, 1);
    top->addWidget(modes);

    body = new QWidget();
    QVBoxLayout* rows = new QVBoxLayout(this);
    rows->setContentsMargins(0, 0, 0, 0);
    rows->setSpacing(0);
    rows->addLayout(top);
    rows->addSpacing(1);
    rows->addWidget(body, 1);

    // Count, sorting and filters
    column = new QWidget(body);
    countLabel = new Label("", TextStyle::Label);
    readAsLabel = new Label("", TextStyle::Meta, TextColor::Ink3);
    readAsLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    sorting = new ChoiceButton(tr("Sort by"), {tr("Most relevant"), tr("Most matches"), tr("Longest"), tr("Name")}, false);
    filterButton = new Button(tr("Filter"), ButtonKind::Ghost);
    filterButton->setIconShape(Icon::Filter);
    filterButton->setCheckable(true);
    QHBoxLayout* head = new QHBoxLayout();
    head->setContentsMargins(28, 0, 12, 0);
    head->addStrut(34 + 2 * Button::MARGIN);   // The same height with and without the buttons
    head->setSpacing(0);
    head->addWidget(countLabel);
    head->addSpacing(5);
    head->addWidget(readAsLabel, 1);
    head->addWidget(sorting);
    head->addWidget(filterButton);

    mixedNote = new NoteBox(tr("AND and OR can't be combined in one search, so this looked for documents with all the words."));
    QHBoxLayout* noteRow = new QHBoxLayout();
    noteRow->setContentsMargins(16, 0, 16, 0);
    noteRow->addWidget(mixedNote);

    filters = new QWidget();
    nameFilter = new TextField(tr("Name contains"));
    matchFilter = new ChoiceButton(tr("Minimum matches"), {tr("Any number of matches"), tr("2 or more matches"), tr("5 or more matches")}, true);
    QHBoxLayout* filterRow = new QHBoxLayout(filters);
    filterRow->setContentsMargins(28 - TextField::MARGIN, 0, 28 - ChoiceButton::MARGIN, 6);
    filterRow->setSpacing(0);
    filterRow->addWidget(nameFilter, 1);
    filterRow->addWidget(matchFilter);
    filters->hide();

    list = new ResultsList();
    listArea = new QWidget();
    QHBoxLayout* listRow = new QHBoxLayout(listArea);
    listRow->setContentsMargins(12, 0, 2, 0);
    listRow->addWidget(list);

    // Shown instead of the list when there is nothing to list
    empty = new QWidget();
    emptyTitle = new Label("", TextStyle::Head);
    emptyTitle->setWordWrap(true);
    emptyText = new Label("", TextStyle::Body, TextColor::Ink2);
    emptyText->setWordWrap(true);
    allWordsButton = new Button(tr("Match all words instead"), ButtonKind::Primary);
    Button* newSearch = new Button(tr("New search"), ButtonKind::Secondary);
    QHBoxLayout* emptyButtons = new QHBoxLayout();
    emptyButtons->setContentsMargins(0, 10, 0, 0);
    emptyButtons->setSpacing(0);
    emptyButtons->addWidget(allWordsButton);
    emptyButtons->addWidget(newSearch);
    emptyButtons->addStretch(1);
    QWidget* message = new QWidget();
    message->setFixedWidth(390);
    QVBoxLayout* messageRows = new QVBoxLayout(message);
    messageRows->setContentsMargins(0, 0, 0, 0);
    messageRows->setSpacing(6);
    QHBoxLayout* pictureRow = new QHBoxLayout();
    pictureRow->setContentsMargins(0, 0, 0, 8);
    pictureRow->addWidget(new EmptyPicture());
    pictureRow->addStretch(1);
    messageRows->addLayout(pictureRow);
    QVBoxLayout* messageTexts = new QVBoxLayout();
    messageTexts->setContentsMargins(Button::MARGIN, 0, 0, 0);   // In line with the buttons below
    messageTexts->setSpacing(6);
    messageTexts->addWidget(emptyTitle);
    messageTexts->addWidget(emptyText);
    messageRows->addLayout(messageTexts);
    messageRows->addLayout(emptyButtons);
    QVBoxLayout* emptyRows = new QVBoxLayout(empty);
    emptyRows->setContentsMargins(0, 72, 0, 0);
    emptyRows->addWidget(message, 0, Qt::AlignHCenter);
    emptyRows->addStretch(1);
    empty->hide();

    QVBoxLayout* columnRows = new QVBoxLayout(column);
    columnRows->setContentsMargins(0, 4, 0, 0);
    columnRows->setSpacing(0);
    columnRows->addLayout(head);
    columnRows->addLayout(noteRow);
    columnRows->addWidget(filters);
    columnRows->addSpacing(2);
    columnRows->addWidget(listArea, 1);
    columnRows->addWidget(empty, 1);

    preview = new PreviewPane(body);
    preview->hide();
    emptyFade = new FadingPicture(column);

    connect(field, &SearchField::submitted, this, [this](const QString& text){ emit searchRequested(text, chosenMode()); });
    connect(field, &SearchField::cleared, this, &ResultsPage::newSearchRequested);
    connect(field, &SearchField::movedDown, this, [this]{
        if(list->count() > 0){
            list->setFocus(Qt::TabFocusReason);
        }
    });
    connect(modes, &SegmentedControl::selected, this, [this]{
        if(!changingMode){
            QString text = field->text().trimmed();
            emit searchRequested(text.isEmpty() ? outcome.query : text, chosenMode());
        }
    });
    connect(sorting, &ChoiceButton::chosen, this, &ResultsPage::applyArrangement);
    connect(nameFilter, &QLineEdit::textChanged, this, &ResultsPage::applyArrangement);
    connect(matchFilter, &ChoiceButton::chosen, this, &ResultsPage::applyArrangement);
    connect(filterButton, &QAbstractButton::toggled, this, [this](bool open){
        filters->setVisible(open);
        if(open){
            nameFilter->setFocus(Qt::OtherFocusReason);
        }
        else{
            // A filter that can't be seen must not hide results
            nameFilter->clear();
            matchFilter->choose(0);
        }
    });
    connect(list, &ResultsList::documentSelected, this, &ResultsPage::wantPreview);
    connect(list, &ResultsList::documentOpened, this, [this]{
        previewOpened = true;
        placeParts();
        if(width() < WIDE){
            preview->textView()->setFocus(Qt::OtherFocusReason);
        }
    });
    connect(list, &ResultsList::detailsNeeded, this, &ResultsPage::detailsNeeded);
    connect(allWordsButton, &QAbstractButton::clicked, this, [this]{ emit searchRequested(outcome.terms.join(" AND "), SearchMode::Smart); });
    connect(newSearch, &QAbstractButton::clicked, this, &ResultsPage::newSearchRequested);
    connect(preview, &PreviewPane::openRequested, this, &ResultsPage::openRequested);
    connect(preview, &PreviewPane::folderRequested, this, &ResultsPage::folderRequested);
    connect(preview, &PreviewPane::closeRequested, this, [this]{
        previewOpened = false;
        placeParts();
        list->setFocus(Qt::OtherFocusReason);
    });
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
}

// Which results to show, and in what order. Equal ones stay in the engine's order.
QVector<int> ResultsPage::arrange() const{
    const QVector<SearchItem>& items = outcome.items;
    const QString name = nameFilter->text().trimmed();
    const int minimum = MINIMUM_MATCHES[matchFilter->selectedIndex()];
    QVector<int> order;
    for(int i = 0; i < items.size(); i++){
        bool nameFits = name.isEmpty() || items[i].title.contains(name, Qt::CaseInsensitive) || items[i].fileName.contains(name, Qt::CaseInsensitive);
        if(nameFits && items[i].matches >= minimum){
            order.append(i);
        }
    }
    auto sortBy = [&](auto comesFirst){
        std::stable_sort(order.begin(), order.end(), [&](int a, int b){ return comesFirst(items[a], items[b]); });
    };
    switch((Sorting)sorting->selectedIndex()){
        case Sorting::Relevance:
            break;   // The engine has already ranked them
        case Sorting::Matches:
            sortBy([](const SearchItem& a, const SearchItem& b){ return a.matches > b.matches; });
            break;
        case Sorting::Length:
            sortBy([](const SearchItem& a, const SearchItem& b){ return a.words > b.words; });
            break;
        case Sorting::Name:
            sortBy([](const SearchItem& a, const SearchItem& b){ return a.title.localeAwareCompare(b.title) < 0; });
            break;
    }
    return order;
}

void ResultsPage::showOutcome(const SearchOutcome& newOutcome){
    const int selected = newOutcome.refreshed ? list->currentDocument() : 0;
    const bool wasEmpty = empty->isVisible();
    outcome = newOutcome;
    hasOutcome = true;
    if(!newOutcome.refreshed){
        previewOpened = false;
        field->setText(outcome.query);
        changingMode = true;
        modes->setSelectedIndex((int)outcome.mode);
        changingMode = false;
    }
    list->showOutcome(outcome, arrange(), !newOutcome.refreshed);
    updateTexts();
    if(list->count() > 0){
        list->selectDocument(selected);
        if(list->currentDocument() == outcome.preview.documentId){
            preview->showPreview(outcome.preview, !newOutcome.refreshed);
        }
        else{
            emit previewNeeded(list->currentDocument());
        }
    }
    else if(!wasEmpty && isVisible() && !Motion::isReduced()){
        column->layout()->activate();
        emptyFade->setGeometry(empty->geometry());
        emptyFade->arrive(empty->grab(), Motion::ENTER);
    }
}

void ResultsPage::applyArrangement(){
    const int selected = list->currentDocument();
    list->setOrder(arrange());
    updateTexts();
    if(list->count() > 0){
        list->selectDocument(selected);
        if(list->currentDocument() != preview->preview().documentId){
            emit previewNeeded(list->currentDocument());
        }
    }
}

void ResultsPage::updateTexts(){
    const int shown = list->count();
    const int found = (int)outcome.items.size();
    countLabel->setText(shown == found ? DisplayText::count(found, tr("document"), tr("documents"))
        : tr("%1 of %2").arg(shown).arg(DisplayText::count(found, tr("document"), tr("documents"))));
    countLabel->updateGeometry();
    readAsLabel->setText(outcome.mode == SearchMode::Smart ? tr("matched as %1").arg(nameOf(outcome.readAs, outcome.singleWord)) : QString());
    mixedNote->setVisible(outcome.mixesAndWithOr);

    const bool nothingFound = found == 0;
    const bool phrase = !outcome.singleWord && outcome.readAs == SearchMode::Phrase;
    allWordsButton->setVisible(nothingFound && phrase && offersAllWords);
    if(nothingFound && !outcome.terms.isEmpty()){
        emptyTitle->setText(tr("Nothing matches %1").arg(labelOf(outcome)));
        emptyText->setText(phrase && offersAllWords ? tr("These words never appear side by side. Documents that contain all of them may still help.")
            : phrase ? tr("These words never appear side by side in this order.")
            : !outcome.singleWord && outcome.readAs == SearchMode::AllWords ? tr("No document contains all of these words. Try fewer words, or any of them.")
            : tr("No document in your library contains this. Check the spelling or try a shorter word."));
    }
    else{
        emptyTitle->setText(tr("Nothing passes these filters"));
        emptyText->setText(tr("Loosen the filters to see the %1 found.").arg(DisplayText::count(found, tr("document"), tr("documents"))));
    }
    listArea->setVisible(shown > 0);
    sorting->setVisible(found > 0);
    filterButton->setVisible(found > 0);
    filters->setVisible(found > 0 && filterButton->isChecked());
    empty->setVisible(shown == 0);
    emptyFade->hide();
    placeParts();
}

void ResultsPage::wantPreview(int documentId){
    if(documentId != preview->preview().documentId){
        emit previewNeeded(documentId);
    }
}

void ResultsPage::showDetails(quint64 searchId, const QVector<ResultDetail>& details){
    if(hasOutcome && searchId == outcome.requestId){
        list->setDetails(details);
    }
}

void ResultsPage::showPreview(const DocumentPreview& document){
    if(document.documentId != 0 && document.documentId == list->currentDocument()){
        preview->showPreview(document, true);
    }
}

void ResultsPage::setOffersAllWords(bool offer){
    offersAllWords = offer;
    updateTexts();
}

void ResultsPage::clear(){
    outcome = SearchOutcome();
    hasOutcome = false;
    list->showOutcome(outcome, {}, false);
    field->setText(QString());
    preview->hide();
}

bool ResultsPage::isInUse() const{
    return hasOutcome;
}

const SearchOutcome& ResultsPage::currentOutcome() const{
    return outcome;
}

SearchMode ResultsPage::chosenMode() const{
    return (SearchMode)modes->selectedIndex();
}

SearchField* ResultsPage::searchField() const{
    return field;
}

ResultsList* ResultsPage::resultsList() const{
    return list;
}

PreviewPane* ResultsPage::previewPane() const{
    return preview;
}

QString ResultsPage::countText() const{
    return countLabel->text();
}

QString ResultsPage::readAsText() const{
    return readAsLabel->text();
}

// Beside the results if there is room, otherwise above them once a result is chosen
void ResultsPage::placeParts(){
    const bool wide = width() >= WIDE;
    const bool available = hasOutcome && list->count() > 0;
    column->setGeometry(0, 0, body->width() - (wide && available ? PreviewPane::WIDTH : 0), body->height());
    preview->setFloating(!wide);
    preview->setGeometry(body->width() - PreviewPane::WIDTH, 0, PreviewPane::WIDTH, body->height());
    preview->setVisible(available && (wide || previewOpened));
    preview->raise();
}

void ResultsPage::resizeEvent(QResizeEvent* event){
    QWidget::resizeEvent(event);
    layout()->activate();
    placeParts();
    emptyFade->hide();
}

void ResultsPage::paintEvent(QPaintEvent*){
    QPainter painter(this);
    painter.fillRect(QRectF(0, body->y() - 1, width(), 1), Theme::colors().line);
}
