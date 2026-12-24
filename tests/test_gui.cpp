// Drives the real window with a copy of the sample library
#include <QtTest>
#include <QAccessible>
#include <QElapsedTimer>
#include <QMimeData>
#include <QTemporaryDir>
#include <cmath>
#include "../gui/MainWindow.h"
#include "../gui/pages/HistoryPage.h"
#include "../gui/pages/HomePage.h"
#include "../gui/pages/LibraryPage.h"
#include "../gui/pages/ResultsPage.h"
#include "../gui/pages/SettingsPage.h"
#include "../gui/pages/StatisticsPage.h"
#include "../gui/service/DisplayText.h"
#include "../gui/theme/Theme.h"
#include "../gui/theme/Type.h"
#include "../gui/platform/FileActions.h"
#include "../gui/widgets/BarChart.h"
#include "../gui/widgets/ChoiceButton.h"
#include "../gui/widgets/DocumentList.h"
#include "../gui/widgets/DocumentShelf.h"
#include "../gui/widgets/DropOverlay.h"
#include "../gui/widgets/HistoryList.h"
#include "../gui/widgets/Label.h"
#include "../gui/widgets/Notice.h"
#include "../gui/widgets/PageStack.h"
#include "../gui/widgets/PreviewPane.h"
#include "../gui/widgets/ResultsList.h"
#include "../gui/widgets/SearchField.h"
#include "../gui/widgets/SegmentedControl.h"
#include "../gui/widgets/SuggestionList.h"
#include "../gui/widgets/Switch.h"
#include "../gui/widgets/TextField.h"
#include "../gui/widgets/Toast.h"
#include "regression_dump.h"

class PaintCounter : public QObject{
public:
    int paints = 0;
    bool eventFilter(QObject*, QEvent* event) override{
        paints += event->type() == QEvent::Paint ? 1 : 0;
        return false;
    }
};

class TestGui : public QObject{
    Q_OBJECT

private:
    QTemporaryDir* folder = nullptr;
    MainWindow* window = nullptr;

