#include "HomePage.h"
#include "../theme/Theme.h"
#include "../widgets/DocumentShelf.h"
#include "../widgets/Label.h"
#include "../widgets/Painting.h"
#include "../widgets/QueryText.h"
#include "../widgets/SearchField.h"

ExampleRow::ExampleRow(const QString& query, const QString& explanation, QWidget* parent)
    : ClickableWidget(parent), hint(explanation){
    setText(query);
    setAccessibleName(query);
    setAccessibleDescription(explanation);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

QSize ExampleRow::sizeHint() const{
    return QSize(300, 36);
}

void ExampleRow::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::blend(QColor(0, 0, 0, 0), c.selected, hoverAmount.value()));
    painter.drawRoundedRect(rect(), 7, 7);

    QueryText::paint(painter, QRectF(13, 0, width() - 130, height()), text());
    painter.setFont(Type::font(TextStyle::Meta));
    painter.setPen(c.ink3);
    painter.drawText(QRectF(0, 0, width() - 13, height()), Qt::AlignVCenter | Qt::AlignRight, hint);
    if(keyboardFocus){
        Painting::outline(painter, QRectF(rect()).adjusted(1.5, 1.5, -1.5, -1.5), 5.5, c.ink, 1.75);
    }
}

static QWidget* centred(QWidget* widget, int maximumWidth){
    QWidget* row = new QWidget();
    QHBoxLayout* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    widget->setMaximumWidth(maximumWidth);
    layout->addStretch(1);
    layout->addWidget(widget, 1000);
    layout->addStretch(1);
    return row;
}

HomePage::HomePage(QWidget* parent) : ScrollPage(parent){
    column->setContentsMargins(28, 70, 28, 28);

    QWidget* top = new QWidget();
    QVBoxLayout* topLayout = new QVBoxLayout(top);
    topLayout->setContentsMargins(0, 0, 0, 0);
    topLayout->setSpacing(0);

    Label* heading = new Label(tr("Search your library"), TextStyle::Title);
    QHBoxLayout* headingRow = new QHBoxLayout();
    headingRow->setContentsMargins(SearchField::MARGIN + 2, 0, SearchField::MARGIN, 0);
    headingRow->addWidget(heading);
    topLayout->addLayout(headingRow);
    topLayout->addSpacing(18 - SearchField::MARGIN);

    field = new SearchField();
    topLayout->addWidget(field);

    examples = new QWidget();
    QVBoxLayout* examplesLayout = new QVBoxLayout(examples);
    examplesLayout->setContentsMargins(SearchField::MARGIN + 4, 0, SearchField::MARGIN + 4, 0);
    examplesLayout->setSpacing(0);
    const QList<QPair<QString, QString>> samples = {
        {"hash", tr("One word")},
        {"hash AND table", tr("All words")},
        {"stack OR queue", tr("Any word")},
        {"\"inverted index\"", tr("Exact phrase")}
    };
    for(const auto& sample : samples){
        ExampleRow* row = new ExampleRow(sample.first, sample.second);
        connect(row, &QAbstractButton::clicked, this, [this, row]{
            field->setText(row->text());
            emit searchRequested(row->text());
        });
        examplesLayout->addWidget(row);
    }
    topLayout->addWidget(examples);
    column->addWidget(centred(top, 672 + 2 * SearchField::MARGIN));
    column->addSpacing(38);

    shelf = new DocumentShelf();
    shelf->hide();
    column->addWidget(shelf);

    problem = new QWidget();
    QVBoxLayout* problemLayout = new QVBoxLayout(problem);
    problemLayout->setContentsMargins(SearchField::MARGIN + 2, 0, SearchField::MARGIN, 0);
    problemLayout->setSpacing(0);
    problemTitle = new Label("", TextStyle::Head);
    problemText = new Label("", TextStyle::Body, TextColor::Ink2);
    problemText->setWordWrap(true);
    Button* choose = new Button(tr("Choose data folder"), ButtonKind::Primary);
    connect(choose, &QAbstractButton::clicked, this, &HomePage::chooseFolderRequested);
    problemLayout->addWidget(problemTitle);
    problemLayout->addSpacing(6);
    problemLayout->addWidget(problemText);
    problemLayout->addSpacing(14);
    QHBoxLayout* chooseRow = new QHBoxLayout();
    chooseRow->setContentsMargins(-Button::MARGIN, 0, 0, 0);
    chooseRow->addWidget(choose);
    chooseRow->addStretch(1);
    problemLayout->addLayout(chooseRow);
    problem->hide();
    column->addWidget(centred(problem, 672 + 2 * SearchField::MARGIN));
    column->addStretch(1);

    connect(field, &SearchField::submitted, this, &HomePage::searchRequested);
    field->setSuggestionArea(content);
    connect(field, &SearchField::typed, this, [this](const QString& text){
        shelf->setLiveQuery(LiveQuery::read(text));
    });
    connect(shelf, &DocumentShelf::documentChosen, this, &HomePage::documentChosen);
}

void HomePage::showLibrary(const LibrarySnapshot& library){
    problem->hide();
    examples->show();
    shelf->show();
    shelf->setDocuments(library.documents, !shownBefore);   // They arrive once, not after every rebuild
    shownBefore = true;
}

void HomePage::showProblem(const QString& title, const QString& text){
    problemTitle->setText(title);
    problemText->setText(text);
    examples->hide();
    shelf->hide();
    problem->show();
}

void HomePage::reset(){
    field->setText(QString());
    shelf->setLiveQuery(LiveQuery());
}

QVector<int> HomePage::shownDocuments() const{
    return shelf->documentIds();
}

void HomePage::setLiveMatches(const QHash<int, int>& matches){
    if(!field->text().trimmed().isEmpty()){
        shelf->setLiveMatches(matches);
    }
}

void HomePage::focusField(){
    field->focusField();
}

SearchField* HomePage::searchField() const{
    return field;
}
