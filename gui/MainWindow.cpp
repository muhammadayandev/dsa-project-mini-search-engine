#include "MainWindow.h"
#include "pages/HistoryPage.h"
#include "pages/HomePage.h"
#include "pages/LibraryPage.h"
#include "pages/ResultsPage.h"
#include "pages/SettingsPage.h"
#include "pages/StatisticsPage.h"
#include "platform/FileActions.h"
#include "platform/WindowFrame.h"
#include "service/DisplayText.h"
#include "theme/Theme.h"
#include "widgets/DropOverlay.h"
#include "widgets/Notice.h"
#include "widgets/PageStack.h"
#include "widgets/Progress.h"
#include "widgets/SearchField.h"
#include "widgets/TitleBar.h"
#include "widgets/Toast.h"
#include <QApplication>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QDir>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QMimeData>
#include <QPainter>
#include <QStandardPaths>
#include <QUrl>
#include <QVBoxLayout>

MainWindow::MainWindow(bool blendedTitleBar, QWidget* parent) : QWidget(parent), blended(blendedTitleBar){
    setWindowTitle(QCoreApplication::applicationName());
    setWindowIcon(Icons::applicationIcon());
    setMinimumSize(880, 600);
    resize(1280, 800);

    if(blendedTitleBar){
        // The content reaches the top edge. Windows still provides the window buttons,
        // moving, snapping and the shadow; the name is drawn by TitleBar.
        setWindowFlags(Qt::Window | Qt::CustomizeWindowHint | Qt::WindowSystemMenuHint | Qt::WindowMinimizeButtonHint
            | Qt::WindowMaximizeButtonHint | Qt::WindowCloseButtonHint | Qt::ExpandedClientAreaHint | Qt::NoTitleBarBackgroundHint);
        setAttribute(Qt::WA_ContentsMarginsRespectsSafeArea, false);
    }

    titleBar = new TitleBar(this);
    titleBar->setVisible(blendedTitleBar);
    sidebar = new Sidebar(this);
    stack = new PageStack(this);

    home = new HomePage();
    results = new ResultsPage();
    library = new LibraryPage();
    history = new HistoryPage();
    statistics = new StatisticsPage();
    settingsPage = new SettingsPage(settings);
    results->setOffersAllWords(settings.offersAllWords());
    stack->addPage(home);
    stack->addPage(library);
    stack->addPage(history);
    stack->addPage(statistics);
    stack->addPage(settingsPage);
    resultsIndex = stack->addPage(results);

    QVBoxLayout* rows = new QVBoxLayout(this);
    rows->setContentsMargins(0, 0, 0, 0);
    rows->setSpacing(0);
    rows->addWidget(titleBar);
    QHBoxLayout* body = new QHBoxLayout();
    body->setContentsMargins(0, blendedTitleBar ? 0 : 8, 7, 7);
    body->setSpacing(0);
    body->addWidget(sidebar);
    body->addWidget(stack, 1);
    rows->addLayout(body, 1);

    waitingLine = new WaitingLine(stack);
    toast = new Toast(stack);
    dropOverlay = new DropOverlay(stack);
    themeFade = new FadingPicture(this);
    setAcceptDrops(true);

    connect(stack, &PageStack::resized, this, &MainWindow::placeOverlays);
    connect(&Theme::instance(), &Theme::aboutToChange, this, [this]{
        if(isVisible() && !Motion::isReduced()){
            themeFade->setGeometry(rect());
            themeFade->leave(grab(), Motion::FADE);
        }
    });
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
    if(blended){
        connect(&Theme::instance(), &Theme::changed, this, [this]{ WindowFrame::repaintButtons(this); });
    }

    connectService();
    connectPages();
    connectSearch();
    connectHistoryAndStatistics();
    stack->showPage((int)Section::Search);
    settingsPage->setLibraryFolder(QString());
    updateFacts();

    QByteArray geometry = settings.windowGeometry();
    if(!geometry.isEmpty()){
        restoreGeometry(geometry);
    }
}

