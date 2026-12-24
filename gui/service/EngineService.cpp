#include "EngineService.h"
#include "../../include/FileManager.h"
#include "../../include/SearchEngine.h"
#include "DisplayText.h"
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <exception>

namespace{

const int PROGRESS_INTERVAL_MS = 30;     // Fast enough to look smooth, slow enough to stay cheap
const int OPENING_TEXT_LENGTH = 1200;
const int FREQUENT_WORDS = 10;
const int LONG_WORD = 4;
const int SNIPPET_LENGTH = 260;
const int DETAILS_AT_ONCE = 20;          // More rows than fit on a screen
const int PREVIEW_LENGTH = 60000;        // About twenty printed pages

std::vector<std::string> toWords(const QStringList& terms){
    std::vector<std::string> words;
    for(const QString& term : terms){
        words.push_back(term.toStdString());
    }
    return words;
}

// Notepad can also save text in ways the engine can't read: every letter would become
// a word of its own. Such files, and files that hold no text at all, contain zero bytes.
bool holdsReadableText(const QString& path){
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly)){
        return true;   // The engine reports files that can't be opened
    }
    QByteArray beginning = file.read(4096);
    return !beginning.contains('\0') && !beginning.startsWith("\xFF\xFE") && !beginning.startsWith("\xFE\xFF");
}

QString reasonFor(AddDocumentResult result){
    switch(result){
        case AddDocumentResult::DuplicateName:
            return EngineService::tr("the library already has a file with this name");
        case AddDocumentResult::CopyFailed:
            return EngineService::tr("it couldn't be copied into the library");
        default:
            return EngineService::tr("it couldn't be read");
    }
}

QString openingOf(const DocumentInfo& info){
    return QString::fromUtf8(info.content.data(), qMin<qsizetype>(info.content.size(), OPENING_TEXT_LENGTH));
}

QVector<HistoryItem> readHistory(const SearchEngine& engine){
    QVector<HistoryItem> items;
    for(const HistoryEntry& entry : engine.getHistoryStack().getAllFromTop()){
        items.append({QString::fromStdString(entry.queryText), QString::fromStdString(entry.queryType), entry.resultCount});
    }
    return items;
}

// Passes progress on at a steady rate and always reports the last step
template<typename Report>
IndexProgress steadyProgress(const std::atomic<bool>& cancel, const std::atomic<bool>& stop, Report report){
    auto timer = std::make_shared<QElapsedTimer>();
    return [&cancel, &stop, report, timer](int done, int total){
        if(cancel || stop){
            return false;
        }
        if(!timer->isValid() || done == total || timer->elapsed() >= PROGRESS_INTERVAL_MS){
            timer->start();
            report(done, total);
        }
        return true;
    };
}

}

// ------------------------------------------------------------------ EngineWorker

EngineWorker::EngineWorker(std::atomic<bool>& stopFlag, std::atomic<quint64>& latestSuggestionId, std::atomic<quint64>& latestPreviewId)
    : stopping(stopFlag), latestSuggestion(latestSuggestionId), latestPreview(latestPreviewId){
}

EngineWorker::~EngineWorker() = default;

LibrarySnapshot EngineWorker::makeSnapshot() const{
    LibrarySnapshot snapshot;
    const DocumentManager& documents = engine->getDocumentManager();
    snapshot.folder = QString::fromStdString(engine->getDataDirectory());
    snapshot.totalWords = documents.getTotalWordsAcrossDocs();
    snapshot.uniqueWords = engine->getUniqueVocabularyCount();
    snapshot.history = readHistory(*engine);
    snapshot.documents.reserve(documents.getDocumentCount());
    for(const DocumentInfo& info : documents.getAllDocuments()){
        DocumentSummary summary;
        summary.id = info.docId;
        summary.fileName = QString::fromStdString(info.fileName);
        summary.title = DisplayText::titleFromFileName(summary.fileName);
        summary.filePath = QString::fromStdString(info.filePath);
        summary.words = info.totalWords;
        summary.bytes = QFileInfo(summary.filePath).size();
        summary.openingText = openingOf(info);
        snapshot.documents.append(summary);
    }
    for(const std::string& name : FileManager(engine->getDataDirectory()).loadDocumentList()){
        if(!documents.hasDocumentNamed(name)){
            snapshot.unreadable.append(QString::fromStdString(name));
        }
    }
    return snapshot;
}

