#include "TextMarks.h"

namespace{

const int LONGEST_LEAD = 70;   // A line's beginning is kept if the match comes soon enough
const int SHORT_LEAD = 50;

bool isWordCharacter(QChar c){
    ushort u = c.unicode();
    return (u >= '0' && u <= '9') || (u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z');
}

// Moves to the next word from position on. False if there is none.
bool nextWord(const QString& text, qsizetype& position, TextMark& word){
    const qsizetype size = text.size();
    while(position < size && !isWordCharacter(text[position])){
        position++;
    }
    if(position == size){
        return false;
    }
    word.start = position;
    while(position < size && isWordCharacter(text[position])){
        position++;
    }
    word.length = position - word.start;
    return true;
}

QStringView viewOf(const QString& text, const TextMark& word){
    return QStringView(text).mid(word.start, word.length);
}

bool same(QStringView word, const QString& term){
    return word.size() == term.size() && word.compare(term, Qt::CaseInsensitive) == 0;
}

// Overlapping phrases ("a a a" for "a a") share their words, so each stretch is added
// only from where the last one ended. A line break ends a stretch.
void addPhrase(QVector<TextMark>& marks, const QString& text, qsizetype start, qsizetype end){
    if(!marks.isEmpty()){
        start = qMax(start, marks.last().end());
        while(start < end && !isWordCharacter(text[start])){
            start++;
        }
    }
    while(start < end){
        qsizetype lineEnd = text.indexOf('\n', start);
        qsizetype stop = lineEnd < 0 ? end : qMin(end, lineEnd);
        qsizetype last = stop;
        while(last > start && text[last - 1].isSpace()){
            last--;
        }
        if(last > start){
            marks.append({start, last - start});
        }
        start = stop;
        while(start < end && text[start].isSpace()){
            start++;
        }
    }
}

}

QVector<TextMark> TextMarks::find(const QString& text, const QStringList& terms, bool phrase, int most){
    QVector<TextMark> marks;
    if(terms.isEmpty() || most == 0){
        return marks;
    }
    qsizetype position = 0;
    TextMark word;

    if(!phrase || terms.size() == 1){
        while(nextWord(text, position, word)){
            QStringView view = viewOf(text, word);
            for(const QString& term : terms){
                if(same(view, term)){
                    marks.append(word);
                    break;
                }
            }
            if(marks.size() == most){
                break;
            }
        }
        return marks;
    }

    int found = 0;
    while(nextWord(text, position, word)){
        if(!same(viewOf(text, word), terms.first())){
            continue;
        }
        qsizetype ahead = position;
        TextMark next = word;
        bool matches = true;
        for(int i = 1; i < terms.size() && matches; i++){
            matches = nextWord(text, ahead, next) && same(viewOf(text, next), terms[i]);
        }
        if(matches){
            addPhrase(marks, text, word.start, next.end());
            if(++found == most){
                break;
            }
        }
    }
    return marks;
}

QVector<TextMark> TextMarks::findLive(const QString& text, const QStringList& words, const QString& prefix){
    QVector<TextMark> marks;
    if(words.isEmpty() && prefix.isEmpty()){
        return marks;
    }
    qsizetype position = 0;
    TextMark word;
    while(nextWord(text, position, word)){
        QStringView view = viewOf(text, word);
        bool matches = !prefix.isEmpty() && view.startsWith(prefix, Qt::CaseInsensitive);
        for(qsizetype i = 0; i < words.size() && !matches; i++){
            matches = same(view, words[i]);
        }
        if(matches){
            marks.append(word);
        }
    }
    return marks;
}

QString TextMarks::snippet(const QString& text, const QStringList& terms, bool phrase, int length){
    QVector<TextMark> first = find(text, terms, phrase, 1);
    qsizetype match = first.isEmpty() ? 0 : first.first().start;

    qsizetype from = match == 0 ? 0 : text.lastIndexOf('\n', match - 1) + 1;
    if(match - from > LONGEST_LEAD){
        qsizetype space = text.indexOf(' ', match - SHORT_LEAD);
        from = space < 0 || space >= match ? match : space + 1;
    }
    qsizetype to = text.size();
    if(from + length < text.size()){
        qsizetype space = text.lastIndexOf(' ', from + length);
        to = space > match ? space : from + length;
        if(text[to].isLowSurrogate()){
            to++;   // Never cut a character in half
        }
    }
    QString piece = text.mid(from, to - from).simplified();
    if(from > 0){
        piece.prepend(QStringLiteral("\u2026 "));
    }
    if(to < text.size()){
        piece.append(QStringLiteral(" \u2026"));
    }
    return piece;
}

QStringList TextMarks::wordsOf(const QString& text){
    QStringList words;
    qsizetype position = 0;
    TextMark word;
    while(nextWord(text, position, word)){
        words.append(viewOf(text, word).toString().toLower());
    }
    return words;
}

LiveQuery LiveQuery::read(const QString& typed){
    LiveQuery query;
    query.words = TextMarks::wordsOf(typed);
    bool insideWord = !typed.isEmpty() && isWordCharacter(typed.back());
    if(insideWord && query.words.last() != "and" && query.words.last() != "or"){
        query.prefix = query.words.last();
    }
    query.words.removeAll("and");
    query.words.removeAll("or");
    return query;
}