void MainWindow::connectService(){
    connect(&service, &EngineService::stateChanged, this, [this](EngineService::State state){
        updateWaiting();
        library->setCanChange(state == EngineService::State::Ready);
        updateFacts();
    });
    connect(&service, &EngineService::openProgress, this, [this](int done, int total){
        sidebar->setStatus(tr("Indexing %1 of %2").arg(done).arg(total), true);
    });
    connect(&service, &EngineService::libraryChanged, this, [this](const LibrarySnapshot& snapshot){
        if(snapshot.documents.isEmpty()){
            home->showProblem(tr("No documents could be loaded"),
                tr("The library is empty, or its files can't be read right now. If they are kept in OneDrive, check that they are downloaded to this PC.")
                + "\n" + QDir::toNativeSeparators(snapshot.folder));
        }
        else{
            home->showLibrary(snapshot);
        }
        library->setLibrary(snapshot);
        service.requestStatistics();   // Ready before the page is opened
        settingsPage->setLibraryFolder(snapshot.folder);
        updateHistory(snapshot.history);
        updateFacts();
        refreshResults();
        if(libraryIsRemembered){
            settings.setLibraryFolder(snapshot.folder);
        }
    });
    connect(&service, &EngineService::openFailed, this, [this](const QString& folder, const QString& reason){
        if(service.getState() == EngineService::State::Ready){
            toast->showMessage(reason, false);   // The library that was open is still open
            return;
        }
        QString text = folder.isEmpty()
            ? tr("Choose the data folder of your search engine. It contains doc_list.txt and a docs folder.")
            : reason + "\n" + QDir::toNativeSeparators(folder);
        home->showProblem(tr("Your library couldn't be opened"), text);
        updateFacts();
    });
    connect(&service, &EngineService::historyChanged, this, [this](const QVector<HistoryItem>& items){
        updateHistory(items);
        updateFacts();
    });

    connect(&service, &EngineService::indexingStarted, this, [this]{
        library->setCanChange(false);
        library->showProgress(0, 0);
        sidebar->setStatus(tr("Indexing"), true);
    });
    connect(&service, &EngineService::indexingProgress, this, [this](int done, int total){
        library->showProgress(done, total);
        sidebar->setStatus(tr("Indexing %1 of %2").arg(done).arg(total), true);
    });
    connect(&service, &EngineService::indexingFinished, this, [this](bool completed, const AddReport& report){
        library->hideProgress();
        if(service.lastIndexingMilliseconds() >= 0){
            statistics->setIndexTime(service.lastIndexingMilliseconds());
        }
        library->setCanChange(true);
        updateFacts();
        if(report.requested > 0){
            showAdded(completed, report);
        }
        else if(completed){
            toast->showMessage(tr("Index rebuilt, %1 ready").arg(DisplayText::count(service.getLibrary().uniqueWords, tr("word"), tr("words"))));
        }
        else if(toast->currentMessage().isEmpty()){
            toast->showMessage(tr("Cancelled, previous index kept"));
        }
    });
    connect(&service, &EngineService::errorOccurred, this, [this](const QString& reason){
        toast->showMessage(reason, false);
    });
}

void MainWindow::connectPages(){
    connect(sidebar, &Sidebar::sectionChosen, this, [this](Section section){
        // Coming back shows the last results again; choosing Search once more starts afresh
        bool searching = stack->currentIndex() == (int)Section::Search || stack->currentIndex() == resultsIndex;
        if(section == Section::Search && !searching && results->isInUse()){
            showResults();
        }
        else if(section == Section::Search){
            showHome();
        }
        else{
            showSection(section);
        }
    });
    connect(sidebar, &Sidebar::recentChosen, this, [this](const QString& query){
        startSearch(query, SearchMode::Smart);
    });

    connect(home, &HomePage::documentChosen, this, [this](int documentId){
        showSection(Section::Library);
        library->readDocument(documentId);
    });
    connect(home, &HomePage::chooseFolderRequested, this, &MainWindow::chooseFolder);

    connect(library, &LibraryPage::addRequested, this, &MainWindow::chooseFiles);
    connect(library, &LibraryPage::partNeeded, &service, &EngineService::read);
    connect(&service, &EngineService::partReady, library, &LibraryPage::showPart);
    connect(library, &LibraryPage::openRequested, this, &MainWindow::openWithOtherProgram);
    connect(library, &LibraryPage::folderRequested, this, &MainWindow::showFileInFolder);
    connect(library, &LibraryPage::rebuildRequested, this, [this]{ service.rebuildIndex(); });
    connect(library, &LibraryPage::cancelRequested, this, [this]{ service.cancelIndexing(); });

    connect(settingsPage, &SettingsPage::themeChosen, this, [this](ThemeMode mode){
        settings.setThemeMode(mode);
        Theme::instance().setMode(mode);
    });
    connect(settingsPage, &SettingsPage::motionChosen, this, [this](MotionMode mode){
        settings.setMotionMode(mode);
        Motion::setMode(mode);
    });
    connect(settingsPage, &SettingsPage::changeFolderRequested, this, &MainWindow::chooseFolder);
}