ResultDetail EngineWorker::makeDetail(int documentId, const QStringList& terms, bool phrase) const{
    ResultDetail detail;
    detail.documentId = documentId;
    const DocumentInfo* info = engine->getDocumentManager().getDocumentById(documentId);
    if(info != nullptr){
        detail.snippet = TextMarks::snippet(QString::fromStdString(info->content), terms, phrase, SNIPPET_LENGTH);
        detail.snippetMarks = TextMarks::find(detail.snippet, terms, phrase);
        detail.openingText = openingOf(*info);
        detail.openingMarks = TextMarks::find(detail.openingText, terms, phrase);
    }
    return detail;
}

DocumentPreview EngineWorker::makePreview(int documentId, const QStringList& terms, bool phrase) const{
    DocumentPreview preview;
    const DocumentInfo* info = engine->getDocumentManager().getDocumentById(documentId);
    if(info == nullptr){
        return preview;
    }
    preview.documentId = documentId;
    preview.fileName = QString::fromStdString(info->fileName);
    preview.title = DisplayText::titleFromFileName(preview.fileName);
    preview.filePath = QFileInfo(QString::fromStdString(info->filePath)).absoluteFilePath();

    preview.text = QString::fromStdString(info->content);
    preview.text.remove('\r');
    if(preview.text.size() > PREVIEW_LENGTH){
        // Laying out a whole book would take seconds, so show the part with the first match
        preview.shortened = true;
        QVector<TextMark> first = TextMarks::find(preview.text, terms, phrase, 1);
        qsizetype from = first.isEmpty() ? 0 : qMax<qsizetype>(0, first.first().start - PREVIEW_LENGTH / 4);
        if(from > 0){
            qsizetype lineEnd = preview.text.indexOf('\n', from);
            qsizetype space = preview.text.indexOf(' ', from);
            from = lineEnd >= 0 && lineEnd < first.first().start ? lineEnd + 1
                : space >= 0 && space < first.first().start ? space + 1 : first.first().start;
        }
        qsizetype to = qMin(from + PREVIEW_LENGTH, preview.text.size());
        qsizetype space = to == preview.text.size() ? to : preview.text.lastIndexOf(' ', to);
        preview.text = preview.text.mid(from, (space > from + PREVIEW_LENGTH / 2 ? space : to) - from);
    }
    preview.marks = TextMarks::find(preview.text, terms, phrase);

    ScoreExplanation explanation = engine->explainScore(toWords(terms), documentId, phrase);
    preview.score = explanation.total;
    for(const TermScore& part : explanation.terms){
        preview.parts.append({QString::fromStdString(part.word), part.occurrences, part.score});
    }
    if(explanation.phraseMatches > 0){
        preview.parts.append({QString(), explanation.phraseMatches, explanation.phraseBonus});
    }
    return preview;
}

void EngineWorker::open(const QString& folder, bool afterRebuild){
    if(stopping){
        return;
    }
    try{
        auto fresh = std::make_unique<SearchEngine>(folder.toStdString());
        const std::atomic<bool> never{false};
        bool finished = fresh->initializeSystem(steadyProgress(never, stopping, [this](int done, int total){
            emit openProgress(done, total);
        }));
        if(!finished){
            return;   // The application is closing
        }
        if(!afterRebuild){
            removedSearches.clear();   // They belonged to another library
        }
        engine = std::move(fresh);
        emit opened(makeSnapshot(), afterRebuild);
    }
    catch(const std::exception& error){
        emit openFailed(folder, QString::fromLocal8Bit(error.what()));
    }
}