    QString data() const{ return folder->path() + "/data"; }
    template<typename T> T* find() const{ return window->findChild<T*>(); }
    NavigationItem* item(Section section) const{ return find<Sidebar>()->findChildren<NavigationItem*>()[(int)section]; }
    void go(Section section) const{ QTest::mouseClick(item(section), Qt::LeftButton); }
    static Button* button(QWidget* parent, const QString& text){
        for(Button* b : parent->findChildren<Button*>()){ if(b->text() == text){ return b; } }
        return nullptr;
    }
    void openWindow(){
        window = new MainWindow(true);
        window->resize(1280, 800);
        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window));
    }
    LibraryPage* library() const{ return find<LibraryPage>(); }
    QString write(const QString& name, const QByteArray& text) const{
        QString path = folder->path() + "/outside/" + name;
        QDir().mkpath(QFileInfo(path).path());
        QFile file(path);
        if(file.open(QIODevice::WriteOnly)){ file.write(text); }
        return path;
    }
    // Returns what the system is told to do with the files
    Qt::DropAction drop(const QStringList& paths, QString* message = nullptr) const{
        QMimeData data;
        QList<QUrl> urls;
        for(const QString& path : paths){ urls << QUrl::fromLocalFile(path); }
        data.setUrls(urls);
        QDragEnterEvent enter(QPointF(600, 300), Qt::CopyAction | Qt::MoveAction, &data, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(window, &enter);
        if(message != nullptr){ *message = find<DropOverlay>()->currentMessage(); }
        QDropEvent event(QPointF(600, 300), Qt::CopyAction | Qt::MoveAction, &data, Qt::LeftButton, Qt::NoModifier);
        event.setDropAction(Qt::MoveAction);
        QCoreApplication::sendEvent(window, &event);
        return event.dropAction();
    }
    void waitUntilAdded(const QSignalSpy& finished) const{
        QTRY_COMPARE_WITH_TIMEOUT(finished.count(), 1, 60000);
        QCoreApplication::processEvents();
    }
    ResultsPage* results() const{ return find<ResultsPage>(); }
    SearchField* homeField() const{ return find<HomePage>()->searchField(); }
    static QLineEdit* edit(SearchField* field){ return field->findChild<QLineEdit*>(); }
    ChoiceButton* choice(const QString& name) const{
        for(ChoiceButton* c : results()->findChildren<ChoiceButton*>()){ if(c->accessibleName().startsWith(name)){ return c; } }
        return nullptr;
    }
    // Read as text, because Windows ends lines differently
    QByteArray historyFile() const{
        QFile file(data() + "/history.txt");
        return file.open(QIODevice::ReadOnly | QIODevice::Text) ? file.readAll() : QByteArray();
    }
    void typeInto(SearchField* field, const QString& text) const{
        window->activateWindow();
        field->focusField();
        edit(field)->selectAll();
        QTest::keyClicks(edit(field), text);
    }
    void search(const QString& query) const{
        QSignalSpy finished(&window->engineService(), &EngineService::searchFinished);
        SearchField* field = results()->isVisible() ? results()->searchField() : homeField();
        typeInto(field, query);
        QTest::keyClick(edit(field), Qt::Key_Return);
        QTRY_COMPARE(finished.count(), 1);
    }
    QStringList titles() const{
        QStringList list;
        ResultsModel* model = results()->resultsList()->resultsModel();
        for(int i = 0; i < model->rowCount(); i++){ list << model->row(i).item.title; }
        return list;
    }
    static qreal luminance(const QColor& c){
        auto f = [](qreal v){ return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
        return 0.2126 * f(c.redF()) + 0.7152 * f(c.greenF()) + 0.0722 * f(c.blueF());
    }
    static QColor over(const QColor& top, const QColor& below){
        qreal a = top.alphaF();
        return QColor::fromRgbF(top.redF() * a + below.redF() * (1 - a), top.greenF() * a + below.greenF() * (1 - a), top.blueF() * a + below.blueF() * (1 - a));
    }
    static qreal contrast(const QColor& text, const QColor& background){
        qreal a = luminance(text), b = luminance(background);
        return (qMax(a, b) + 0.05) / (qMin(a, b) + 0.05);
    }

private slots:
    void initTestCase(){
        QCoreApplication::setOrganizationName("MiniSearchEngineTests");
        QCoreApplication::setApplicationName("Mini Search Engine");
        QCoreApplication::setApplicationVersion("test");
        QVERIFY(Type::loadFonts());
    }

    void init(){
        folder = new QTemporaryDir();
        // Never touch the real settings of whoever runs the tests
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, folder->path() + "/settings");
        QDir().mkpath(data() + "/docs");
        for(const char* part : {"", "/docs"}){
            QDir source(QString(TEST_SOURCE_DIR) + "/fixture/data" + part);
            for(const QString& name : source.entryList(QDir::Files)){ QVERIFY(QFile::copy(source.filePath(name), data() + part + "/" + name)); }
        }
        Theme::instance().setMode(ThemeMode::Light);
        Motion::setMode(MotionMode::Full);
        openWindow();
        window->openLibrary(data(), false);
        QTRY_COMPARE(window->engineService().getState(), EngineService::State::Ready);
    }

    void cleanup(){
        delete window;
        window = nullptr;
        delete folder;
    }

    void showsRealData(){
        QCOMPARE(find<Sidebar>()->status(), QString("Index up to date"));
        int cards = 0;
        for(DocumentCard* card : window->findChildren<DocumentCard*>()){ cards += card->isVisible() ? 1 : 0; }
        QCOMPARE(cards, 6);
        QStringList recent;
        for(RecentItem* entry : window->findChildren<RecentItem*>()){ recent << entry->text(); }
        QCOMPARE(recent, QStringList({"data AND structure", "hash", "heap", "\"data structures\"", "\"inverted index\""}));
        QCOMPARE(find<LibraryPage>()->factsText(), QString("6 documents, 475 words"));
    }

    void navigationGlidesAndSwitchesPages(){
        go(Section::Settings);
        QCOMPARE(window->currentSection(), Section::Settings);
        qreal start = find<Sidebar>()->pillPosition();
        QVERIFY(start < 144);
        QVERIFY(find<PageStack>()->isMoving());
        QTRY_COMPARE(find<Sidebar>()->pillPosition(), 144.0);
        QTRY_VERIFY(!find<PageStack>()->isMoving());
        QVERIFY(find<SettingsPage>()->isVisible());
        QVERIFY(!find<HomePage>()->isVisible());
    }

    void quickClickingEndsOnTheLastSection(){
        for(int round = 0; round < 6; round++){
            for(Section s : {Section::Library, Section::History, Section::Settings, Section::Search, Section::Statistics}){
                go(s);
                QTest::qWait(12);
            }
        }
        QTRY_COMPARE(find<Sidebar>()->pillPosition(), 108.0);
        QTRY_VERIFY(!find<PageStack>()->isMoving());
        QCOMPARE(window->currentSection(), Section::Statistics);
        int visible = 0;
        for(QObject* page : find<PageStack>()->children()){
            QWidget* w = qobject_cast<QWidget*>(page);
            visible += w != nullptr && w->isVisible() && w->height() > 400 ? 1 : 0;
        }
        QCOMPARE(visible, 1);
    }

    void reducedMotionJumpsToTheEnd(){
        Motion::setMode(MotionMode::Reduced);
        go(Section::History);
        QCOMPARE(find<Sidebar>()->pillPosition(), 72.0);
        QVERIFY(!find<PageStack>()->isMoving());
        find<SearchField>()->focusField();
        Theme::instance().setMode(ThemeMode::Dark);
        QVERIFY(Theme::instance().isDark());
    }

    void searchFieldHalo(){
        SearchField* field = find<SearchField>();
        QCOMPARE(field->focusProgress(), 0.0);
        window->activateWindow();
        field->focusField();
        QTRY_COMPARE(field->focusProgress(), 1.0);
        find<Sidebar>()->findChildren<NavigationItem*>()[0]->setFocus();
        QTRY_COMPARE(field->focusProgress(), 0.0);
    }



    void searchingShowsTheEnginesResults(){
        search("stack OR heap OR trie");
        QVERIFY(results()->isVisible());
        QCOMPARE(window->currentSection(), Section::Search);
        QCOMPARE(titles(), QStringList({"Heaps and priority queues", "Trees and tries", "Data structures", "Sorting and searching"}));
        QCOMPARE(results()->countText(), QString("4 documents"));
        QCOMPARE(results()->readAsText(), QString("matched as any word"));
        QCOMPARE(results()->previewPane()->preview().title, QString("Heaps and priority queues"));
        QCOMPARE(results()->previewPane()->preview().marks.size(), 5);
        QCOMPARE(results()->previewPane()->textView()->toPlainText(), results()->previewPane()->preview().text);
        QVERIFY(historyFile().contains("stack OR heap OR trie"));
        QCOMPARE(window->findChildren<RecentItem*>()[0]->text(), QString("stack OR heap OR trie"));
        QTRY_COMPARE(results()->resultsList()->arrivalOf(3), 1.0);
    }

    // The marker colour must really be on the screen, in the list and in the preview
    void matchesAreVisiblyMarked(){
        search("heap");
        QTRY_VERIFY(!find<PageStack>()->isMoving());
        QTest::qWait(700);
        auto marked = [](QWidget* w){
            QImage image = w->grab().toImage();
            int pixels = 0;
            for(int y = 0; y < image.height(); y++){ for(int x = 0; x < image.width(); x++){ pixels += image.pixelColor(x, y) == Theme::colors().marker; } }
            return pixels;
        };
        QVERIFY(marked(results()->resultsList()->viewport()) > 1000);
        QVERIFY(marked(results()->previewPane()->textView()->viewport()) > 1500);
    }

    void examplesAndRecentSearchesRun(){
        QSignalSpy finished(&window->engineService(), &EngineService::searchFinished);
        QTest::mouseClick(window->findChildren<ExampleRow*>()[1], Qt::LeftButton);
        QTRY_COMPARE(finished.count(), 1);
        QCOMPARE(edit(results()->searchField())->text(), QString("hash AND table"));
        go(Section::Settings);
        QTest::mouseClick(window->findChildren<RecentItem*>()[1], Qt::LeftButton);
        QTRY_COMPARE(finished.count(), 2);
        QCOMPARE(results()->currentOutcome().query, QString("data AND structure"));
        QVERIFY(results()->isVisible());
        QCOMPARE(find<Sidebar>()->pillPosition() < 144.0, true);
    }

    void onlySearchesReachTheHistory(){
        QByteArray before = historyFile();
        typeInto(homeField(), "hash");
        QTest::qWait(150);
        QCOMPARE(historyFile(), before);
        search("!!!");
        QVERIFY(!results()->isVisible());
        QCOMPARE(find<Toast>()->currentMessage(), QString("Type at least one letter or number"));
        QTest::keyClicks(edit(homeField()), "   ");
        QCOMPARE(historyFile(), before);
        search("data OR search");
        QByteArray after = historyFile();
        QCOMPARE(after.count('\n'), before.count('\n') + 1);
        choice("Sort by")->choose(3);
        button(results(), "Filter")->click();
        results()->findChild<TextField*>()->setText("tr");
        results()->resultsList()->selectDocument(0);
        QTest::qWait(100);
        QCOMPARE(historyFile(), after);
    }

    void matchModes(){
        search("hash collision");
        QCOMPARE(results()->resultsList()->count(), 0);
        QSignalSpy finished(&window->engineService(), &EngineService::searchFinished);
        QList<QAbstractButton*> modes = results()->findChild<SegmentedControl*>()->findChildren<QAbstractButton*>();
        const int expected[] = {0, 1, 2, 0};
        for(int mode : {1, 2, 3, 0}){
            finished.clear();
            QTest::mouseClick(modes[mode], Qt::LeftButton);
            QTRY_COMPARE(finished.count(), 1);
            QCOMPARE((int)results()->chosenMode(), mode);
            QCOMPARE(results()->resultsList()->count(), expected[mode]);
            QTest::qWait(30);
            QCOMPARE(finished.count(), 1);   // Showing the answer must not start another search
        }
        // The empty result offers the other way
        QTest::mouseClick(button(results(), "Match all words instead"), Qt::LeftButton);
        QTRY_COMPARE(titles(), QStringList({"Hash tables"}));
        QCOMPARE(results()->currentOutcome().query, QString("hash AND collision"));
    }

    void sortingAndFiltering(){
        search("data OR search");
        const SearchOutcome outcome = results()->currentOutcome();
        const QStringList ranked = titles();
        QCOMPARE(ranked.size(), 6);
        ResultsModel* model = results()->resultsList()->resultsModel();
        int chosen = model->row(2).item.documentId;
        results()->resultsList()->selectDocument(chosen);

        choice("Sort by")->choose(1);
        for(int i = 1; i < 6; i++){ QVERIFY(model->row(i - 1).item.matches >= model->row(i).item.matches); }
        choice("Sort by")->choose(2);
        for(int i = 1; i < 6; i++){ QVERIFY(model->row(i - 1).item.words >= model->row(i).item.words); }
        choice("Sort by")->choose(3);
        QStringList byName = ranked;
        byName.sort();
        QCOMPARE(titles(), byName);
        QCOMPARE(results()->resultsList()->currentDocument(), chosen);   // The selection stays on its document
        choice("Sort by")->choose(0);
        QCOMPARE(titles(), ranked);

        QTest::mouseClick(button(results(), "Filter"), Qt::LeftButton);
        TextField* name = results()->findChild<TextField*>();
        QTest::keyClicks(name, "TRIES");
        QCOMPARE(titles(), QStringList({"Trees and tries"}));
        QCOMPARE(results()->countText(), QString("1 of 6 documents"));
        QTRY_COMPARE(results()->previewPane()->preview().title, QString("Trees and tries"));
        QTest::keyClicks(name, "zzz");
        QCOMPARE(results()->resultsList()->count(), 0);
        QVERIFY(!results()->previewPane()->isVisible());
        name->clear();
        choice("Minimum matches")->choose(2);
        for(int i = 0; i < model->rowCount(); i++){ QVERIFY(model->row(i).item.matches >= 5); }
        QTest::mouseClick(button(results(), "Filter"), Qt::LeftButton);
        QCOMPARE(titles(), ranked);   // Closing the filters removes them
    }

    void theSortMenuOpens(){
        search("data");
        QTimer::singleShot(100, this, []{
            QWidget* menu = QApplication::activePopupWidget();
            if(menu != nullptr){ QTest::keyClick(menu, Qt::Key_Down); QTest::keyClick(menu, Qt::Key_Return); }
        });
        QTest::mouseClick(choice("Sort by"), Qt::LeftButton);
        QTRY_COMPARE(choice("Sort by")->selectedIndex(), 1);
    }

    void suggestionsWithTheKeyboard(){
        const SuggestionList* list = homeField()->suggestionList();
        typeInto(homeField(), "stack OR hea");
        QTRY_VERIFY(list->isOpen());
        QCOMPARE(list->count(), 2);
        QTest::keyClick(edit(homeField()), Qt::Key_Escape);
        QVERIFY(!list->isOpen());
        QTest::keyClicks(edit(homeField()), "p");
        QTRY_VERIFY(list->isOpen());
        QTest::keyClick(edit(homeField()), Qt::Key_Down);
        QTest::keyClick(edit(homeField()), Qt::Key_Down);
        QCOMPARE(list->currentWord(), QString("heapify"));
        QTest::keyClick(edit(homeField()), Qt::Key_Down);
        QCOMPARE(list->currentWord(), QString());
        QTest::keyClick(edit(homeField()), Qt::Key_Up);
        QTest::keyClick(edit(homeField()), Qt::Key_Return);
        QTRY_VERIFY(results()->isVisible());
        QCOMPARE(results()->currentOutcome().query, QString("stack OR heapify"));
        QTest::qWait(100);
        QVERIFY(!results()->searchField()->suggestionList()->isOpen());
    }

    void aSuggestionForOlderTextIsNeverUsed(){
        typeInto(homeField(), "stack OR hea");
        QTRY_VERIFY(homeField()->suggestionList()->isOpen());
        QTest::keyClick(edit(homeField()), Qt::Key_Down);
        QTest::keyClicks(edit(homeField()), "p OR trie");   // No time for new suggestions to arrive
        QTest::keyClick(edit(homeField()), Qt::Key_Return);
        QTRY_VERIFY(results()->isVisible());
        QCOMPARE(results()->currentOutcome().query, QString("stack OR heap OR trie"));
    }

    void clickingASuggestion(){
        search("hash");
        SearchField* field = results()->searchField();
        typeInto(field, "inver");
        QTRY_VERIFY(field->suggestionList()->isOpen());
        QTest::mouseClick(const_cast<SuggestionList*>(field->suggestionList()), Qt::LeftButton, Qt::NoModifier, field->suggestionList()->rowCentre(0));
        QTRY_COMPARE(results()->currentOutcome().query, QString("inverse"));
    }

    void documentsLightUpWhileTyping(){
        QList<DocumentCard*> cards = window->findChildren<DocumentCard*>();
        typeInto(homeField(), "heap");
        QTRY_COMPARE(cards[3]->liveMatches(), 5);
        QCOMPARE(cards[1]->liveMatches(), 0);
        edit(homeField())->selectAll();
        QTest::keyClick(edit(homeField()), Qt::Key_Delete);
        QTest::qWait(100);
        QCOMPARE(cards[3]->liveMatches(), -1);
    }

    void arrowKeysMoveThroughTheResults(){
        search("data OR search");
        QTest::keyClick(edit(results()->searchField()), Qt::Key_Down);
        ResultsList* list = results()->resultsList();
        QVERIFY(list->hasFocus());
        for(int row = 1; row < 6; row++){
            QTest::keyClick(list, Qt::Key_Down);
            QCOMPARE(list->currentIndex().row(), row);
        }
        QTRY_COMPARE(results()->previewPane()->preview().documentId, list->currentDocument());
        QCOMPARE(results()->previewPane()->preview().score, list->resultsModel()->row(5).item.score);
    }

    void returningToTheResultsAndStartingAfresh(){
        search("heap");
        go(Section::Library);
        go(Section::Search);
        QVERIFY(results()->isVisible());
        QCOMPARE(results()->resultsList()->count(), 2);
        go(Section::Search);
        QVERIFY(find<HomePage>()->isVisible());
        QCOMPARE(homeField()->text(), QString());
        QVERIFY(!results()->isInUse());
        search("trie");
        QTest::mouseClick(results()->searchField()->findChild<Button*>(), Qt::LeftButton);
        QVERIFY(find<HomePage>()->isVisible());
    }

    void aLateAnswerDoesNotPullTheUserBack(){
        QSignalSpy finished(&window->engineService(), &EngineService::searchFinished);
        emit homeField()->submitted("heap");
        go(Section::Settings);
        QTRY_COMPARE(finished.count(), 1);
        QTest::qWait(30);
        QCOMPARE(window->currentSection(), Section::Settings);
    }

    void aRebuildRefreshesTheResults(){
        search("data OR search");
        int chosen = results()->resultsList()->resultsModel()->row(3).item.documentId;
        results()->resultsList()->selectDocument(chosen);
        QFile file(data() + "/docs/doc3_trees_and_tries.txt");
        QVERIFY(file.open(QIODevice::Append));
        file.write("\ndata data data data data data data data data\n");
        file.close();
        QByteArray history = historyFile();
        go(Section::Library);
        QTest::mouseClick(button(find<LibraryPage>(), "Rebuild index"), Qt::LeftButton);
        QTRY_VERIFY(find<Toast>()->currentMessage().startsWith("Index rebuilt"));
        go(Section::Settings);
        go(Section::Search);
        QTRY_COMPARE(titles().first(), QString("Trees and tries"));
        QCOMPARE(results()->resultsList()->currentDocument(), chosen);
        QCOMPARE(historyFile(), history);
    }

    void openingAnotherLibraryClosesOldResults(){
        search("heap");
        QDir().mkpath(folder->path() + "/other/docs");
        for(const char* part : {"", "/docs"}){
            for(const QString& name : QDir(data() + part).entryList(QDir::Files)){ QFile::copy(data() + part + "/" + name, folder->path() + "/other" + part + "/" + name); }
        }
        window->openLibrary(folder->path() + "/other", false);
        QTRY_VERIFY(find<HomePage>()->isVisible());
        QVERIFY(!results()->isInUse());
    }

    void previewInASmallWindow(){
        window->resize(window->minimumSize());
        search("data OR search");
        PreviewPane* preview = results()->previewPane();
        QVERIFY(!preview->isVisible());
        ResultsList* list = results()->resultsList();
        QTest::mouseClick(list->viewport(), Qt::LeftButton, Qt::NoModifier, QPoint(90, ResultsList::ROW_HEIGHT + 40));
        QVERIFY(preview->isVisible());
        QTRY_COMPARE(preview->preview().documentId, list->currentDocument());
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Escape);
        QVERIFY(!preview->isVisible());
        QVERIFY(list->hasFocus());
        window->resize(1280, 800);
        QTRY_VERIFY(preview->isVisible());
        for(QWidget* w : results()->findChildren<QAbstractButton*>()){
            if(w->isVisible()){ QVERIFY(w->mapTo(window, QPoint(w->width(), 0)).x() <= window->width()); }
        }
    }

    void previewButtonsAskForTheRightFile(){
        search("heap");
        QList<Button*> buttons = results()->previewPane()->findChildren<Button*>();
        QCOMPARE(buttons.size(), 3);
        disconnect(results(), &ResultsPage::openRequested, nullptr, nullptr);     // Without starting other programs
        disconnect(results(), &ResultsPage::folderRequested, nullptr, nullptr);
        QSignalSpy open(results(), &ResultsPage::openRequested);
        QSignalSpy show(results(), &ResultsPage::folderRequested);
        QTest::mouseClick(buttons[0], Qt::LeftButton);
        QTest::mouseClick(buttons[1], Qt::LeftButton);
        QCOMPARE(QFileInfo(open.first().first().toString()).canonicalFilePath(), QFileInfo(data() + "/docs/doc4_heaps_and_priority_queues.txt").canonicalFilePath());
        QCOMPARE(show.first().first(), open.first().first());
        QVERIFY(FileActions::isPlainText("C:/a/notes.TXT"));
        QVERIFY(!FileActions::isPlainText("C:/a/setup.exe") && !FileActions::isPlainText("C:/a/run.bat") && !FileActions::isPlainText("C:/a/noending"));
        QVERIFY(!FileActions::open(data() + "/missing.txt") && !FileActions::showInFolder(data() + "/missing.txt"));
    }

    void thousandsOfResultsStayFast(){
        delete window;
        QDir().mkpath(folder->path() + "/large/docs");
        regression::writeSyntheticCollection((folder->path() + "/large").toStdString(), 1500, 300, 20000);
        openWindow();
        window->openLibrary(folder->path() + "/large", false);
        QTRY_COMPARE_WITH_TIMEOUT(window->engineService().getState(), EngineService::State::Ready, 60000);
        QElapsedTimer gap;
        qint64 longest = 0;
        QTimer heartbeat;
        connect(&heartbeat, &QTimer::timeout, this, [&]{ longest = qMax(longest, gap.restart()); });
        gap.start();
        heartbeat.start(4);
        search("w1 OR w2 OR w3");
        ResultsList* list = results()->resultsList();
        QVERIFY(list->count() > 500);
        QTest::qWait(600);
        qInfo("%d results, longest pause of the interface thread %lld ms, engine %.1f ms", list->count(), longest, results()->currentOutcome().milliseconds);
        // Rows far down get their text when they come into view
        QVERIFY(!list->resultsModel()->row(400).described);
        list->scrollTo(list->model()->index(400, 0));
        QTRY_VERIFY(list->resultsModel()->row(400).described && !list->resultsModel()->row(400).marks.isEmpty());
        QElapsedTimer timer;
        timer.start();
        choice("Sort by")->choose(3);
        qint64 sorted = timer.elapsed();
        timer.start();
        for(int i = 0; i < 30; i++){ list->verticalScrollBar()->setValue(i * 211); list->viewport()->repaint(); }
        qInfo("sorting %lld ms, drawing one scroll step %.1f ms", sorted, timer.elapsed() / 30.0);
        QVERIFY(sorted < 1000);
    }

    void aLongDocumentInThePreview(){
        delete window;
        QFile file(data() + "/docs/doc1_data_structures.txt");
        QVERIFY(file.open(QIODevice::WriteOnly));
        for(int i = 0; i < 40000; i++){ file.write(i % 9 == 0 ? "zebra " : i % 100 == 99 ? "line\n" : "filler "); }
        file.close();
        openWindow();
        window->openLibrary(data(), false);
        QTRY_COMPARE_WITH_TIMEOUT(window->engineService().getState(), EngineService::State::Ready, 60000);
        search("zebra");
        PreviewPane* preview = results()->previewPane();
        QVERIFY(preview->preview().shortened);
        QElapsedTimer timer;
        timer.start();
        preview->showPreview(preview->preview(), false);
        qInfo("showing a preview with %lld marks took %lld ms", (long long)preview->preview().marks.size(), timer.elapsed());
        QVERIFY(timer.elapsed() < 2000);
    }

    void theLibraryListsEveryDocument(){
        go(Section::Library);
        DocumentModel* model = library()->documentList()->documentModel();
        QCOMPARE(model->rowCount(), 6);
        QCOMPARE(model->row(3).document.title, QString("Heaps and priority queues"));
        QCOMPARE(model->row(3).document.words, 82);
        for(int i = 0; i < 6; i++){
            QCOMPARE(model->row(i).document.bytes, QFileInfo(data() + "/docs/" + model->row(i).document.fileName).size());
            QCOMPARE(model->stateOf(i), QString("Up to date"));
        }
        QVERIFY(button(library(), "Add documents")->isEnabled());
        library()->showProgress(2, 6);
        QCOMPARE(model->stateOf(1), QString("Up to date"));
        QCOMPARE(model->stateOf(2), QString("Reading words"));
        QCOMPARE(model->stateOf(3), QString("Waiting"));
        library()->hideProgress();
        QCOMPARE(model->stateOf(5), QString("Up to date"));
    }

    void readingDocuments(){
        go(Section::Library);
        DocumentList* list = library()->documentList();
        PreviewPane* reader = library()->readingPane();
        QVERIFY(!reader->isVisible());
        QTest::mouseClick(list->viewport(), Qt::LeftButton, Qt::NoModifier, QPoint(120, DocumentList::ROW_HEIGHT * 2 + 30));
        QTRY_VERIFY(reader->isVisible());
        QCOMPARE(reader->documentId(), 3);
        QFile file(data() + "/docs/doc3_trees_and_tries.txt");
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(reader->textView()->toPlainText(), QString::fromUtf8(file.readAll()).remove('\r').trimmed());
        QTest::keyClick(list, Qt::Key_Down);
        QTRY_COMPARE(reader->documentId(), 4);
        for(int i = 0; i < 3; i++){ QTest::keyClick(list, i == 0 ? Qt::Key_Home : Qt::Key_Down); }
        QTRY_COMPARE(reader->documentId(), 3);
        reader->textView()->setFocus();
        QTest::keyClick(reader->textView(), Qt::Key_Escape);
        QVERIFY(!reader->isVisible());
        QVERIFY(list->hasFocus());
        QTest::keyClick(list, Qt::Key_Return);
        QTRY_VERIFY(reader->isVisible());
        QTest::mouseClick(reader->findChildren<Button*>()[2], Qt::LeftButton);
        QVERIFY(!reader->isVisible());
    }

    void aHomePageDocumentOpensForReading(){
        QTest::mouseClick(window->findChildren<DocumentCard*>()[4], Qt::LeftButton);
        QCOMPARE(window->currentSection(), Section::Library);
        QTRY_VERIFY(library()->readingPane()->isVisible());
        QCOMPARE(library()->readingPane()->documentId(), 5);
    }

    void droppingFilesAddsCopies(){
        search("heap");
        QStringList paths = {write("zebra_notes.txt", "zebra heap"), write("photo.png", "x"), write("doc2_hash_tables.txt", "other"), write("SECOND.TXT", "heap heap")};
        QSignalSpy finished(&window->engineService(), &EngineService::indexingFinished);
        QByteArray history = historyFile();
        QString message;
        QCOMPARE(drop(paths, &message), Qt::CopyAction);   // Never "move": the originals would be deleted
        QCOMPARE(message, QString("Drop to add 3 documents"));
        QCOMPARE(window->currentSection(), Section::Library);
        waitUntilAdded(finished);
        QCOMPARE(find<Toast>()->currentMessage(), QString("2 documents added"));
        QVERIFY(library()->noticeBox()->message().startsWith("2 files weren't added"));
        QVERIFY(library()->noticeBox()->message().contains("photo.png: only .txt"));
        QVERIFY(library()->noticeBox()->message().contains("doc2_hash_tables.txt: the library already"));
        QCOMPARE(library()->documentList()->documentModel()->rowCount(), 8);
        QCOMPARE(library()->factsText(), QString("8 documents, 479 words"));
        for(const QString& path : paths){ QVERIFY(QFile::exists(path)); }
        QCOMPARE(historyFile(), history);
        go(Section::Search);                               // The open results know the new documents
        QTRY_COMPARE(results()->resultsList()->count(), 4);
        go(Section::Search);
        search("zebra");
        QCOMPARE(titles(), QStringList({"Zebra notes"}));
        go(Section::Library);
        QTest::mouseClick(library()->noticeBox()->findChild<Button*>(), Qt::LeftButton);
        QVERIFY(library()->noticeBox()->isHidden());
    }

    void uselessDropsAreExplained(){
        QByteArray list = [this]{ QFile f(data() + "/doc_list.txt"); return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray(); }();
        QString message;
        drop({write("photo.png", "x"), folder->path()}, &message);
        QCOMPARE(message, QString("Only .txt files can be added"));
        QVERIFY(!window->engineService().isIndexing());
        QCOMPARE(window->currentSection(), Section::Search);
        QTRY_VERIFY(!find<DropOverlay>()->isVisible());
        QFile f(data() + "/doc_list.txt");
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), list);
        delete window;
        openWindow();
        drop({write("a.txt", "x")}, &message);
        QCOMPARE(message, QString("Open a library first"));
    }

    void readingGoesOnWhileDocumentsAreAdded(){
        go(Section::Library);
        library()->readDocument(3);
        QTRY_VERIFY(library()->readingPane()->isVisible());
        QSignalSpy finished(&window->engineService(), &EngineService::indexingFinished);
        QFile file(data() + "/docs/doc3_trees_and_tries.txt");
        QVERIFY(file.open(QIODevice::Append));
        file.write("\nquokka");
        file.close();
        drop({write("new.txt", "zebra")});
        waitUntilAdded(finished);
        QTRY_VERIFY(library()->readingPane()->textView()->toPlainText().endsWith("quokka"));
        QCOMPARE(library()->documentBeingRead(), 3);
    }

    void cancellingAnAdd(){
        delete window;
        QDir().mkpath(folder->path() + "/large/docs");
        regression::writeSyntheticCollection((folder->path() + "/large").toStdString(), 1500, 300, 20000);
        openWindow();
        window->openLibrary(folder->path() + "/large", false);
        QTRY_COMPARE_WITH_TIMEOUT(window->engineService().getState(), EngineService::State::Ready, 60000);
        QSignalSpy finished(&window->engineService(), &EngineService::indexingFinished);
        QSignalSpy progress(&window->engineService(), &EngineService::indexingProgress);
        drop({write("zebra.txt", "zebra")});
        QTRY_VERIFY_WITH_TIMEOUT(progress.count() > 0, 60000);
        QVERIFY(!button(library(), "Add documents")->isEnabled());
        QString message;
        drop({write("other.txt", "x")}, &message);
        QCOMPARE(message, QString("Wait until indexing is finished"));
        QTest::mouseClick(button(library(), "Cancel"), Qt::LeftButton);
        waitUntilAdded(finished);
        QCOMPARE(find<Toast>()->currentMessage(), QString("Cancelled, nothing was added"));
        QCOMPARE(library()->documentList()->documentModel()->rowCount(), 1500);
        QVERIFY(button(library(), "Add documents")->isEnabled());

        // The list stays quick with many documents
        DocumentList* list = library()->documentList();
        QElapsedTimer timer;
        timer.start();
        for(int i = 0; i < 30; i++){ list->verticalScrollBar()->setValue(i * 2917); list->viewport()->repaint(); }
        qInfo("1500 documents: drawing one scroll step %.1f ms", timer.elapsed() / 30.0);
        QVERIFY(timer.elapsed() < 3000);
    }

    void aLongDocumentLoadsWhileScrolling(){
        delete window;
        QFile file(data() + "/docs/doc1_data_structures.txt");
        QVERIFY(file.open(QIODevice::WriteOnly));
        for(int i = 0; i < 40000; i++){ file.write(i % 40 ? "word " : "end\n"); }
        file.write("the very last word");
        file.close();
        openWindow();
        window->openLibrary(data(), false);
        QTRY_COMPARE_WITH_TIMEOUT(window->engineService().getState(), EngineService::State::Ready, 60000);
        go(Section::Library);
        library()->readDocument(1);
        PreviewPane* reader = library()->readingPane();
        QTRY_VERIFY(reader->isVisible());
        MarkedDocument* text = reader->textView();
        QVERIFY(text->shownLength() <= 60000);
        for(int i = 0; i < 20 && !text->toPlainText().endsWith("the very last word"); i++){
            text->verticalScrollBar()->setValue(text->verticalScrollBar()->maximum());
            QTest::qWait(60);
        }
        QVERIFY(text->toPlainText().endsWith("the very last word"));
        QCOMPARE(text->toPlainText().size(), QFileInfo(data() + "/docs/doc1_data_structures.txt").size());
    }

    void missingDocumentsAreNamed(){
        delete window;
        QVERIFY(QFile::remove(data() + "/docs/doc6_sorting_and_searching.txt"));
        openWindow();
        window->openLibrary(data(), false);
        QTRY_COMPARE(window->engineService().getState(), EngineService::State::Ready);
        QVERIFY(library()->noticeBox()->message().contains("doc6_sorting_and_searching.txt"));
        QCOMPARE(library()->documentList()->documentModel()->rowCount(), 5);
    }

    void headingsStayAboveTheirColumns(){
        go(Section::Library);
        window->resize(window->minimumSize());
        QTest::qWait(50);
        DocumentList* list = library()->documentList();
        QVERIFY(list->verticalScrollBar()->maximum() > 0);
        QCOMPARE(find<DocumentHeadings>()->width(), list->width());
        QCOMPARE(find<DocumentHeadings>()->mapTo(window, QPoint(0, 0)).x(), list->mapTo(window, QPoint(0, 0)).x());
    }

    void fileSizes(){
        QCOMPARE(DisplayText::fileSize(0), QString("0 B"));
        QCOMPARE(DisplayText::fileSize(1023), QString("1,023 B"));
        QCOMPARE(DisplayText::fileSize(1536), QString("1.5 KB"));
        QCOMPARE(DisplayText::fileSize(52428800), QString("50 MB"));
    }

    void theHistoryListsEverySearch(){
        go(Section::History);
        HistoryPage* page = find<HistoryPage>();
        HistoryModel* model = page->historyList()->historyModel();
        QCOMPARE(model->rowCount(), 17);
        QCOMPARE(page->factsText(), QString("17 searches, newest first"));
        QCOMPARE(model->item(0).query, QString("data AND structure"));
        QCOMPARE(HistoryModel::nameOf(model->item(0).type), QString("All words"));
        QCOMPARE(HistoryModel::nameOf(model->item(3).type), QString("Exact phrase"));
        for(int i = 0; i < 17; i++){ QVERIFY(HistoryModel::nameOf(model->item(i).type) != model->item(i).type); }
    }

    void searchingAgainFromTheHistory(){
        go(Section::History);
        HistoryList* list = find<HistoryPage>()->historyList();
        QByteArray before = historyFile();
        QTest::mouseClick(list->viewport(), Qt::LeftButton, Qt::NoModifier, list->visualRect(list->model()->index(4, 0)).topLeft() + QPoint(60, 20));
        QTest::qWait(80);
        QCOMPARE(window->currentSection(), Section::History);   // A click beside the button does nothing
        QCOMPARE(historyFile(), before);
        QTest::mouseClick(list->viewport(), Qt::LeftButton, Qt::NoModifier, list->againArea(4).center());
        QTRY_VERIFY(results()->isVisible());
        QCOMPARE(results()->currentOutcome().query, QString("\"inverted index\""));
        QCOMPARE(results()->resultsList()->count(), 2);
        go(Section::History);
        QCOMPARE(list->historyModel()->rowCount(), 18);
        list->setFocus(Qt::TabFocusReason);
        list->setCurrentIndex(list->model()->index(2, 0));
        QTest::keyClick(list, Qt::Key_Return);
        QTRY_COMPARE(results()->currentOutcome().query, QString("hash"));
    }

    void removingAndUndoing(){
        go(Section::History);
        HistoryPage* page = find<HistoryPage>();
        HistoryModel* model = page->historyList()->historyModel();
        QByteArray full = historyFile();
        QTest::mouseClick(button(page, "Remove latest"), Qt::LeftButton);
        QTRY_COMPARE(model->rowCount(), 16);
        QCOMPARE(find<Toast>()->currentMessage(), QString("Removed data AND structure"));
        QCOMPARE(window->findChildren<RecentItem*>()[0]->text(), QString("hash"));
        QTest::mouseClick(find<Toast>()->actionButton(), Qt::LeftButton);
        QTRY_COMPARE(historyFile(), full);
        QTRY_COMPARE(model->rowCount(), 17);

        QTest::mouseClick(button(page, "Clear all"), Qt::LeftButton);
        QTRY_COMPARE(find<Toast>()->currentMessage(), QString("History cleared"));
        QCOMPARE(historyFile(), QByteArray());
        QVERIFY(button(page, "Start searching")->isVisible());
        QVERIFY(!button(page, "Clear all")->isVisible());
        QTest::qWait(400);
        QVERIFY(find<Toast>()->actionButton()->isVisible());
        QTest::keyClick(find<Toast>()->actionButton(), Qt::Key_Space);
        QTRY_COMPARE(historyFile(), full);
        QTRY_VERIFY(!button(page, "Start searching")->isVisible());

        // Without an answer, the removal stays and later messages have no Undo
        QTest::mouseClick(button(page, "Clear all"), Qt::LeftButton);
        QTRY_COMPARE_WITH_TIMEOUT(find<Toast>()->currentMessage(), QString(), 9000);
        find<Toast>()->showMessage("Something else");
        QVERIFY(!find<Toast>()->actionButton()->isVisible());
        QCOMPARE(historyFile(), QByteArray());
        QTest::mouseClick(button(page, "Start searching"), Qt::LeftButton);
        QCOMPARE(window->currentSection(), Section::Search);
        QVERIFY(homeField()->isFieldFocused());
    }

    void statisticsShowTheLibrary(){
        StatisticsPage* page = find<StatisticsPage>();
        QCOMPARE(page->searchTimeText(), QString("Timed after your next search"));
        QCOMPARE(page->indexTimeText(), QString("Timed after your next rebuild"));
        search("heap");
        QSignalSpy finished(&window->engineService(), &EngineService::indexingFinished);
        go(Section::Library);
        QTest::mouseClick(button(library(), "Rebuild index"), Qt::LeftButton);
        QTRY_COMPARE(finished.count(), 1);
        go(Section::Statistics);
        QVERIFY(page->searchTimeText().endsWith("ms"));
        QVERIFY(page->indexTimeText().endsWith("s"));
        QStringList totals;
        for(QWidget* w : page->findChildren<QWidget*>()){ totals << w->accessibleName(); }
        for(const char* expected : {"6 documents", "475 words in total", "233 different words", "18 searches saved"}){ QVERIFY2(totals.contains(expected), expected); }

        // Figures from the engine, as recorded for the approved design
        QCOMPARE(page->wordChart()->shownBars().first().label, QString("search"));
        QCOMPARE(page->wordChart()->shownBars().first().value, 13);
        QList<int> spread;
        for(const Bar& bar : page->spreadChart()->shownBars()){ spread << bar.value; }
        QCOMPARE(spread, QList<int>({170, 41, 11, 4, 3, 4}));
        QTest::mouseClick(page->shortWordSwitch(), Qt::LeftButton);
        QVERIFY(page->wordChart()->shownBars().first().label.size() < 4);
        QVERIFY(page->wordChart()->shownBars().first().value > 13);
    }

    void manyDocumentsShareBars(){
        auto sums = [](const QVector<int>& spread){ QStringList l; for(const auto& r : StatisticsPage::spreadRows(spread)){ l << r.first + "=" + QString::number(r.second); } return l; };
        QCOMPARE(sums({5}), QStringList({"1 document=5"}));
        QCOMPARE(sums({}), QStringList());
        QCOMPARE(sums({9, 1, 1, 1, 1, 0, 0, 0, 2, 0}), QStringList({"1 document=9", "2 documents=1", QString::fromUtf8("3–4 documents=2"), QString::fromUtf8("5–8 documents=1"), QString::fromUtf8("9–10 documents=2")}));
        QVector<int> large(1500, 1);
        int total = 0;
        for(const auto& row : StatisticsPage::spreadRows(large)){ total += row.second; }
        QCOMPARE(total, 1500);
        QVERIFY(StatisticsPage::spreadRows(large).size() <= 12);
        QCOMPARE(DisplayText::duration(0.42), QString("0.42 ms"));
        QCOMPARE(DisplayText::duration(38.4), QString("38 ms"));
        QCOMPARE(DisplayText::duration(1234), QString("1.2 s"));
    }

    void searchSettingsApplyAndAreRemembered(){
        go(Section::Settings);
        find<SettingsPage>()->suggestionControl()->choose(1);
        QTest::mouseClick(find<SettingsPage>()->allWordsControl(), Qt::LeftButton);
        go(Section::Search);
        typeInto(homeField(), "s");
        QTRY_VERIFY(homeField()->suggestionList()->isOpen());
        QCOMPARE(homeField()->suggestionList()->count(), 3);
        search("hash collision");
        QCOMPARE(results()->resultsList()->count(), 0);
        QVERIFY(!button(results(), "Match all words instead")->isVisible());
        go(Section::Settings);
        QTest::mouseClick(find<SettingsPage>()->allWordsControl(), Qt::LeftButton);
        go(Section::Search);
        QVERIFY(button(results(), "Match all words instead")->isVisible());
        go(Section::Settings);
        find<SettingsPage>()->suggestionControl()->choose(2);
        delete window;
        openWindow();
        QCOMPARE(find<SettingsPage>()->suggestionControl()->selectedIndex(), 2);
        QVERIFY(find<SettingsPage>()->allWordsControl()->isChecked());
        window->openLibrary(data(), false);
        QTRY_COMPARE(window->engineService().getState(), EngineService::State::Ready);
        typeInto(homeField(), "s");
        QTest::qWait(150);
        QVERIFY(!homeField()->suggestionList()->isOpen());
    }

    void wrappedTextIsNeverCutOff(){
        find<HistoryPage>()->setHistory({}, true);
        search("hash collision");
        for(Section s : {Section::Search, Section::Library, Section::History, Section::Statistics, Section::Settings}){
            go(s);
            QTRY_VERIFY(!find<PageStack>()->isMoving());
            for(Label* label : window->findChildren<Label*>()){
                if(label->isVisible() && label->wordWrap()){ QVERIFY2(label->height() >= label->heightForWidth(label->width()), qPrintable(label->text())); }
            }
        }
    }

    void themeChoiceAppliesAndIsRemembered(){
        go(Section::Settings);
        SettingsPage* page = find<SettingsPage>();
        QTest::mouseClick(page->themeControl()->findChildren<QAbstractButton*>()[2], Qt::LeftButton);
        QVERIFY(Theme::instance().isDark());
        QTest::mouseClick(page->motionControl()->findChildren<QAbstractButton*>()[2], Qt::LeftButton);
        QVERIFY(Motion::isReduced());
        QTRY_COMPARE(window->grab().toImage().pixelColor(3, 400), Theme::paletteFor(true).window);   // After the fade
        delete window;
        openWindow();
        QCOMPARE(find<SettingsPage>()->themeControl()->selectedIndex(), 2);
        QCOMPARE(find<SettingsPage>()->motionControl()->selectedIndex(), 2);
    }

    void rebuildingFromTheLibraryPage(){
        go(Section::Library);
        QSignalSpy finished(&window->engineService(), &EngineService::indexingFinished);
        QTest::mouseClick(button(find<LibraryPage>(), "Rebuild index"), Qt::LeftButton);
        QVERIFY(find<LibraryPage>()->isProgressShown());
        QTRY_COMPARE(finished.count(), 1);
        QVERIFY(!find<LibraryPage>()->isProgressShown());
        QCOMPARE(find<Toast>()->currentMessage(), QString("Index rebuilt, 233 words ready"));
        QCOMPARE(find<Sidebar>()->status(), QString("Index up to date"));
        QTRY_COMPARE_WITH_TIMEOUT(find<Toast>()->currentMessage(), QString(), 5000);
    }

    void aMissingLibraryOffersToChooseAFolder(){
        delete window;
        openWindow();
        window->openLibrary("", false);
        QVERIFY(button(find<HomePage>(), "Choose data folder")->isVisible());
        QCOMPARE(find<Sidebar>()->status(), QString("No library open"));
        QVERIFY(!button(find<LibraryPage>(), "Rebuild index")->isEnabled());
        window->openLibrary(data(), false);
        QTRY_COMPARE(find<Sidebar>()->status(), QString("Index up to date"));
        QVERIFY(!button(find<HomePage>(), "Choose data folder")->isVisible());
    }

    void unreadableDocumentsAreExplained(){
        delete window;
        QVERIFY(QDir(data() + "/docs").removeRecursively());
        openWindow();
        window->openLibrary(data(), false);
        QTRY_COMPARE(window->engineService().getState(), EngineService::State::Ready);
        QVERIFY(button(find<HomePage>(), "Choose data folder")->isVisible());
        QVERIFY(!find<DocumentShelf>()->isVisible());
    }

    void keyboardReachesEverything(){
        window->activateWindow();
        item(Section::Search)->setFocus(Qt::TabFocusReason);
        QTest::keyClick(item(Section::Search), Qt::Key_Down);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Space);
        QTRY_COMPARE(window->currentSection(), Section::Library);
        QSet<QWidget*> seen;
        for(int i = 0; i < 40; i++){
            QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
            seen.insert(QApplication::focusWidget());
        }
        QVERIFY(seen.contains(button(find<LibraryPage>(), "Rebuild index")));
        for(QWidget* w : std::as_const(seen)){
            QAccessibleInterface* a = QAccessible::queryAccessibleInterface(w);
            QVERIFY2(a != nullptr && !a->text(QAccessible::Name).isEmpty(), w->metaObject()->className());
        }
    }

    void fitsTheSmallestWindow(){
        window->resize(window->minimumSize());
        QTest::qWait(50);
        for(Section s : {Section::Search, Section::Library, Section::History, Section::Statistics, Section::Settings}){
            go(s);
            QTRY_VERIFY(!find<PageStack>()->isMoving());
            for(QWidget* w : window->findChildren<QWidget*>()){
                if(!w->isVisible() || qobject_cast<QAbstractButton*>(w) == nullptr){ continue; }
                int right = w->mapTo(window, QPoint(w->width(), 0)).x();
                QVERIFY2(right <= window->width(), qPrintable(qobject_cast<QAbstractButton*>(w)->text()));
                QVERIFY(w->width() >= w->sizeHint().width() || w->sizePolicy().horizontalPolicy() != QSizePolicy::Fixed);
            }
        }
    }

    void textIsReadableInBothThemes(){
        for(bool dark : {false, true}){
            Palette c = Theme::paletteFor(dark);
            for(const QColor& background : {c.window, c.surface, c.raised, over(c.selected, c.window), over(c.selected, c.surface)}){
                for(const QColor& text : {c.ink, c.ink2, c.ink3}){
                    if(text == c.ink3 && background == over(c.selected, c.window)){
                        continue;   // Not used together: the sidebar count turns darker there
                    }
                    QVERIFY2(contrast(text, background) >= 4.5, qPrintable(QString("%1 on %2: %3").arg(text.name(), background.name()).arg(contrast(text, background))));
                }
            }
            QVERIFY(contrast(c.buttonInk, c.button) >= 4.5);
            QVERIFY(contrast(c.markerInk, over(c.marker, c.surface)) >= 4.5);
        }
    }

    void nothingRedrawsWhileIdle_data(){
        QTest::addColumn<bool>("results");
        QTest::newRow("library") << false;
        QTest::newRow("results") << true;
    }
    void nothingRedrawsWhileIdle(){
        QFETCH(bool, results);
        if(results){ search("heap"); QTest::mouseClick(item(Section::Search), Qt::LeftButton); search("heap"); this->results()->resultsList()->setFocus(); }
        else{ go(Section::Library); }
        QTest::qWait(900);
        PaintCounter counter;
        for(QWidget* w : window->findChildren<QWidget*>()){ w->installEventFilter(&counter); }
        window->installEventFilter(&counter);
        QTest::qWait(1000);
        QCOMPARE(counter.paints, 0);
    }

    void transitionsAreCheap(){
        QElapsedTimer timer;
        qint64 slowest = 0;
        for(int round = 0; round < 4; round++){
            for(Section s : {Section::Library, Section::Search}){
                timer.start();
                go(s);
                slowest = qMax(slowest, timer.elapsed());
                QTRY_VERIFY(!find<PageStack>()->isMoving());
            }
        }
        timer.start();
        for(int i = 0; i < 20; i++){ window->grab(); }
        qInfo("slowest start of a page change %lld ms, drawing the whole window %.1f ms", slowest, timer.elapsed() / 20.0);
        QVERIFY(slowest < 200);
    }
};

QTEST_MAIN(TestGui)
#include "test_gui.moc"
