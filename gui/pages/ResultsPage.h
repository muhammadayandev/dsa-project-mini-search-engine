#ifndef RESULTS_PAGE_H
#define RESULTS_PAGE_H

#include <QWidget>
#include "../service/EngineTypes.h"

class Button;
class ChoiceButton;
class FadingPicture;
class Label;
class PreviewPane;
class ResultsList;
class SearchField;
class SegmentedControl;
class TextField;

// The found documents with a preview of the selected one. Sorting and filtering only
// rearrange what the engine found; they never search again.
class ResultsPage : public QWidget{
    Q_OBJECT

public:
    enum class Sorting{
        Relevance,
        Matches,
        Length,
        Name
    };

private:
    static constexpr int WIDE = 796;     // From this width on, the preview has its own column

    SearchOutcome outcome;
    bool hasOutcome = false;
    bool changingMode = false;
    bool offersAllWords = true;

    SearchField* field;
    SegmentedControl* modes;
    QWidget* body;
    QWidget* column;
    Label* countLabel;
    Label* readAsLabel;
    ChoiceButton* sorting;
    Button* filterButton;
    QWidget* mixedNote;
    QWidget* filters;
    TextField* nameFilter;
    ChoiceButton* matchFilter;
    ResultsList* list;
    QWidget* listArea;
    QWidget* empty;
    Label* emptyTitle;
    Label* emptyText;
    Button* allWordsButton;
    PreviewPane* preview;
    FadingPicture* emptyFade;
    bool previewOpened = false;          // Only matters while the preview floats

    QVector<int> arrange() const;
    void applyArrangement();
    void updateTexts();
    void placeParts();
    void wantPreview(int documentId);

public:
    explicit ResultsPage(QWidget* parent = nullptr);

    void showOutcome(const SearchOutcome& newOutcome);   // A refreshed outcome keeps the selection
    void showDetails(quint64 searchId, const QVector<ResultDetail>& details);
    void showPreview(const DocumentPreview& document);
    void clear();
    void setOffersAllWords(bool offer);
    bool isInUse() const;
    const SearchOutcome& currentOutcome() const;
    SearchMode chosenMode() const;

    SearchField* searchField() const;
    ResultsList* resultsList() const;
    PreviewPane* previewPane() const;
    QString countText() const;
    QString readAsText() const;

signals:
    void searchRequested(const QString& query, SearchMode mode);
    void newSearchRequested();
    void detailsNeeded(const QVector<int>& documentIds);
    void previewNeeded(int documentId);
    void openRequested(const QString& filePath);
    void folderRequested(const QString& filePath);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
};

#endif