void EngineWorker::search(quint64 requestId, const QString& query, SearchMode mode, bool record){
    if(stopping){
        return;
    }
    if(engine == nullptr){
        emit failed(tr("No library is open."));
        return;
    }
    try{
        SearchOutcome outcome;
        outcome.requestId = requestId;
        outcome.refreshed = !record;
        outcome.query = query;
        outcome.mode = mode;

        std::string text = query.toStdString();
        QueryDescription description = SearchEngine::describeQuery(text);
        std::vector<SearchResult> results;
        QElapsedTimer timer;
        timer.start();

        // The engine's own reading of the query, or the one chosen in the window
        QueryKind kind = description.kind;
        if(kind != QueryKind::Invalid && mode != SearchMode::Smart){
            kind = mode == SearchMode::AllWords ? QueryKind::AllWords : mode == SearchMode::AnyWord ? QueryKind::AnyWord : QueryKind::Phrase;
            description.phraseText.clear();
            for(const std::string& term : description.terms){
                description.phraseText += (description.phraseText.empty() ? "" : " ") + term;
            }
        }
        switch(kind){
            case QueryKind::SingleWord:
                results = engine->searchSingleWord(description.terms[0], record);
                break;
            case QueryKind::AllWords:
                results = engine->searchBooleanAnd(description.terms, record);
                break;
            case QueryKind::AnyWord:
                results = engine->searchBooleanOr(description.terms, record);
                break;
            case QueryKind::Phrase:
                results = engine->searchPhrase(description.phraseText, record);
                break;
            case QueryKind::Invalid:
                break;
        }
        outcome.milliseconds = timer.nsecsElapsed() / 1000000.0;

        outcome.valid = !description.terms.empty();
        outcome.singleWord = description.terms.size() == 1;
        outcome.readAs = mode;
        if(mode == SearchMode::Smart){
            outcome.mixesAndWithOr = description.mixesAndWithOr;
            outcome.readAs = description.kind == QueryKind::AllWords ? SearchMode::AllWords
                : description.kind == QueryKind::AnyWord ? SearchMode::AnyWord
                : description.kind == QueryKind::Phrase ? SearchMode::Phrase : SearchMode::Smart;
        }
        for(const std::string& term : description.terms){
            outcome.terms.append(QString::fromStdString(term));
        }
        for(const SearchResult& result : results){
            SearchItem item;
            item.documentId = result.docId;
            item.fileName = QString::fromStdString(result.docName);
            item.title = DisplayText::titleFromFileName(item.fileName);
            item.score = result.score;
            item.matches = result.matchCount;
            const DocumentInfo* info = engine->getDocumentManager().getDocumentById(result.docId);
            item.words = info == nullptr ? 0 : info->totalWords;
            outcome.items.append(item);
        }
        const bool phrase = outcome.readAs == SearchMode::Phrase;
        for(qsizetype i = 0; i < qMin<qsizetype>(outcome.items.size(), DETAILS_AT_ONCE); i++){
            outcome.details.append(makeDetail(outcome.items[i].documentId, outcome.terms, phrase));
        }
        if(!outcome.items.isEmpty()){
            outcome.preview = makePreview(outcome.items.first().documentId, outcome.terms, phrase);
        }
        outcome.historySaved = !record || engine->wasLastSaveSuccessful();

        emit searched(outcome);
        if(outcome.valid && record){
            emit historyChanged(readHistory(*engine));
        }
    }
    catch(const std::exception& error){
        emit failed(QString::fromLocal8Bit(error.what()));
    }
}

void EngineWorker::suggest(quint64 requestId, const QString& prefix, int maximum){
    // While typing quickly, only the newest request is worth answering
    if(stopping || engine == nullptr || requestId != latestSuggestion){
        return;
    }
    QVector<WordSuggestion> words;
    if(maximum > 0){
        for(const std::string& word : engine->getAutocompleteSuggestions(prefix.toStdString(), maximum)){
            words.append({QString::fromStdString(word), engine->getDocumentCountForWord(word)});
        }
    }
    emit suggested(requestId, words);
}

void EngineWorker::countLive(quint64 requestId, const QVector<int>& documentIds, const LiveQuery& query){
    QHash<int, int> matches;
    for(int id : documentIds){
        if(stopping || engine == nullptr || requestId != latestSuggestion){
            return;   // Something newer has been typed
        }
        const DocumentInfo* info = engine->getDocumentManager().getDocumentById(id);
        if(info != nullptr){
            matches[id] = (int)TextMarks::findLive(QString::fromStdString(info->content), query.words, query.prefix).size();
        }
    }
    emit liveCounted(matches);
}

void EngineWorker::describe(quint64 searchId, const QVector<int>& documentIds, const QStringList& terms, bool phrase){
    if(stopping || engine == nullptr){
        return;
    }
    QVector<ResultDetail> details;
    for(int id : documentIds){
        details.append(makeDetail(id, terms, phrase));
    }
    emit described(searchId, details);
}

void EngineWorker::preview(quint64 requestId, int documentId, const QStringList& terms, bool phrase){
    // While moving quickly through the results, only the last one is worth preparing
    if(stopping || engine == nullptr || requestId != latestPreview){
        return;
    }
    emit previewed(requestId, makePreview(documentId, terms, phrase));
}

