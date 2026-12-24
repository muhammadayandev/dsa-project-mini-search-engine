// The service must give the same answers as the engine, stay out of the way of the
// calling thread, and never touch files it should not.
#include <QtTest>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <numeric>
#include "../gui/service/DisplayText.h"
#include "../gui/service/EngineService.h"
#include "../include/SearchEngine.h"
#include "regression_dump.h"

class TestEngineService : public QObject{
    Q_OBJECT

private:
    static QString copyFixture(const QTemporaryDir& folder){
        QString data = folder.path() + "/data";
        QDir().mkpath(data + "/docs");
        QDir source(QString(TEST_SOURCE_DIR) + "/fixture/data");
        for(const QString& name : source.entryList(QDir::Files)){ QFile::copy(source.filePath(name), data + "/" + name); }
        QDir docs(source.filePath("docs"));
        for(const QString& name : docs.entryList(QDir::Files)){ QFile::copy(docs.filePath(name), data + "/docs/" + name); }
        return data;
    }
    static QString makeLarge(const QTemporaryDir& folder, int documents){
        QString data = folder.path() + "/large";
        QDir().mkpath(data + "/docs");
        regression::writeSyntheticCollection(data.toStdString(), documents, 300, 20000);
        return data;
    }
    static QByteArray read(const QString& file){
        QFile f(file);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }
    static void open(EngineService& service, const QString& data){
        service.openLibrary(data);
        QTRY_COMPARE_WITH_TIMEOUT(service.getState(), EngineService::State::Ready, 60000);
    }
    static SearchOutcome ask(EngineService& service, const QString& query, SearchMode mode = SearchMode::Smart){
        QSignalSpy spy(&service, &EngineService::searchFinished);
        quint64 id = service.search(query, mode);
        if(!spy.wait(60000)){ return SearchOutcome(); }
        SearchOutcome outcome = spy.last().first().value<SearchOutcome>();
        return outcome.requestId == id ? outcome : SearchOutcome();
    }

private slots:
    void opensTheLibrary(){
        QTemporaryDir folder;
        EngineService service;
        open(service, copyFixture(folder));
        const LibrarySnapshot& library = service.getLibrary();
        QCOMPARE(library.documents.size(), 6);
        QCOMPARE(library.totalWords, 475);
        QCOMPARE(library.uniqueWords, 233);
        QCOMPARE(library.history.size(), 17);
        QCOMPARE(library.history.first().query, QString("data AND structure"));
        QCOMPARE(library.documents[3].title, QString("Heaps and priority queues"));
        QVERIFY(library.documents[3].openingText.startsWith("A heap is a complete"));
    }

    void answersMatchTheEngine(){
        QTemporaryDir folder;
        QTemporaryDir other;
        EngineService service;
        open(service, copyFixture(folder));
        SearchEngine engine(copyFixture(other).toStdString());
        engine.initializeSystem();
        for(const char* query : {"hash", "stack OR heap OR trie", "data AND structures AND search", "\"inverted index\"",
                                 "hash collision", "hash AND heap OR trie", "zzz", "!!!", "\"\""}){
            std::string mode;
            std::vector<SearchResult> expected = engine.executeSmartQuery(query, mode);
            SearchOutcome outcome = ask(service, query);
            QCOMPARE(outcome.items.size(), (qsizetype)expected.size());
            for(int i = 0; i < outcome.items.size(); i++){
                QCOMPARE(outcome.items[i].documentId, expected[i].docId);
                QCOMPARE(outcome.items[i].score, expected[i].score);
                QCOMPARE(outcome.items[i].matches, expected[i].matchCount);
            }
        }
        QCOMPARE(service.getLibrary().history.size(), engine.getHistoryStack().getSize());
    }

    void queryModes(){
        QTemporaryDir folder;
        EngineService service;
        open(service, copyFixture(folder));
        QCOMPARE(ask(service, "hash collision", SearchMode::AllWords).items.size(), 1);
        QCOMPARE(ask(service, "stack heap trie", SearchMode::AnyWord).items.size(), 4);
        QCOMPARE(ask(service, "inverted AND index", SearchMode::Phrase).items.size(), 2);
        QVERIFY(ask(service, "hash AND heap OR trie").mixesAndWithOr);
        QCOMPARE(ask(service, "hash collision").readAs, SearchMode::Phrase);
        QVERIFY(!ask(service, "  ").valid);
    }

