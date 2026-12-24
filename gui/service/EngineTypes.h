#ifndef ENGINE_TYPES_H
#define ENGINE_TYPES_H

#include <QHash>
#include <QMetaType>
#include <QString>
#include <QStringList>
#include <QVector>
#include "TextMarks.h"

// Plain copies of engine data that can safely travel between threads.
// The interface only ever sees these, never the engine itself.

struct DocumentSummary{
    int id = 0;
    QString fileName;
    QString title;        // Readable name made from the file name
    QString filePath;
    int words = 0;
    qint64 bytes = 0;     // Size of the file
    QString openingText;  // Start of the text, enough to draw a small page
};

struct HistoryItem{
    QString query;
    QString type;         // As stored by the engine, for example BOOLEAN_AND
    int results = 0;
};

struct LibrarySnapshot{
    QString folder;
    QVector<DocumentSummary> documents;
    int totalWords = 0;
    int uniqueWords = 0;
    QVector<HistoryItem> history;   // Newest first
    QStringList unreadable;         // In the document list, but the file could not be read
};

struct WordCount{
    QString word;
    int occurrences = 0;
    int documents = 0;
};

struct Statistics{
    QVector<WordCount> frequentWords;
    QVector<WordCount> frequentLongWords;   // Without words of up to three letters
    QVector<int> spread;                    // Item i: how many words occur in exactly i + 1 documents
};

// What became of the files that were to be added
struct SkippedFile{
    QString fileName;
    QString reason;
};

struct AddReport{
    int requested = 0;              // 0 if nothing was to be added, for example after a rebuild
    QStringList added;              // File names
    QVector<SkippedFile> skipped;
};

// A stretch of a document's text. Long documents are read piece by piece.
struct DocumentPart{
    int documentId = 0;
    qsizetype start = 0;
    QString text;
    bool isLast = true;
};

enum class SearchMode{
    Smart,
    AllWords,
    AnyWord,
    Phrase
};

struct SearchItem{
    int documentId = 0;
    QString title;
    QString fileName;
    double score = 0.0;
    int matches = 0;
    int words = 0;
};

// What a result row shows besides its numbers. Made only for rows that are looked at.
struct ResultDetail{
    int documentId = 0;
    QString snippet;
    QVector<TextMark> snippetMarks;
    QString openingText;
    QVector<TextMark> openingMarks;
};

// One line of the explanation why a document got its score
struct ScorePart{
    QString word;                // Empty for the phrase bonus
    int count = 0;
    double score = 0.0;
};

struct DocumentPreview{
    int documentId = 0;
    QString title;
    QString fileName;
    QString filePath;
    QString text;
    QVector<TextMark> marks;
    bool shortened = false;      // Only a part of a very long document is shown
    double score = 0.0;
    QVector<ScorePart> parts;
};

struct SearchOutcome{
    quint64 requestId = 0;
    bool refreshed = false;      // The same search again after the index changed
    QString query;
    SearchMode mode = SearchMode::Smart;
    bool valid = false;             // False if the query contains nothing to search for
    SearchMode readAs = SearchMode::Smart;
    bool singleWord = false;
    bool mixesAndWithOr = false;
    QStringList terms;
    QVector<SearchItem> items;
    QVector<ResultDetail> details;   // For the first rows; the others are asked for when needed
    DocumentPreview preview;         // Of the best result
    double milliseconds = 0.0;
    bool historySaved = true;
};

struct WordSuggestion{
    QString word;
    int documents = 0;
};

Q_DECLARE_METATYPE(LibrarySnapshot)
Q_DECLARE_METATYPE(SearchOutcome)
Q_DECLARE_METATYPE(QVector<WordSuggestion>)
Q_DECLARE_METATYPE(QVector<ResultDetail>)
Q_DECLARE_METATYPE(DocumentPreview)
Q_DECLARE_METATYPE(AddReport)
Q_DECLARE_METATYPE(Statistics)
Q_DECLARE_METATYPE(DocumentPart)

#endif