void EngineWorker::read(int documentId, qsizetype start){
    if(stopping || engine == nullptr){
        return;
    }
    DocumentPart part;
    part.documentId = documentId;
    part.start = start;
    const DocumentInfo* info = engine->getDocumentManager().getDocumentById(documentId);
    if(info != nullptr){
        QString text = QString::fromStdString(info->content);
        text.remove('\r');
        qsizetype end = qMin(start + PREVIEW_LENGTH, text.size());
        if(end < text.size()){
            qsizetype space = qMax(text.lastIndexOf('\n', end), text.lastIndexOf(' ', end));
            end = space > start ? space : end;
        }
        part.text = text.mid(start, end - start);
        part.isLast = end >= text.size();
    }
    emit partRead(part);
}

void EngineWorker::reportHistory(int removed, const QString& latest){
    emit historyChanged(readHistory(*engine));
    if(removed > 0){
        emit searchesRemoved(removed, latest);
    }
    if(!engine->wasLastSaveSuccessful()){
        emit failed(tr("The search history couldn't be saved."));
    }
}

void EngineWorker::removeLatestSearch(){
    HistoryEntry removed;
    if(stopping || engine == nullptr || !engine->undoLastHistoryEntry(removed)){
        return;
    }
    removedSearches = {removed};
    searchesBelow = engine->getHistoryStack().getSize();
    reportHistory(1, QString::fromStdString(removed.queryText));
}

void EngineWorker::clearHistory(){
    if(stopping || engine == nullptr || engine->getHistoryStack().isEmpty()){
        return;
    }
    removedSearches = engine->getHistoryStack().getAllFromTop();
    searchesBelow = 0;
    engine->clearSearchHistory();
    reportHistory((int)removedSearches.size(), QString::fromStdString(removedSearches.front().queryText));
}

void EngineWorker::restoreHistory(){
    if(stopping || engine == nullptr || removedSearches.empty()){
        return;
    }
    // Searches made since the removal stay on top
    std::vector<HistoryEntry> entries = engine->getHistoryStack().getAllFromTop();
    int newer = qMax(0, (int)entries.size() - searchesBelow);
    entries.insert(entries.begin() + newer, removedSearches.begin(), removedSearches.end());
    engine->setSearchHistory(entries);
    removedSearches.clear();
    reportHistory();
}

void EngineWorker::collectStatistics(){
    if(stopping || engine == nullptr){
        return;
    }
    auto convert = [](const std::vector<WordStatistic>& words){
        QVector<WordCount> counts;
        for(const WordStatistic& word : words){
            counts.append({QString::fromStdString(word.word), word.occurrences, word.documents});
        }
        return counts;
    };
    Statistics statistics;
    statistics.frequentWords = convert(engine->getMostFrequentWords(FREQUENT_WORDS));
    statistics.frequentLongWords = convert(engine->getMostFrequentWords(FREQUENT_WORDS, LONG_WORD));
    std::vector<int> spread = engine->getDocumentSpread();
    statistics.spread = QVector<int>(spread.begin(), spread.end());
    emit statisticsCollected(statistics);
}

// ----------------------------------------------------------------- EngineService

EngineService::EngineService(QObject* parent) : QObject(parent){
    qRegisterMetaType<LibrarySnapshot>();
    qRegisterMetaType<SearchOutcome>();
    qRegisterMetaType<QVector<HistoryItem>>();
    qRegisterMetaType<QVector<WordSuggestion>>();
    qRegisterMetaType<QVector<ResultDetail>>();
    qRegisterMetaType<DocumentPreview>();
    qRegisterMetaType<AddReport>();
    qRegisterMetaType<DocumentPart>();
    qRegisterMetaType<Statistics>();
    qRegisterMetaType<QHash<int, int>>();

    worker = new EngineWorker(stopping, latestSuggestion, latestPreview);
    worker->moveToThread(&workerThread);
    connect(&workerThread, &QThread::finished, worker, &QObject::deleteLater);

    connect(worker, &EngineWorker::openProgress, this, &EngineService::openProgress);
    connect(worker, &EngineWorker::opened, this, [this](const LibrarySnapshot& snapshot, bool afterRebuild){
        library = snapshot;
        setState(State::Ready);
        emit libraryChanged(library);
        if(afterRebuild){
            finishIndexing(true, QString());
        }
    });
    connect(worker, &EngineWorker::openFailed, this, [this](const QString& folder, const QString& reason){
        if(indexing){
            finishIndexing(false, reason);   // The previous engine is still in place
            return;
        }
        setState(State::Failed);
        emit openFailed(folder, reason);
    });
    connect(worker, &EngineWorker::searched, this, &EngineService::searchFinished);
    connect(worker, &EngineWorker::historyChanged, this, [this](const QVector<HistoryItem>& history){
        library.history = history;
        emit historyChanged(history);
    });
    connect(worker, &EngineWorker::suggested, this, &EngineService::suggestionsReady);
    connect(worker, &EngineWorker::liveCounted, this, &EngineService::liveCountsReady);
    connect(worker, &EngineWorker::described, this, &EngineService::detailsReady);
    connect(worker, &EngineWorker::previewed, this, &EngineService::previewReady);
    connect(worker, &EngineWorker::searchesRemoved, this, &EngineService::searchesRemoved);
    connect(worker, &EngineWorker::statisticsCollected, this, &EngineService::statisticsReady);
    connect(worker, &EngineWorker::partRead, this, &EngineService::partReady);
    connect(worker, &EngineWorker::failed, this, &EngineService::errorOccurred);

    workerThread.setObjectName("Engine");
    workerThread.start();
}