    // The highlights must show exactly what the engine counted
    void highlightsMatchTheEnginesCounts(){
        QTemporaryDir folder;
        EngineService service;
        open(service, copyFixture(folder));
        QSignalSpy previews(&service, &EngineService::previewReady);
        for(const char* query : {"hash", "stack OR heap OR trie", "data AND structures AND search", "\"inverted index\"", "data structures", "a", "search OR in OR 1"}){
            SearchOutcome outcome = ask(service, query);
            QVERIFY(!outcome.items.isEmpty());
            QCOMPARE(outcome.details.size(), outcome.items.size());
            QCOMPARE(outcome.preview.documentId, outcome.items.first().documentId);
            for(int i = 0; i < outcome.items.size(); i++){
                previews.clear();
                quint64 id = service.preview(outcome, outcome.items[i].documentId);
                QTRY_COMPARE(previews.count(), 1);
                QCOMPARE(previews.first().first().toULongLong(), id);
                DocumentPreview preview = previews.first().at(1).value<DocumentPreview>();
                QCOMPARE(preview.marks.size(), outcome.items[i].matches);
                QCOMPARE(preview.score, outcome.items[i].score);
                double sum = 0;
                for(const ScorePart& part : preview.parts){ sum += part.score; }
                QVERIFY(qAbs(sum - preview.score) <= 0.0051);
                QVERIFY(QFileInfo(preview.filePath).isFile());
                QVERIFY(!outcome.details[i].snippetMarks.isEmpty());
                QCOMPARE(outcome.details[i].documentId, outcome.items[i].documentId);
            }
        }
    }

    void refreshingASearchIsNotRecorded(){
        QTemporaryDir folder;
        QString data = copyFixture(folder);
        EngineService service;
        open(service, data);
        SearchOutcome first = ask(service, "stack OR heap");
        QByteArray history = read(data + "/history.txt");
        for(SearchMode mode : {SearchMode::Smart, SearchMode::AllWords, SearchMode::AnyWord, SearchMode::Phrase}){
            QSignalSpy spy(&service, &EngineService::searchFinished);
            service.refreshSearch("stack OR heap", mode);
            QTRY_COMPARE(spy.count(), 1);
            QVERIFY(spy.first().first().value<SearchOutcome>().refreshed);
            if(mode == SearchMode::Smart){ QCOMPARE(spy.first().first().value<SearchOutcome>().items.size(), first.items.size()); }
        }
        QCOMPARE(read(data + "/history.txt"), history);
        QCOMPARE(service.getLibrary().history.size(), 18);
    }

    void liveCountsWhileTyping(){
        QTemporaryDir folder;
        EngineService service;
        open(service, copyFixture(folder));
        QSignalSpy spy(&service, &EngineService::liveCountsReady);
        SearchOutcome hash = ask(service, "hash");
        service.suggest("hash", 5);
        service.countLive({1, 2, 3, 4, 5, 6}, LiveQuery::read("hash "));
        QTRY_COMPARE(spy.count(), 1);
        QHash<int, int> counts = spy.first().first().value<QHash<int, int>>();
        for(const SearchItem& item : hash.items){ QCOMPARE(counts.value(item.documentId), item.matches); }
        QCOMPARE(counts.value(4), 0);
    }

    void aLongDocumentIsShortenedAroundTheMatch(){
        QTemporaryDir folder;
        QString data = copyFixture(folder);
        QFile file(data + "/docs/doc1_data_structures.txt");
        QVERIFY(file.open(QIODevice::WriteOnly));
        for(int i = 0; i < 60000; i++){ file.write(i == 40000 ? "quokka\n" : i % 12 ? "filler " : "line\n"); }
        file.close();
        EngineService service;
        open(service, data);
        SearchOutcome outcome = ask(service, "quokka");
        QCOMPARE(outcome.items.size(), 1);
        QVERIFY(outcome.preview.shortened);
        QVERIFY(outcome.preview.text.size() <= 60000);
        QCOMPARE(outcome.preview.marks.size(), 1);
        QCOMPARE(outcome.preview.text.mid(outcome.preview.marks[0].start, 6), QString("quokka"));
        QVERIFY(outcome.details[0].snippet.contains("quokka"));
    }

