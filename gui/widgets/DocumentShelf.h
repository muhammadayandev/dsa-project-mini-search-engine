#ifndef DOCUMENT_SHELF_H
#define DOCUMENT_SHELF_H

#include <QPainterPath>
#include <QVector>
#include <QWidget>
#include "../service/EngineTypes.h"
#include "Button.h"

// A document drawn as a small page of its own words, on a 120 x 158 grid. Words that
// the search found are kept apart so that they can light up.
struct DocumentPicture{
    QPainterPath words;
    QPainterPath found;

    static DocumentPicture of(const QString& text, const QVector<TextMark>& marks = {});
    void paint(QPainter& painter, const QRectF& area, qreal glow = 1.0, qreal radius = 5.0) const;
};

class DocumentCard : public ClickableWidget{
    Q_OBJECT

private:
    DocumentSummary document;
    DocumentPicture picture;
    AnimatedValue arrival;
    AnimatedValue glow;        // 1: found words are lit
    AnimatedValue dimming;     // 1: nothing found here
    int matches = -1;          // -1: nothing is being typed

public:
    explicit DocumentCard(QWidget* parent = nullptr);
    void setDocument(const DocumentSummary& summary);
    int documentId() const;
    void setLiveQuery(const LiveQuery& query);
    void setLiveMatches(int count);
    int liveMatches() const;
    void arrive(int position);
    static int heightFor(int width);

protected:
    void paintEvent(QPaintEvent* event) override;
};

// The first documents of the library, side by side
class DocumentShelf : public QWidget{
    Q_OBJECT

private:
    static constexpr int SHOWN = 6;
    static constexpr int MAXIMUM_WIDTH = 948;
    QVector<DocumentCard*> cards;
    int used = 0;

    void placeCards();

public:
    explicit DocumentShelf(QWidget* parent = nullptr);
    void setDocuments(const QVector<DocumentSummary>& documents, bool animated);
    QVector<int> documentIds() const;
    void setLiveQuery(const LiveQuery& query);              // Lights up matching words while typing
    void setLiveMatches(const QHash<int, int>& matches);    // By document, from the engine's documents

signals:
    void documentChosen(int documentId);

protected:
    void resizeEvent(QResizeEvent* event) override;
};

#endif
