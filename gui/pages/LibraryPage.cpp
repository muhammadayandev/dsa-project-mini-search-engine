#include "LibraryPage.h"
#include "../widgets/Button.h"
#include "../widgets/DocumentList.h"
#include "../widgets/Label.h"
#include "../widgets/Notice.h"
#include "../widgets/PreviewPane.h"
#include "../widgets/Progress.h"
#include <QHBoxLayout>

LibraryPage::LibraryPage(QWidget* parent) : QWidget(parent){
    column = new QWidget(this);

    // Title and actions
    facts = new Label("", TextStyle::Meta, TextColor::Ink3);
    QVBoxLayout* titles = new QVBoxLayout();
    titles->setSpacing(2);
    titles->addWidget(new Label(tr("Library"), TextStyle::Title));
    titles->addWidget(facts);
    rebuild = new Button(tr("Rebuild index"), ButtonKind::Secondary);
    add = new Button(tr("Add documents"), ButtonKind::Primary);
    add->setIconShape(Icon::Plus);
    QHBoxLayout* header = new QHBoxLayout();
    header->setSpacing(0);
    header->setContentsMargins(0, 0, 0, 0);
    header->addLayout(titles, 1);
    header->addWidget(rebuild);
    header->addWidget(add);

    // The space is always reserved, so nothing jumps when progress appears
    QWidget* space = new QWidget();
    space->setFixedHeight(62);
    QVBoxLayout* spaceLayout = new QVBoxLayout(space);
    spaceLayout->setContentsMargins(12, 12, 4, 0);
    progressRow = new QWidget();
    QVBoxLayout* progressLayout = new QVBoxLayout(progressRow);
    progressLayout->setContentsMargins(0, 0, 0, 0);
    progressLayout->setSpacing(2);
    QHBoxLayout* textRow = new QHBoxLayout();
    textRow->setSpacing(8);
    progressText = new Label("", TextStyle::Label);
    Label* explanation = new Label(tr("Search still uses the previous index"), TextStyle::Meta, TextColor::Ink3);
    cancel = new Button(tr("Cancel"), ButtonKind::Ghost);
    cancel->setShape(26, 8, 6);
    textRow->addWidget(progressText);
    textRow->addWidget(explanation, 1);
    textRow->addWidget(cancel);
    progressLayout->addLayout(textRow);
    bar = new ProgressBar();
    progressLayout->addWidget(bar);
    progressRow->hide();
    spaceLayout->addWidget(progressRow);
    spaceLayout->addStretch(1);

    notice = new Notice();
    headings = new DocumentHeadings();
    list = new DocumentList();

    empty = new QWidget();
    QVBoxLayout* emptyLayout = new QVBoxLayout(empty);
    emptyLayout->setContentsMargins(12, 40, 12, 0);
    emptyLayout->setSpacing(6);
    emptyLayout->addWidget(new Label(tr("No documents yet"), TextStyle::Head));
    emptyLayout->addWidget(new Label(tr("Add the .txt files you want to search."), TextStyle::Body, TextColor::Ink2));
    hint = new Label(tr("Drop .txt files anywhere in this window to add them. They are copied in, so your originals stay where they are."), TextStyle::Meta, TextColor::Ink3);
    hint->setWordWrap(true);
    QHBoxLayout* hintRow = new QHBoxLayout();
    hintRow->setContentsMargins(12, 16, 12, 0);
    hintRow->addWidget(hint);

    QVBoxLayout* rows = new QVBoxLayout(column);
    rows->setContentsMargins(36 - 4, 24, 36 - 4, 20);
    rows->setSpacing(0);
    QHBoxLayout* headerRow = new QHBoxLayout();
    headerRow->setContentsMargins(4, 0, 0, 0);
    headerRow->addLayout(header);
    rows->addLayout(headerRow);
    QVBoxLayout* table = new QVBoxLayout();
    table->setContentsMargins(4, 0, 4, 0);
    table->setSpacing(0);
    table->addWidget(space);
    table->addWidget(notice);
    table->addSpacing(4);
    table->addWidget(headings);
    table->addWidget(list);
    table->addWidget(empty);
    table->addLayout(hintRow);
    table->addStretch(1);
    rows->addLayout(table, 1);
    headings->hide();
    list->hide();
    empty->hide();

    reader = new PreviewPane(this);
    reader->setClosable(true);
    reader->hide();
    setCanChange(false);

    connect(rebuild, &QAbstractButton::clicked, this, &LibraryPage::rebuildRequested);
    connect(add, &QAbstractButton::clicked, this, &LibraryPage::addRequested);
    connect(cancel, &QAbstractButton::clicked, this, [this]{
        cancel->setEnabled(false);
        emit cancelRequested();
    });
    connect(list, &RowList::rowOpened, this, [this](int row){ readDocument(list->documentAt(row)); });
    connect(list, &RowList::rowSelected, this, [this](int row){
        if(openDocument != 0){
            readDocument(list->documentAt(row));   // Arrow keys leaf through the documents
        }
    });
    connect(reader, &PreviewPane::closeRequested, this, [this]{
        int last = openDocument;
        closeDocument();
        list->selectDocument(last);
        list->setFocus(Qt::OtherFocusReason);
    });
    connect(reader, &PreviewPane::moreNeeded, this, &LibraryPage::partNeeded);
    connect(reader, &PreviewPane::openRequested, this, &LibraryPage::openRequested);
    connect(reader, &PreviewPane::folderRequested, this, &LibraryPage::folderRequested);
}

