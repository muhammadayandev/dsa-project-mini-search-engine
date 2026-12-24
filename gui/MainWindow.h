#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QWidget>
#include "AppSettings.h"
#include "service/EngineService.h"
#include "widgets/Sidebar.h"

class DropOverlay;
class FadingPicture;
class HistoryPage;
class HomePage;
class LibraryPage;
class PageStack;
class ResultsPage;
class SearchField;
class SettingsPage;
class StatisticsPage;
class TitleBar;
class Toast;
class WaitingLine;

// Puts the parts together: it listens to the engine service and tells the screens what
// to show. It contains no search logic and no drawing of its own controls.
class MainWindow : public QWidget{
    Q_OBJECT

private:
    AppSettings settings;
    EngineService service;

    TitleBar* titleBar;
    Sidebar* sidebar;
    PageStack* stack;
    HomePage* home;
    ResultsPage* results;
    LibraryPage* library;
    HistoryPage* history;
    StatisticsPage* statistics;
    SettingsPage* settingsPage;
    Toast* toast;
    DropOverlay* dropOverlay;
    WaitingLine* waitingLine;
    FadingPicture* themeFade;
    int resultsIndex = 0;                      // The results belong to the Search section
    QString resultsFolder;
    quint64 pendingSearch = 0;                 // Answers to older searches are dropped
    quint64 pendingRefresh = 0;                // The shown results again, after the index changed
    quint64 pendingPreview = 0;
    quint64 pendingSuggestion = 0;
    SearchField* suggestionField = nullptr;    // The field that asked for suggestions
    bool libraryIsRemembered = false;
    bool blended;

    void connectService();
    void connectPages();
    void connectSearch();
    void connectHistoryAndStatistics();
    void startSearch(const QString& query, SearchMode mode);
    void showAnswer(const SearchOutcome& outcome);
    void refreshResults();
    void showResults();
    void showHome();
    void suggestFor(SearchField* field, const QString& text);
    void updateWaiting();
    void showSection(Section section);
    void updateHistory(const QVector<HistoryItem>& items);
    void updateFacts();
    void chooseFolder();
    void chooseFiles();
    void addFiles(const QStringList& paths);
    void showAdded(bool completed, const AddReport& report);
    void openWithOtherProgram(const QString& path);
    void showFileInFolder(const QString& path);
    QString whatDroppingDoes(const QStringList& paths, bool& possible) const;
    void placeOverlays();

public:
    // With blendedTitleBar false, the window keeps the ordinary Windows title bar
    explicit MainWindow(bool blendedTitleBar, QWidget* parent = nullptr);

    void openLibrary(const QString& folder, bool remember);
    EngineService& engineService();
    Section currentSection() const;

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dragMoveEvent(QDragMoveEvent* event) override;
    void dragLeaveEvent(QDragLeaveEvent* event) override;
    void dropEvent(QDropEvent* event) override;
};

#endif
