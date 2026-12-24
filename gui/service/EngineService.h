#ifndef ENGINE_SERVICE_H
#define ENGINE_SERVICE_H

#include <QObject>
#include <QThread>
#include <atomic>
#include <functional>
#include <memory>
#include <vector>
#include "EngineTypes.h"

class SearchEngine;
struct HistoryEntry;

// Owns the engine and lives on the worker thread. Used only by EngineService.
class EngineWorker : public QObject{
    Q_OBJECT

private:
    std::unique_ptr<SearchEngine> engine;
    std::atomic<bool>& stopping;
    std::atomic<quint64>& latestSuggestion;
    std::atomic<quint64>& latestPreview;

    // The last removal from the history, and how many older searches stayed below it
    std::vector<HistoryEntry> removedSearches;
    int searchesBelow = 0;

    void reportHistory(int removed = 0, const QString& latest = QString());
    LibrarySnapshot makeSnapshot() const;
    ResultDetail makeDetail(int documentId, const QStringList& terms, bool phrase) const;
    DocumentPreview makePreview(int documentId, const QStringList& terms, bool phrase) const;

public:
    EngineWorker(std::atomic<bool>& stopFlag, std::atomic<quint64>& latestSuggestionId, std::atomic<quint64>& latestPreviewId);
    ~EngineWorker() override;

    void open(const QString& folder, bool afterRebuild);
    void search(quint64 requestId, const QString& query, SearchMode mode, bool record);
    void suggest(quint64 requestId, const QString& prefix, int maximum);
    void countLive(quint64 requestId, const QVector<int>& documentIds, const LiveQuery& query);
    void describe(quint64 searchId, const QVector<int>& documentIds, const QStringList& terms, bool phrase);
    void preview(quint64 requestId, int documentId, const QStringList& terms, bool phrase);
    void read(int documentId, qsizetype start);
    void removeLatestSearch();
    void clearHistory();
    void restoreHistory();
    void collectStatistics();

signals:
    void openProgress(int done, int total);
    void opened(const LibrarySnapshot& snapshot, bool afterRebuild);
    void openFailed(const QString& folder, const QString& reason);
    void searched(const SearchOutcome& outcome);
    void historyChanged(const QVector<HistoryItem>& history);
    void searchesRemoved(int count, const QString& latest);
    void statisticsCollected(const Statistics& statistics);
    void suggested(quint64 requestId, const QVector<WordSuggestion>& words);
    void liveCounted(const QHash<int, int>& matches);
    void described(quint64 searchId, const QVector<ResultDetail>& details);
    void previewed(quint64 requestId, const DocumentPreview& preview);
    void partRead(const DocumentPart& part);
    void failed(const QString& reason);
};

// The interface talks to the search engine only through this class. Every call returns
// at once and answers later with a signal, so the window never waits for the engine.
//
// Two threads do the work:
//  - the worker thread owns the engine and answers searches one after another
//  - an index thread rebuilds or adds with a second engine, so searching stays available.
//    When it is done, the worker loads the finished index and replaces its engine.
class EngineService : public QObject{
    Q_OBJECT

public:
    enum class State{
        Closed,
        Opening,
        Ready,
        Failed
    };

private:
    // Declared first: the worker holds references to these
    std::atomic<bool> stopping{false};
    std::atomic<bool> cancelRequested{false};
    std::atomic<quint64> latestSuggestion{0};
    std::atomic<quint64> latestPreview{0};

    QThread workerThread;
    EngineWorker* worker;
    QThread* indexThread = nullptr;

    State state = State::Closed;
    bool indexing = false;
    quint64 lastRequestId = 0;
    LibrarySnapshot library;
    AddReport addReport;     // Of the work in progress
    double indexingTime = -1.0;

    // The work gets its own engine and returns false if it was cancelled
    struct IndexingResult{
        bool completed = false;
        bool changed = true;     // False if the library is as before, so nothing needs loading
        QString error;
        AddReport report;
        double milliseconds = 0.0;
    };
    void startIndexing(std::function<void(const QString& folder, IndexingResult& result)> work);
    void setState(State newState);
    void finishIndexing(bool completed, const QString& error);

public:
    explicit EngineService(QObject* parent = nullptr);
    ~EngineService() override;

    // True if the folder already holds a document list, or the documents that came with the engine
    static bool looksLikeLibrary(const QString& folder);

    void openLibrary(const QString& folder);
    quint64 search(const QString& query, SearchMode mode = SearchMode::Smart);
    quint64 refreshSearch(const QString& query, SearchMode mode);   // Not added to the history
    quint64 suggest(const QString& prefix, int maximum);
    void countLive(const QVector<int>& documentIds, const LiveQuery& query);   // Belongs to the newest suggest()
    void describe(const SearchOutcome& outcome, const QVector<int>& documentIds);
    quint64 preview(const SearchOutcome& outcome, int documentId);
    void read(int documentId, qsizetype start = 0);

    void removeLatestSearch();
    void clearHistory();
    void restoreHistory();      // Undoes the last removal; newer searches stay
    void requestStatistics();

    // Both return false if the index is already being worked on or nothing is open
    bool rebuildIndex();
    bool addDocuments(const QStringList& filePaths);   // Copies the files into the library
    void cancelIndexing();

    State getState() const;
    bool isIndexing() const;
    double lastIndexingMilliseconds() const;   // Negative before the first time
    const LibrarySnapshot& getLibrary() const;

signals:
    void stateChanged(EngineService::State state);
    void openProgress(int done, int total);
    void libraryChanged(const LibrarySnapshot& library);
    void openFailed(const QString& folder, const QString& reason);

    void searchFinished(const SearchOutcome& outcome);
    void historyChanged(const QVector<HistoryItem>& history);
    void searchesRemoved(int count, const QString& latest);
    void statisticsReady(const Statistics& statistics);
    void suggestionsReady(quint64 requestId, const QVector<WordSuggestion>& words);
    void liveCountsReady(const QHash<int, int>& matches);            // Matches by document
    void detailsReady(quint64 searchId, const QVector<ResultDetail>& details);
    void previewReady(quint64 requestId, const DocumentPreview& preview);

    void indexingStarted();
    void indexingProgress(int done, int total);
    void indexingFinished(bool completed, const AddReport& report);   // Not completed: cancelled or failed
    void partReady(const DocumentPart& part);
    void errorOccurred(const QString& reason);
};

#endif
