#ifndef LIBRARY_PAGE_H
#define LIBRARY_PAGE_H

#include <QWidget>
#include "../service/EngineTypes.h"

class Button;
class DocumentHeadings;
class DocumentList;
class Label;
class Notice;
class PreviewPane;
class ProgressBar;

// Every document of the library, with one of them open for reading beside the list
class LibraryPage : public QWidget{
    Q_OBJECT

private:
    static constexpr int WIDE = 796;     // From this width on, the open document has its own column

    LibrarySnapshot library;
    int openDocument = 0;                // 0 if nothing is being read
    bool showingOpenDocument = false;    // Its text has arrived

    QWidget* column;
    Label* facts;
    Button* rebuild;
    Button* add;
    QWidget* progressRow;
    Label* progressText;
    Button* cancel;
    ProgressBar* bar;
    Notice* notice;
    DocumentHeadings* headings;
    DocumentList* list;
    QWidget* empty;
    Label* hint;
    PreviewPane* reader;

    void placeParts();
    const DocumentSummary* findDocument(int documentId) const;

public:
    explicit LibraryPage(QWidget* parent = nullptr);

    void setLibrary(const LibrarySnapshot& snapshot);
    void setFacts(const QString& text);
    QString factsText() const;
    void setCanChange(bool possible);    // Whether adding and rebuilding are possible now

    void showProgress(int done, int total);
    void hideProgress();
    bool isProgressShown() const;
    void showNotice(const QString& heading, const QStringList& lines);

    void readDocument(int documentId);
    void closeDocument();
    void showPart(const DocumentPart& part);
    int documentBeingRead() const;

    DocumentList* documentList() const;
    PreviewPane* readingPane() const;
    Notice* noticeBox() const;

signals:
    void addRequested();
    void rebuildRequested();
    void cancelRequested();
    void partNeeded(int documentId, qsizetype start);
    void openRequested(const QString& filePath);
    void folderRequested(const QString& filePath);

protected:
    void resizeEvent(QResizeEvent* event) override;
};

#endif