void MainWindow::connectHistoryAndStatistics(){
    connect(history, &HistoryPage::searchAgainRequested, this, [this](const QString& query){ startSearch(query, SearchMode::Smart); });
    connect(history, &HistoryPage::removeLatestRequested, &service, &EngineService::removeLatestSearch);
    connect(history, &HistoryPage::clearRequested, &service, &EngineService::clearHistory);
    connect(history, &HistoryPage::startSearchingRequested, this, &MainWindow::showHome);
    connect(&service, &EngineService::searchesRemoved, this, [this](int count, const QString& latest){
        toast->showMessage(count == 1 ? tr("Removed %1").arg(latest) : tr("History cleared"), true, tr("Undo"));
    });
    connect(toast, &Toast::actionChosen, &service, &EngineService::restoreHistory);

    connect(&service, &EngineService::statisticsReady, statistics, &StatisticsPage::setStatistics);
    connect(&service, &EngineService::searchFinished, this, [this](const SearchOutcome& outcome){
        if(outcome.valid && !outcome.refreshed){
            statistics->setSearchTime(outcome.milliseconds);
        }
    });

    connect(settingsPage, &SettingsPage::suggestionCountChosen, this, [this](int count){ settings.setSuggestionCount(count); });
    connect(settingsPage, &SettingsPage::offerAllWordsChosen, this, [this](bool offer){
        settings.setOffersAllWords(offer);
        results->setOffersAllWords(offer);
    });
}

void MainWindow::connectSearch(){
    connect(home, &HomePage::searchRequested, this, [this](const QString& query){ startSearch(query, SearchMode::Smart); });
    connect(results, &ResultsPage::searchRequested, this, &MainWindow::startSearch);
    connect(results, &ResultsPage::newSearchRequested, this, &MainWindow::showHome);
    connect(&service, &EngineService::searchFinished, this, &MainWindow::showAnswer);

    // Suggestions, and on the home page the documents that light up
    for(SearchField* field : {home->searchField(), results->searchField()}){
        connect(field, &SearchField::typed, this, [this, field](const QString& text){ suggestFor(field, text); });
    }
    connect(&service, &EngineService::suggestionsReady, this, [this](quint64 id, const QVector<WordSuggestion>& words){
        if(id == pendingSuggestion && suggestionField != nullptr){
            suggestionField->setSuggestions(words);
        }
    });
    connect(&service, &EngineService::liveCountsReady, home, &HomePage::setLiveMatches);

    connect(results, &ResultsPage::detailsNeeded, this, [this](const QVector<int>& documentIds){
        service.describe(results->currentOutcome(), documentIds);
    });
    connect(&service, &EngineService::detailsReady, results, &ResultsPage::showDetails);
    connect(results, &ResultsPage::previewNeeded, this, [this](int documentId){
        pendingPreview = service.preview(results->currentOutcome(), documentId);
    });
    connect(&service, &EngineService::previewReady, this, [this](quint64 id, const DocumentPreview& preview){
        if(id == pendingPreview){
            results->showPreview(preview);
        }
    });

    connect(results, &ResultsPage::openRequested, this, &MainWindow::openWithOtherProgram);
    connect(results, &ResultsPage::folderRequested, this, &MainWindow::showFileInFolder);
}

void MainWindow::openWithOtherProgram(const QString& path){
    if(FileActions::isPlainText(path) ? !FileActions::open(path) : !FileActions::showInFolder(path)){
        toast->showMessage(tr("The file couldn't be opened"), false);
    }
}

void MainWindow::showFileInFolder(const QString& path){
    if(!FileActions::showInFolder(path)){
        toast->showMessage(tr("The file is no longer there"), false);
    }
}

void MainWindow::suggestFor(SearchField* field, const QString& text){
    LiveQuery query = LiveQuery::read(text);
    suggestionField = field;
    pendingSuggestion = service.suggest(query.prefix, query.prefix.isEmpty() ? 0 : settings.suggestionCount());
    if(field == home->searchField() && !(query.words.isEmpty() && query.prefix.isEmpty())){
        service.countLive(home->shownDocuments(), query);
    }
}

void MainWindow::startSearch(const QString& query, SearchMode mode){
    if(query.trimmed().isEmpty()){
        return;
    }
    if(service.getState() != EngineService::State::Ready){
        toast->showMessage(service.getState() == EngineService::State::Opening ? tr("The library is still opening") : tr("Open a library first"), false);
        return;
    }
    pendingSearch = service.search(query, mode);
    pendingRefresh = 0;
    updateWaiting();
}