    void textMarks(){
        auto marked = [](const QString& text, const QStringList& terms, bool phrase){
            QStringList found;
            for(const TextMark& mark : TextMarks::find(text, terms, phrase)){ found << text.mid(mark.start, mark.length); }
            return found;
        };
        QCOMPARE(marked("Hash, hashing HASH-table", {"hash"}, false), QStringList({"Hash", "HASH"}));
        QCOMPARE(marked("inverted index. Inverted\nindex inverted, index", {"inverted", "index"}, true), QStringList({"inverted index", "Inverted", "index", "inverted, index"}));
        QCOMPARE(marked("a a a b a a", {"a", "a"}, true), QStringList({"a a", "a", "a a"}));
        QCOMPARE(marked("the end inverted", {"inverted", "index"}, true), QStringList());
        QCOMPARE(marked(QString::fromUtf8("café caf \xF0\x9F\x98\x80 caf"), {"caf"}, false), QStringList({"caf", "caf", "caf"}));   // As the engine reads it
        QCOMPARE(marked("", {"a"}, false), QStringList());
        QVERIFY(TextMarks::snippet("", {"a"}, false, 100).isEmpty());
        QString longLine = QString("word ").repeated(100) + "needle " + QString("word ").repeated(100);
        QString piece = TextMarks::snippet(longLine, {"needle"}, false, 120);
        QVERIFY(piece.startsWith(QString::fromUtf8("… ")) && piece.endsWith(QString::fromUtf8(" …")) && piece.contains("needle") && piece.size() < 130);
        QVERIFY(TextMarks::snippet(QString("x").repeated(5000) + " needle", {"needle"}, false, 120).contains("needle"));
        QCOMPARE(LiveQuery::read("Hash AND ta").words, QStringList({"hash", "ta"}));
        QCOMPARE(LiveQuery::read("Hash AND ta").prefix, QString("ta"));
        QCOMPARE(LiveQuery::read("hash OR").prefix, QString());
        QCOMPARE(LiveQuery::read("hash ").prefix, QString());
        QVERIFY(LiveQuery::read("").words.isEmpty() && LiveQuery::read("\"").prefix.isEmpty());
    }

    void onlyTheNewestSuggestionIsAnswered(){
        QTemporaryDir folder;
        EngineService service;
        open(service, copyFixture(folder));
        QSignalSpy spy(&service, &EngineService::suggestionsReady);
        quint64 last = 0;
        for(const char* prefix : {"h", "he", "hea"}){ last = service.suggest(prefix, 5); }
        QTRY_VERIFY(!spy.isEmpty() && spy.last().first().toULongLong() == last);
        QVector<WordSuggestion> words = spy.last().at(1).value<QVector<WordSuggestion>>();
        QCOMPARE(words.size(), 2);
        QCOMPARE(words[0].word, QString("heap"));
        QCOMPARE(words[0].documents, 2);
    }

    void aWrongFolderIsRefusedAndNotTouched(){
        QTemporaryDir folder;
        QDir().mkpath(folder.path() + "/photos/docs");
        EngineService service;
        QSignalSpy spy(&service, &EngineService::openFailed);
        service.openLibrary(folder.path() + "/photos");
        QCOMPARE(spy.count(), 1);
        QCOMPARE(service.getState(), EngineService::State::Failed);
        QCOMPARE(QDir(folder.path() + "/photos").entryList(QDir::Files).size(), 0);
        // An open library stays open if another folder turns out to be wrong
        open(service, copyFixture(folder));
        service.openLibrary(folder.path() + "/photos");
        QCOMPARE(service.getState(), EngineService::State::Ready);
        QCOMPARE(ask(service, "hash").items.size(), 2);
    }

    void openingKeepsTheOriginalFiles(){
        QTemporaryDir folder;
        QString data = copyFixture(folder);
        QByteArray index = read(data + "/index.dat"), history = read(data + "/history.txt"), list = read(data + "/doc_list.txt");
        {
            EngineService service;
            open(service, data);
        }
        QCOMPARE(read(data + "/index.dat"), index);
        QCOMPARE(read(data + "/history.txt"), history);
        QCOMPARE(read(data + "/doc_list.txt"), list);
    }

    void theCallingThreadStaysFree(){
        QTemporaryDir folder;
        EngineService service;
        QString data = makeLarge(folder, 1500);
        QElapsedTimer gap;
        qint64 longest = 0;
        QTimer heartbeat;
        connect(&heartbeat, &QTimer::timeout, this, [&]{ longest = qMax(longest, gap.restart()); });
        QSignalSpy progress(&service, &EngineService::openProgress);
        gap.start();
        heartbeat.start(5);
        QElapsedTimer total;
        total.start();
        service.openLibrary(data);
        QTRY_COMPARE_WITH_TIMEOUT(service.getState(), EngineService::State::Ready, 60000);
        qInfo("opened 1500 documents in %lld ms, longest pause of the interface thread %lld ms", total.elapsed(), longest);
        QVERIFY(progress.count() > 3);
        QVERIFY(longest < 150);
    }