void LibraryPage::setLibrary(const LibrarySnapshot& snapshot){
    const bool sameFolder = snapshot.folder == library.folder;
    const int newOnes = sameFolder ? qMax(0, (int)(snapshot.documents.size() - library.documents.size())) : 0;
    const DocumentSummary* before = findDocument(openDocument);
    const QString openName = sameFolder && before != nullptr ? before->fileName : QString();
    library = snapshot;

    list->setDocuments(library.documents, newOnes);
    list->setVisible(!library.documents.isEmpty());
    headings->setVisible(!library.documents.isEmpty());
    empty->setVisible(library.documents.isEmpty());

    if(!library.unreadable.isEmpty()){
        notice->showMessage(tr("Some documents couldn't be loaded"),
            QStringList(tr("If they are kept in OneDrive, check that they are downloaded to this PC.")) + library.unreadable);
    }
    else if(!sameFolder){
        notice->hide();
    }

    // Keep reading the same document, with its newest text
    if(openDocument != 0){
        openDocument = 0;
        for(const DocumentSummary& document : std::as_const(library.documents)){
            if(document.fileName == openName){
                openDocument = document.id;
                break;
            }
        }
        if(openDocument != 0){
            list->selectDocument(openDocument);
            emit partNeeded(openDocument, 0);
        }
        else{
            closeDocument();
        }
    }
}

const DocumentSummary* LibraryPage::findDocument(int documentId) const{
    for(const DocumentSummary& document : library.documents){
        if(document.id == documentId){
            return &document;
        }
    }
    return nullptr;
}

void LibraryPage::setFacts(const QString& text){
    facts->setText(text);
}

QString LibraryPage::factsText() const{
    return facts->text();
}

void LibraryPage::setCanChange(bool possible){
    rebuild->setEnabled(possible);
    add->setEnabled(possible);
}

void LibraryPage::showProgress(int done, int total){
    if(progressRow->isHidden()){
        bar->reset();
        cancel->setEnabled(true);
        progressRow->show();
    }
    progressText->setText(total > 0 ? tr("Indexing %1 of %2").arg(done).arg(total) : tr("Starting"));
    progressText->updateGeometry();
    bar->setProgress(done, total);
    list->setIndexed(done);
}

void LibraryPage::hideProgress(){
    progressRow->hide();
    list->setIndexed(-1);
}

bool LibraryPage::isProgressShown() const{
    return !progressRow->isHidden();
}

void LibraryPage::showNotice(const QString& heading, const QStringList& lines){
    notice->showMessage(heading, lines);
}

void LibraryPage::readDocument(int documentId){
    if(findDocument(documentId) == nullptr){
        return;
    }
    list->selectDocument(documentId);
    if(documentId != openDocument){
        openDocument = documentId;
        showingOpenDocument = false;
        emit partNeeded(documentId, 0);   // The pane opens when the text is here
    }
}

void LibraryPage::closeDocument(){
    openDocument = 0;
    showingOpenDocument = false;
    list->selectDocument(0);
    placeParts();
}

void LibraryPage::showPart(const DocumentPart& part){
    const DocumentSummary* document = findDocument(part.documentId);
    if(part.documentId != openDocument || document == nullptr){
        return;   // Another document has been chosen since
    }
    if(part.start > 0){
        reader->appendPart(part);
        return;
    }
    const bool newDocument = !showingOpenDocument;
    if(!newDocument && reader->preview().text == part.text){
        return;   // Still the same text after rebuilding the index
    }
    showingOpenDocument = true;
    placeParts();
    reader->showDocument(*document, part, newDocument);
}

int LibraryPage::documentBeingRead() const{
    return openDocument;
}

DocumentList* LibraryPage::documentList() const{
    return list;
}

PreviewPane* LibraryPage::readingPane() const{
    return reader;
}

Notice* LibraryPage::noticeBox() const{
    return notice;
}

void LibraryPage::placeParts(){
    const bool wide = width() >= WIDE;
    const bool reading = openDocument != 0 && showingOpenDocument;
    column->setGeometry(0, 0, width() - (reading && wide ? PreviewPane::WIDTH : 0), height());
    reader->setFloating(!wide);
    reader->setGeometry(width() - PreviewPane::WIDTH, 0, PreviewPane::WIDTH, height());
    reader->setVisible(reading);
    reader->raise();
}

void LibraryPage::resizeEvent(QResizeEvent* event){
    QWidget::resizeEvent(event);
    placeParts();
}
