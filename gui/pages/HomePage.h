#ifndef HOME_PAGE_H
#define HOME_PAGE_H

#include "../service/EngineTypes.h"
#include "../widgets/Button.h"
#include "ScrollPage.h"

class DocumentShelf;
class Label;
class SearchField;

// An example query. Choosing it runs it.
class ExampleRow : public ClickableWidget{
    Q_OBJECT

private:
    QString hint;

public:
    ExampleRow(const QString& query, const QString& explanation, QWidget* parent = nullptr);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
};

// The search dashboard
class HomePage : public ScrollPage{
    Q_OBJECT

private:
    SearchField* field;
    DocumentShelf* shelf;
    QWidget* examples;
    QWidget* problem;
    Label* problemTitle;
    Label* problemText;
    bool shownBefore = false;

public:
    explicit HomePage(QWidget* parent = nullptr);
    void showLibrary(const LibrarySnapshot& library);
    void showProblem(const QString& title, const QString& text);
    void reset();                                        // An empty field, ready for a new search
    QVector<int> shownDocuments() const;
    void setLiveMatches(const QHash<int, int>& matches);
    void focusField();
    SearchField* searchField() const;

signals:
    void searchRequested(const QString& query);
    void documentChosen(int documentId);
    void chooseFolderRequested();
};

#endif