EngineService::~EngineService(){
    // Both threads check this flag after every document, so closing is quick
    stopping = true;
    if(indexThread != nullptr){
        indexThread->wait();
        delete indexThread;
    }
    workerThread.quit();
    workerThread.wait();
}

bool EngineService::looksLikeLibrary(const QString& folder){
    return !folder.isEmpty()
        && (QFileInfo(folder + "/doc_list.txt").isFile() || QFileInfo(folder + "/docs/doc1_data_structures.txt").isFile());
}

void EngineService::setState(State newState){
    if(state != newState){
        state = newState;
        emit stateChanged(state);
    }
}

void EngineService::openLibrary(const QString& folder){
    if(indexing){
        return;
    }
    // Checked here so that choosing a wrong folder never writes anything into it
    if(!looksLikeLibrary(folder)){
        if(state != State::Ready){
            setState(State::Failed);
        }
        emit openFailed(folder, tr("There is no document list (doc_list.txt) in this folder."));
        return;
    }
    setState(State::Opening);
    QString cleanFolder = QDir::cleanPath(QFileInfo(folder).absoluteFilePath());
    QMetaObject::invokeMethod(worker, [this, cleanFolder]{ worker->open(cleanFolder, false); });
}

quint64 EngineService::search(const QString& query, SearchMode mode){
    quint64 id = ++lastRequestId;
    QMetaObject::invokeMethod(worker, [this, id, query, mode]{ worker->search(id, query, mode, true); });
    return id;
}

quint64 EngineService::refreshSearch(const QString& query, SearchMode mode){
    quint64 id = ++lastRequestId;
    QMetaObject::invokeMethod(worker, [this, id, query, mode]{ worker->search(id, query, mode, false); });
    return id;
}

quint64 EngineService::suggest(const QString& prefix, int maximum){
    quint64 id = ++lastRequestId;
    latestSuggestion = id;
    QMetaObject::invokeMethod(worker, [this, id, prefix, maximum]{ worker->suggest(id, prefix, maximum); });
    return id;
}

void EngineService::countLive(const QVector<int>& documentIds, const LiveQuery& query){
    quint64 id = latestSuggestion;
    QMetaObject::invokeMethod(worker, [this, id, documentIds, query]{ worker->countLive(id, documentIds, query); });
}

void EngineService::describe(const SearchOutcome& outcome, const QVector<int>& documentIds){
    QMetaObject::invokeMethod(worker, [this, id = outcome.requestId, documentIds, terms = outcome.terms, phrase = outcome.readAs == SearchMode::Phrase]{
        worker->describe(id, documentIds, terms, phrase);
    });
}

quint64 EngineService::preview(const SearchOutcome& outcome, int documentId){
    quint64 id = ++lastRequestId;
    latestPreview = id;
    QMetaObject::invokeMethod(worker, [this, id, documentId, terms = outcome.terms, phrase = outcome.readAs == SearchMode::Phrase]{
        worker->preview(id, documentId, terms, phrase);
    });
    return id;
}

void EngineService::read(int documentId, qsizetype start){
    QMetaObject::invokeMethod(worker, [this, documentId, start]{ worker->read(documentId, start); });
}

void EngineService::removeLatestSearch(){
    QMetaObject::invokeMethod(worker, [this]{ worker->removeLatestSearch(); });
}

void EngineService::clearHistory(){
    QMetaObject::invokeMethod(worker, [this]{ worker->clearHistory(); });
}

void EngineService::restoreHistory(){
    QMetaObject::invokeMethod(worker, [this]{ worker->restoreHistory(); });
}