void MainWindow::showAnswer(const SearchOutcome& outcome){
    if(outcome.requestId != (outcome.refreshed ? pendingRefresh : pendingSearch)){
        return;
    }
    if(outcome.refreshed){
        pendingRefresh = 0;
        pendingPreview = 0;
        results->showOutcome(outcome);
        return;
    }
    pendingSearch = 0;
    updateWaiting();
    if(!outcome.valid){
        toast->showMessage(tr("Type at least one letter or number"), false);
        return;
    }
    pendingPreview = 0;
    bool fromHome = home->isAncestorOf(QApplication::focusWidget());
    showResults();
    results->showOutcome(outcome);
    if(fromHome){
        results->searchField()->focusField();   // Down arrow moves on to the results
    }
    if(!outcome.historySaved){
        toast->showMessage(tr("The search history couldn't be saved"), false);
    }
}

// The index has changed, so document numbers and scores on the screen may be outdated
void MainWindow::refreshResults(){
    if(!results->isInUse()){
        return;
    }
    if(service.getLibrary().documents.isEmpty() || service.getLibrary().folder != resultsFolder){
        results->clear();
        if(stack->currentIndex() == resultsIndex){
            showHome();
        }
        return;
    }
    pendingRefresh = service.refreshSearch(results->currentOutcome().query, results->currentOutcome().mode);
}

void MainWindow::showResults(){
    resultsFolder = service.getLibrary().folder;
    sidebar->setSection(Section::Search);
    stack->showPage(resultsIndex, PageChange::Reveal);
    waitingLine->raise();
    toast->raise();
}

void MainWindow::showHome(){
    pendingRefresh = 0;
    results->clear();
    home->reset();
    showSection(Section::Search);
    home->focusField();
}

void MainWindow::updateWaiting(){
    waitingLine->setWaiting(service.getState() == EngineService::State::Opening || pendingSearch != 0);
}

void MainWindow::openLibrary(const QString& folder, bool remember){
    libraryIsRemembered = remember;
    service.openLibrary(folder);
}

void MainWindow::chooseFolder(){
    if(service.isIndexing()){
        toast->showMessage(tr("Wait until indexing is finished"), false);
        return;
    }
    QString folder = QFileDialog::getExistingDirectory(this, tr("Choose data folder"), service.getLibrary().folder);
    if(!folder.isEmpty()){
        openLibrary(folder, true);
    }
}

void MainWindow::chooseFiles(){
    static QString lastFolder = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    QStringList paths = QFileDialog::getOpenFileNames(this, tr("Add documents"), lastFolder, tr("Text files (*.txt)"));
    if(!paths.isEmpty()){
        lastFolder = QFileInfo(paths.first()).absolutePath();
        addFiles(paths);
    }
}

void MainWindow::addFiles(const QStringList& paths){
    if(service.isIndexing()){
        toast->showMessage(tr("Wait until indexing is finished"), false);
        return;
    }
    showSection(Section::Library);   // Progress and problems are shown there
    library->noticeBox()->hide();
    service.addDocuments(paths);
}

void MainWindow::showAdded(bool completed, const AddReport& report){
    if(!completed){
        if(toast->currentMessage().isEmpty()){
            toast->showMessage(tr("Cancelled, nothing was added"));
        }
        return;
    }
    if(!report.added.isEmpty()){
        toast->showMessage(tr("%1 added").arg(DisplayText::count(report.added.size(), tr("document"), tr("documents"))));
    }
    if(!report.skipped.isEmpty()){
        QStringList lines;
        for(const SkippedFile& file : report.skipped){
            lines.append(file.fileName + ": " + file.reason);
        }
        library->showNotice(report.skipped.size() == 1 ? tr("1 file wasn't added") : tr("%1 files weren't added").arg(report.skipped.size()), lines);
    }
}

static QStringList localFiles(const QMimeData* data){
    QStringList paths;
    for(const QUrl& url : data->urls()){
        if(url.isLocalFile()){
            paths.append(url.toLocalFile());
        }
    }
    return paths;
}

