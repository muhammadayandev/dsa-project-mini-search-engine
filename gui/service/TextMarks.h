#ifndef TEXT_MARKS_H
#define TEXT_MARKS_H

#include <QString>
#include <QStringList>
#include <QVector>

// A stretch of text that the engine matched
struct TextMark{
    qsizetype start = 0;
    qsizetype length = 0;

    qsizetype end() const{ return start + length; }
    bool operator==(const TextMark& other) const{ return start == other.start && length == other.length; }
};

// Finds matched words in a text. A word is what the engine calls a word: a run of the
// letters a-z and digits, compared without regard to case. The engine still decides what
// matches; this only finds the places, so that they can be highlighted.
class TextMarks{
public:
    // Words: every occurrence of a term. Phrase: the terms directly after each other,
    // marked as one stretch per line. Stops after "most" finds.
    static QVector<TextMark> find(const QString& text, const QStringList& terms, bool phrase, int most = -1);

    // The same for a query that is still being typed: whole words, and words beginning with prefix
    static QVector<TextMark> findLive(const QString& text, const QStringList& words, const QString& prefix);

    // A readable piece of text around the first match, with "... " where it was cut
    static QString snippet(const QString& text, const QStringList& terms, bool phrase, int length);

    static QStringList wordsOf(const QString& text);
};

// What a half-typed query already says
struct LiveQuery{
    QStringList words;   // Complete and incomplete words, without AND and OR
    QString prefix;      // The word being typed; empty after a space
    static LiveQuery read(const QString& typed);
};

#endif