    void searchingWorksDuringARebuildAndNoHistoryIsLost(){
        QTemporaryDir folder;
        EngineService service;
        QString data = makeLarge(folder, 1200);
        open(service, data);
        QSignalSpy finished(&service, &EngineService::indexingFinished);
        QSignalSpy progress(&service, &EngineService::indexingProgress);
        QVERIFY(service.rebuildIndex());
        QVERIFY(!service.rebuildIndex());
        QTRY_VERIFY_WITH_TIMEOUT(progress.count() > 0, 60000);
        SearchOutcome outcome = ask(service, "w1 OR w2");
        QVERIFY(service.isIndexing());
        QVERIFY(outcome.items.size() > 10);
        QTRY_COMPARE_WITH_TIMEOUT(finished.count(), 1, 60000);
        QCOMPARE(finished.first().first().toBool(), true);
        QCOMPARE(service.getLibrary().history.size(), 1);
        ask(service, "w3");
        QCOMPARE(service.getLibrary().history.size(), 2);
        QCOMPARE(read(data + "/history.txt").count('\n'), 2);
    }

    void aRebuildPicksUpEdits(){
        QTemporaryDir folder;
        QString data = copyFixture(folder);
        EngineService service;
        open(service, data);
        QCOMPARE(ask(service, "quokka").items.size(), 0);
        QFile file(data + "/docs/doc1_data_structures.txt");
        QVERIFY(file.open(QIODevice::Append));
        file.write("\nquokka\n");
        file.close();
        QSignalSpy finished(&service, &EngineService::indexingFinished);
        QSignalSpy progress(&service, &EngineService::indexingProgress);
        service.rebuildIndex();
        QTRY_COMPARE_WITH_TIMEOUT(finished.count(), 1, 60000);
        QCOMPARE(progress.last().at(0).toInt(), 6);
        QCOMPARE(service.getLibrary().totalWords, 476);
        QCOMPARE(ask(service, "quokka").items.size(), 1);
    }

    void aCancelledRebuildKeepsEverything(){
        QTemporaryDir folder;
        QString data = makeLarge(folder, 1500);
        EngineService service;
        open(service, data);
        QByteArray index = read(data + "/index.dat");
        QSignalSpy finished(&service, &EngineService::indexingFinished);
        QSignalSpy progress(&service, &EngineService::indexingProgress);
        service.rebuildIndex();
        QTRY_VERIFY_WITH_TIMEOUT(progress.count() > 0, 60000);
        service.cancelIndexing();
        QTRY_COMPARE_WITH_TIMEOUT(finished.count(), 1, 60000);
        QCOMPARE(finished.first().first().toBool(), false);
        QVERIFY(!service.isIndexing());
        QCOMPARE(read(data + "/index.dat"), index);
        QVERIFY(ask(service, "w1").items.size() > 0);
        QVERIFY(service.rebuildIndex());
    }

    static void writeFile(const QString& path, const QByteArray& text){
        QDir().mkpath(QFileInfo(path).path());
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(text);
    }

    void addingSeveralFiles(){
        QTemporaryDir folder;
        QString data = copyFixture(folder);
        QString outside = folder.path() + "/outside/";
        writeFile(outside + "zebra_notes.txt", "zebra stripes");
        writeFile(outside + "UPPER.TXT", "zebra again");
        writeFile(outside + "doc2_hash_tables.txt", "another text");
        writeFile(outside + "picture.png", "png");
        writeFile(outside + "unicode.txt", QByteArray("\xFF\xFEz\0e\0", 6));
        writeFile(outside + "empty.txt", "");
        EngineService service;
        open(service, data);
        ask(service, "heap");
        QSignalSpy finished(&service, &EngineService::indexingFinished);
        QVERIFY(service.addDocuments({outside + "zebra_notes.txt", outside + "UPPER.TXT", outside + "doc2_hash_tables.txt", outside + "picture.png",
            outside + "unicode.txt", outside + "missing.txt", folder.path() + "/outside", outside + "empty.txt"}));
        QVERIFY(!service.addDocuments({outside + "zebra_notes.txt"}));
        QTRY_COMPARE_WITH_TIMEOUT(finished.count(), 1, 60000);
        QVERIFY(finished.first().at(0).toBool());
        AddReport report = finished.first().at(1).value<AddReport>();
        QCOMPARE(report.requested, 8);
        QCOMPARE(report.added, QStringList({"zebra_notes.txt", "UPPER.TXT", "empty.txt"}));
        QCOMPARE(report.skipped.size(), 5);
        for(const SkippedFile& file : report.skipped){ QVERIFY(!file.fileName.isEmpty() && !file.reason.isEmpty()); }
        QCOMPARE(service.getLibrary().documents.size(), 9);
        QCOMPARE(service.getLibrary().documents[6].bytes, 13);
        QCOMPARE(service.getLibrary().history.size(), 18);
        QCOMPARE(ask(service, "zebra").items.size(), 2);
        QCOMPARE(read(outside + "zebra_notes.txt"), QByteArray("zebra stripes"));
        EngineService again;
        open(again, data);
        QCOMPARE(again.getLibrary().documents.size(), 9);
    }