QString MainWindow::whatDroppingDoes(const QStringList& paths, bool& possible) const{
    int texts = 0;
    for(const QString& path : paths){
        texts += path.endsWith(".txt", Qt::CaseInsensitive) ? 1 : 0;
    }
    possible = false;
    if(service.getState() != EngineService::State::Ready){
        return tr("Open a library first");
    }
    if(service.isIndexing()){
        return tr("Wait until indexing is finished");
    }
    if(texts == 0){
        return tr("Only .txt files can be added");
    }
    possible = true;
    return tr("Drop to add %1").arg(DisplayText::count(texts, tr("document"), tr("documents")));
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event){
    QStringList paths = localFiles(event->mimeData());
    if(paths.isEmpty() || event->source() != nullptr){
        return;
    }
    bool possible = false;
    QString message = whatDroppingDoes(paths, possible);
    dropOverlay->setGeometry(stack->rect().adjusted(2, 2, -2, -3));
    dropOverlay->appear(message, possible);
    // Always a copy: with "move", Explorer would delete the original afterwards
    event->setDropAction(possible ? Qt::CopyAction : Qt::IgnoreAction);
    event->accept();
}

void MainWindow::dragMoveEvent(QDragMoveEvent* event){
    bool possible = false;
    whatDroppingDoes(localFiles(event->mimeData()), possible);
    event->setDropAction(possible ? Qt::CopyAction : Qt::IgnoreAction);
    event->accept();
}

void MainWindow::dragLeaveEvent(QDragLeaveEvent*){
    dropOverlay->leave();
}

void MainWindow::dropEvent(QDropEvent* event){
    dropOverlay->leave();
    QStringList paths = localFiles(event->mimeData());
    bool possible = false;
    whatDroppingDoes(paths, possible);
    if(possible){
        event->setDropAction(Qt::CopyAction);
        event->accept();
        addFiles(paths);
    }
}

void MainWindow::showSection(Section section){
    // Whoever has moved on is not pulled back by an answer that arrives late
    pendingSearch = 0;
    updateWaiting();
    const bool arriving = currentSection() != section;
    sidebar->setSection(section);
    if(section == Section::Statistics && arriving){
        statistics->growBars(Motion::PAGE);   // After the page itself has settled
    }
    stack->showPage((int)section);
    waitingLine->raise();
    toast->raise();
}

void MainWindow::updateHistory(const QVector<HistoryItem>& items){
    QStringList queries;
    for(const HistoryItem& item : items){
        queries.append(item.query);
    }
    sidebar->setRecentSearches(queries);
    history->setHistory(items, service.getState() == EngineService::State::Ready);
}

void MainWindow::updateFacts(){
    const LibrarySnapshot& snapshot = service.getLibrary();
    bool ready = service.getState() == EngineService::State::Ready;
    bool opening = service.getState() == EngineService::State::Opening;

    sidebar->setDocumentCount(ready ? (int)snapshot.documents.size() : 0);
    if(!service.isIndexing()){
        sidebar->setStatus(ready ? tr("Index up to date") : opening ? tr("Opening library") : tr("No library open"), !ready);
    }

    QString documents = DisplayText::count(snapshot.documents.size(), tr("document"), tr("documents"));
    QString words = DisplayText::count(snapshot.totalWords, tr("word"), tr("words"));
    QString searches = DisplayText::count(snapshot.history.size(), tr("search"), tr("searches"));
    QString waiting = opening ? tr("Opening library") : tr("No library open");
    library->setFacts(ready ? documents + ", " + words : waiting);
    history->setFacts(ready ? (snapshot.history.isEmpty() ? tr("No searches yet") : searches + tr(", newest first")) : waiting);
    statistics->setFacts(ready ? QString() : waiting);
    statistics->setLibrary(snapshot, ready);
    if(!ready){
        history->setHistory({}, false);
    }
}

EngineService& MainWindow::engineService(){
    return service;
}

Section MainWindow::currentSection() const{
    return stack->currentIndex() == resultsIndex ? Section::Search : (Section)stack->currentIndex();
}

void MainWindow::placeOverlays(){
    waitingLine->setGeometry(8, 1, stack->width() - 16, 2);
    toast->place();
}

void MainWindow::paintEvent(QPaintEvent*){
    QPainter painter(this);
    painter.fillRect(rect(), Theme::colors().window);
}

void MainWindow::resizeEvent(QResizeEvent* event){
    QWidget::resizeEvent(event);
    themeFade->hide();
}

void MainWindow::showEvent(QShowEvent* event){
    QWidget::showEvent(event);
    if(blended){
        WindowFrame::keepSystemAnimations(this);
        WindowFrame::hideQtTitle(this);
    }
}

void MainWindow::closeEvent(QCloseEvent* event){
    settings.setWindowGeometry(saveGeometry());
    event->accept();
}
