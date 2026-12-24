#ifndef PREVIEW_PANE_H
#define PREVIEW_PANE_H

#include <QTextEdit>
#include <QWidget>
#include "../service/EngineTypes.h"

class Button;
class FadingPicture;
class Label;

// The text of a document with its matches marked. The text can be selected and copied.
class MarkedDocument : public QTextEdit{
    Q_OBJECT

private:
    QString shownText;
    QVector<TextMark> marks;

    void render();
    static QTextCharFormat plainFormat();

public:
    explicit MarkedDocument(QWidget* parent = nullptr);
    void showText(const QString& text, const QVector<TextMark>& found);
    void appendText(const QString& text);      // The next piece of a long document
    qsizetype shownLength() const;

protected:
    void paintEvent(QPaintEvent* event) override;
};

// The parts that add up to the score
class ScoreBreakdown : public QWidget{
    Q_OBJECT

private:
    static constexpr int MOST_ROWS = 6;
    double total = 0.0;
    QVector<QPair<QString, QString>> rows;

public:
    explicit ScoreBreakdown(QWidget* parent = nullptr);
    void showParts(const DocumentPreview& preview);

protected:
    void paintEvent(QPaintEvent* event) override;
};

// Shows the selected document beside the results
class PreviewPane : public QWidget{
    Q_OBJECT

private:
    DocumentPreview document;
    Label* title;
    Label* fileName;
    Label* note;
    MarkedDocument* text;
    ScoreBreakdown* score;
    Button* closeButton;
    FadingPicture* transition;
    bool floating = false;
    bool closable = false;
    bool moreText = false;      // Only a beginning has been loaded so far
    bool waitingForMore = false;

    void present(const QString& newTitle, const QString& name, const QString& path, bool animated);
    void askForMore();

public:
    static constexpr int WIDTH = 404;

    explicit PreviewPane(QWidget* parent = nullptr);
    void showPreview(const DocumentPreview& preview, bool animated);
    const DocumentPreview& preview() const;

    // For reading a whole document: no matches and no score
    void showDocument(const DocumentSummary& summary, const DocumentPart& firstPart, bool animated);
    void appendPart(const DocumentPart& part);
    int documentId() const;
    void setClosable(bool canClose);
    MarkedDocument* textView() const;
    void setFloating(bool above);   // Above the results, with a close button, when space is short

signals:
    void openRequested(const QString& filePath);
    void folderRequested(const QString& filePath);
    void closeRequested();
    void moreNeeded(int documentId, qsizetype start);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
};

#endif