    void addingNothingUsefulChangesNothing(){
        QTemporaryDir folder;
        QString data = copyFixture(folder);
        writeFile(folder.path() + "/a.doc", "x");
        EngineService service;
        open(service, data);
        QByteArray list = read(data + "/doc_list.txt"), index = read(data + "/index.dat");
        QSignalSpy finished(&service, &EngineService::indexingFinished);
        QSignalSpy changed(&service, &EngineService::libraryChanged);
        QVERIFY(service.addDocuments({folder.path() + "/a.doc", data + "/docs/doc1_data_structures.txt"}));
        QTRY_COMPARE(finished.count(), 1);
        QCOMPARE(finished.first().at(1).value<AddReport>().skipped.size(), 2);
        QCOMPARE(changed.count(), 0);
        QCOMPARE(read(data + "/doc_list.txt"), list);
        QCOMPARE(read(data + "/index.dat"), index);
        QVERIFY(!service.isIndexing());
    }

    void aCancelledAddLeavesNoTrace(){
        QTemporaryDir folder;
        QString data = makeLarge(folder, 1500);
        writeFile(folder.path() + "/zebra.txt", "zebra");
        EngineService service;
        open(service, data);
        QByteArray list = read(data + "/doc_list.txt"), index = read(data + "/index.dat");
        QSignalSpy finished(&service, &EngineService::indexingFinished);
        QSignalSpy progress(&service, &EngineService::indexingProgress);
        QVERIFY(service.addDocuments({folder.path() + "/zebra.txt"}));
        QTRY_VERIFY_WITH_TIMEOUT(progress.count() > 0, 60000);
        QVERIFY(ask(service, "w1").items.size() > 0);   // Searching goes on meanwhile
        service.cancelIndexing();
        QTRY_COMPARE_WITH_TIMEOUT(finished.count(), 1, 60000);
        QVERIFY(!finished.first().at(0).toBool());
        QVERIFY(!QFile::exists(data + "/docs/zebra.txt"));
        QCOMPARE(read(data + "/doc_list.txt"), list);
        QCOMPARE(read(data + "/index.dat"), index);
    }

    void removingSearchesCanBeUndone(){
        QTemporaryDir folder;
        QString data = copyFixture(folder);
        EngineService service;
        open(service, data);
        ask(service, "heap");
        const QByteArray full = read(data + "/history.txt");
        QSignalSpy removed(&service, &EngineService::searchesRemoved);
        QTRY_COMPARE(service.getLibrary().history.size(), 18);
        service.removeLatestSearch();
        QTRY_COMPARE(removed.count(), 1);
        QCOMPARE(removed.first().at(1).toString(), QString("heap"));
        QVERIFY(read(data + "/history.txt") != full);
        QCOMPARE(service.getLibrary().history.size(), 17);
        service.restoreHistory();
        QTRY_COMPARE(service.getLibrary().history.size(), 18);
        QCOMPARE(read(data + "/history.txt"), full);
        service.restoreHistory();   // Nothing left to undo
        service.clearHistory();
        QTRY_COMPARE(removed.count(), 2);
        QCOMPARE(removed.last().at(0).toInt(), 18);
        QCOMPARE(read(data + "/history.txt"), QByteArray());

        // A rebuild and a search in between do not get lost
        QSignalSpy finished(&service, &EngineService::indexingFinished);
        service.rebuildIndex();
        QTRY_COMPARE(finished.count(), 1);
        QVERIFY(service.lastIndexingMilliseconds() > 0);
        ask(service, "trie");
        service.restoreHistory();
        QTRY_COMPARE(service.getLibrary().history.size(), 19);
        QCOMPARE(service.getLibrary().history[0].query, QString("trie"));
        QCOMPARE(service.getLibrary().history[1].query, QString("heap"));
        QVERIFY(read(data + "/history.txt").startsWith(full));

        // Undoing never carries searches into another library
        service.removeLatestSearch();
        QTemporaryDir other;
        open(service, copyFixture(other));
        QTRY_VERIFY(service.getLibrary().folder.startsWith(other.path()));
        service.restoreHistory();
        QTest::qWait(50);
        QCOMPARE(service.getLibrary().history.size(), 17);
    }