void EngineService::requestStatistics(){
    QMetaObject::invokeMethod(worker, [this]{ worker->collectStatistics(); });
}

bool EngineService::rebuildIndex(){
    if(indexing || state != State::Ready){
        return false;
    }
    startIndexing([this](const QString& folder, IndexingResult& result){
        bool alreadyBuilt = false;
        IndexProgress progress = steadyProgress(cancelRequested, stopping, [this, &alreadyBuilt](int done, int total){
            alreadyBuilt = true;
            emit indexingProgress(done, total);
        });
        SearchEngine builder(folder.toStdString());
        // Loading already indexes everything if a document has changed on disk
        result.completed = builder.initializeSystem(progress);
        if(result.completed && !alreadyBuilt){
            result.completed = builder.rebuildIndex(progress);
        }
        if(result.completed && !builder.wasLastSaveSuccessful()){
            result.completed = false;
            result.error = tr("The new index could not be saved.");
        }
    });
    return true;
}

bool EngineService::addDocuments(const QStringList& filePaths){
    if(indexing || state != State::Ready || filePaths.isEmpty()){
        return false;
    }
    startIndexing([this, filePaths](const QString& folder, IndexingResult& result){
        AddReport& report = result.report;
        report.requested = (int)filePaths.size();
        std::vector<std::string> accepted;
        for(const QString& path : filePaths){
            QFileInfo file(path);
            if(file.isDir()){
                report.skipped.append({file.fileName(), tr("it is a folder")});
            }
            else if(file.suffix().compare("txt", Qt::CaseInsensitive) != 0){
                report.skipped.append({file.fileName(), tr("only .txt files can be added")});
            }
            else if(!holdsReadableText(path)){
                report.skipped.append({file.fileName(), tr("it isn't saved as plain UTF-8 text")});
            }
            else{
                accepted.push_back(path.toStdString());
            }
        }

        result.completed = true;
        result.changed = false;
        if(accepted.empty()){
            return;
        }
        IndexProgress progress = steadyProgress(cancelRequested, stopping, [this](int done, int total){ emit indexingProgress(done, total); });
        SearchEngine builder(folder.toStdString());
        std::vector<AddDocumentResult> outcomes;
        result.completed = builder.initializeSystem(progress) && builder.addDocuments(accepted, outcomes, progress);
        if(!result.completed){
            return;
        }
        for(size_t i = 0; i < outcomes.size(); i++){
            QString name = QFileInfo(QString::fromStdString(accepted[i])).fileName();
            if(outcomes[i] == AddDocumentResult::Added){
                report.added.append(name);
            }
            else{
                report.skipped.append({name, reasonFor(outcomes[i])});
            }
        }
        result.changed = !report.added.isEmpty();
    });
    return true;
}

// Runs the work on its own thread. When it has changed the library, the worker loads the
// finished index together with the newest history.
void EngineService::startIndexing(std::function<void(const QString&, IndexingResult&)> work){
    indexing = true;
    cancelRequested = false;
    addReport = AddReport();
    QString folder = library.folder;

    indexThread = QThread::create([this, folder, work]{
        IndexingResult result;
        QElapsedTimer timer;
        timer.start();
        try{
            work(folder, result);
        }
        catch(const std::exception& problem){
            result.completed = false;
            result.error = QString::fromLocal8Bit(problem.what());
        }
        result.milliseconds = timer.nsecsElapsed() / 1000000.0;
        QMetaObject::invokeMethod(this, [this, folder, result]{
            indexThread->wait();
            indexThread->deleteLater();
            indexThread = nullptr;
            addReport = result.report;
            if(result.completed && result.changed){
                indexingTime = result.milliseconds;
                QMetaObject::invokeMethod(worker, [this, folder]{ worker->open(folder, true); });
            }
            else{
                finishIndexing(result.completed, result.error);
            }
        });
    });
    indexThread->setObjectName("Index");
    emit indexingStarted();
    indexThread->start(QThread::LowPriority);
}

void EngineService::cancelIndexing(){
    cancelRequested = true;
}

void EngineService::finishIndexing(bool completed, const QString& error){
    indexing = false;
    if(!error.isEmpty()){
        emit errorOccurred(error);
    }
    emit indexingFinished(completed, addReport);
}

EngineService::State EngineService::getState() const{
    return state;
}

bool EngineService::isIndexing() const{
    return indexing;
}

double EngineService::lastIndexingMilliseconds() const{
    return indexingTime;
}

const LibrarySnapshot& EngineService::getLibrary() const{
    return library;
}