    void statisticsComeFromTheEngine(){
        QTemporaryDir folder;
        EngineService service;
        open(service, copyFixture(folder));
        QSignalSpy ready(&service, &EngineService::statisticsReady);
        service.requestStatistics();
        QTRY_COMPARE(ready.count(), 1);
        Statistics s = ready.first().first().value<Statistics>();
        QCOMPARE(s.frequentWords.size(), 10);
        QCOMPARE(s.frequentLongWords.size(), 10);
        QCOMPARE(std::accumulate(s.spread.begin(), s.spread.end(), 0), service.getLibrary().uniqueWords);
        for(const WordCount& word : s.frequentLongWords){
            QVERIFY(word.word.size() >= 4);
            QCOMPARE(ask(service, word.word).items.size(), word.documents);
        }
    }

    void listedButUnreadableFilesAreNamed(){
        QTemporaryDir folder;
        QString data = copyFixture(folder);
        QFile::remove(data + "/docs/doc3_trees_and_tries.txt");
        EngineService service;
        open(service, data);
        QCOMPARE(service.getLibrary().documents.size(), 5);
        QCOMPARE(service.getLibrary().unreadable, QStringList({"doc3_trees_and_tries.txt"}));
    }

    void readingALongDocumentInParts(){
        QTemporaryDir folder;
        QString data = copyFixture(folder);
        QByteArray text;
        for(int i = 0; i < 30000; i++){ text += i % 11 ? "word" + QByteArray::number(i) + " " : QByteArray("line\r\n"); }
        writeFile(data + "/docs/doc1_data_structures.txt", text);
        EngineService service;
        open(service, data);
        QSignalSpy parts(&service, &EngineService::partReady);
        QString whole;
        for(int i = 0; i < 100; i++){
            service.read(1, whole.size());
            QTRY_COMPARE(parts.count(), i + 1);
            DocumentPart part = parts.last().first().value<DocumentPart>();
            QCOMPARE(part.start, whole.size());
            whole += part.text;
            if(part.isLast){ break; }
        }
        QVERIFY(parts.count() > 2);
        QCOMPARE(whole, QString::fromUtf8(text).remove('\r').chopped(text.endsWith('\n') ? 1 : 0));
        parts.clear();
        service.read(99);
        QTRY_COMPARE(parts.count(), 1);
        QVERIFY(parts.last().first().value<DocumentPart>().text.isEmpty() && parts.last().first().value<DocumentPart>().isLast);
    }

    void closingDuringWorkIsQuick(){
        QTemporaryDir folder;
        QString data = makeLarge(folder, 2500);
        QElapsedTimer timer;
        {
            EngineService service;
            QSignalSpy progress(&service, &EngineService::openProgress);
            service.openLibrary(data);
            QTRY_VERIFY_WITH_TIMEOUT(progress.count() > 0, 60000);
            timer.start();
        }
        qInfo("closed while opening in %lld ms", timer.elapsed());
        QVERIFY(timer.elapsed() < 1500);
    }

    void readableTitles_data(){
        QTest::addColumn<QString>("file");
        QTest::addColumn<QString>("title");
        QTest::newRow("numbered") << "doc4_heaps_and_priority_queues.txt" << "Heaps and priority queues";
        QTest::newRow("plain") << "my notes.txt" << "My notes";
        QTest::newRow("dots") << "v1.2_plan.txt" << "V1.2 plan";
        QTest::newRow("only a number") << "doc4.txt" << "Doc4";
        QTest::newRow("empty name") << "doc1_.txt" << "doc1_.txt";
        QTest::newRow("hidden") << ".txt" << ".txt";
    }
    void readableTitles(){
        QFETCH(QString, file);
        QFETCH(QString, title);
        QCOMPARE(DisplayText::titleFromFileName(file), title);
    }
};

QTEST_GUILESS_MAIN(TestEngineService)
#include "test_engine_service.moc"
