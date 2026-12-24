#ifndef REGRESSION_DUMP_H
#define REGRESSION_DUMP_H

// Writes everything a user can observe from the engine as plain text.
// It uses only functions that existed in the original engine, so the same code
// can be compiled against the original sources (to record the reference) and
// against the current sources (to compare with it).

#include <cstdio>
#include <fstream>
#include <ostream>
#include <string>
#include <vector>
#include "../include/SearchEngine.h"
#include "../include/TextProcessor.h"

namespace regression{

inline void printResults(std::ostream& out, const std::string& label, const std::vector<SearchResult>& results){
    out << label << " ->";
    for(const SearchResult& r : results){
        char line[64];
        std::snprintf(line, sizeof(line), " %d:%.10f:%d", r.docId, r.score, r.matchCount);
        out << line;
    }
    out << "\n";
}

inline std::vector<std::string> allWords(const SearchEngine& engine){
    std::vector<std::string> words;
    for(const DocumentInfo& doc : engine.getDocumentManager().getAllDocuments()){
        for(const std::string& word : TextProcessor::tokenize(doc.content)){
            bool known = false;
            for(const std::string& w : words){
                if(w == word){ known = true; break; }
            }
            if(!known){ words.push_back(word); }
        }
    }
    return words;
}

// maxWords limits how much vocabulary is exercised, to keep large collections quick
inline void dump(SearchEngine& engine, std::ostream& out, int maxWords){
    const DocumentManager& docs = engine.getDocumentManager();
    out << "documents " << docs.getDocumentCount() << " words " << docs.getTotalWordsAcrossDocs()
        << " vocabulary " << engine.getUniqueVocabularyCount() << "\n";
    for(const DocumentInfo& doc : docs.getAllDocuments()){
        out << "doc " << doc.docId << " " << doc.fileName << " " << doc.totalWords << "\n";
    }

    std::vector<std::string> words = allWords(engine);
    int limit = (int)words.size() < maxWords ? (int)words.size() : maxWords;

    for(int i = 0; i < limit; i++){
        printResults(out, "word " + words[i], engine.searchSingleWord(words[i], false));
    }
    for(int i = 0; i + 1 < limit; i++){
        std::vector<std::string> two = {words[i], words[(i * 7 + 3) % limit]};
        std::vector<std::string> three = {words[i], words[(i * 5 + 1) % limit], words[(i * 3 + 2) % limit]};
        printResults(out, "and " + two[0] + " " + two[1], engine.searchBooleanAnd(two, false));
        printResults(out, "or " + three[0] + " " + three[1] + " " + three[2], engine.searchBooleanOr(three, false));
    }
    for(const DocumentInfo& doc : docs.getAllDocuments()){
        std::vector<std::string> tokens = TextProcessor::tokenize(doc.content);
        for(int i = 0; i + 2 < (int)tokens.size(); i += 9){
            std::string phrase = tokens[i] + " " + tokens[i + 1];
            printResults(out, "phrase " + phrase, engine.searchPhrase(phrase, false));
            phrase += " " + tokens[i + 2];
            printResults(out, "phrase " + phrase, engine.searchPhrase(phrase, false));
        }
    }

    const char* smart[] = {
        "hash", "HASH", "  hash  ", "hash.", "\"hash", "hash collision", "collision hash", "\"inverted index\"",
        "\"Inverted   INDEX\"", "data AND structure", "data and structures AND search", "stack OR heap OR trie",
        "hash AND heap OR trie", "hash OR", "AND", "OR and", "\"\"", "\"", "!!!", "", "   ", "hash AND hash",
        "search-engine", "first-in", "hash NOT table", "max heap", "\"max heap\" ", "zzz", "zzz OR hash", "zzz AND hash",
        "the", "a", "w1", "w1 AND w2", "w3 OR w4 OR w5", "\"w1 w2\"", "\"w1 w1\""
    };
    for(const char* query : smart){
        std::string mode;
        std::vector<SearchResult> results = engine.executeSmartQuery(query, mode);
        printResults(out, std::string("smart [") + query + "] " + mode, results);
    }

    for(char c = 'a'; c <= 'z'; c++){
        for(int size : {3, 10}){
            out << "suggest " << c << " " << size << ":";
            for(const std::string& s : engine.getAutocompleteSuggestions(std::string(1, c), size)){ out << " " << s; }
            out << "\n";
        }
    }
    for(const char* prefix : {"sea", "HE", "tr", "in", "zz", "", "w1", "!"}){
        out << "suggest [" << prefix << "]:";
        for(const std::string& s : engine.getAutocompleteSuggestions(prefix, 15)){ out << " " << s; }
        out << "\n";
    }

    int snippetDocs = docs.getDocumentCount() < 6 ? docs.getDocumentCount() : 6;
    for(int id = 0; id <= snippetDocs + 1; id++){
        for(const char* term : {"hash", "trie", "or", "Heap", "missing", ""}){
            out << "snippet " << id << " [" << term << "] " << docs.getSnippet(id, term) << "\n";
        }
    }

    out << "history " << engine.getHistoryStack().getSize() << " searches " << engine.getTotalSearchesPerformed() << "\n";
    for(const HistoryEntry& h : engine.getHistoryStack().getAllFromTop()){
        out << "history " << h.queryType << "|" << h.resultCount << "|" << h.queryText << "\n";
    }
}

// A repeatable made-up collection, large enough to exercise long posting lists
inline void writeSyntheticCollection(const std::string& dataDirectory, int documentCount, int wordsPerDocument, int vocabulary){
    unsigned int seed = 12345;
    std::ofstream list(dataDirectory + "/doc_list.txt");
    for(int d = 0; d < documentCount; d++){
        std::string name = "gen" + std::to_string(d) + ".txt";
        list << name << "\n";
        std::ofstream doc(dataDirectory + "/docs/" + name);
        for(int w = 0; w < wordsPerDocument; w++){
            seed = seed * 1103515245u + 12345u;
            unsigned int a = (seed >> 16) % vocabulary;
            seed = seed * 1103515245u + 12345u;
            unsigned int b = (seed >> 16) % vocabulary;
            doc << "w" << (a * b / vocabulary) << ((w + 1) % 12 == 0 ? ".\n" : " ");
        }
    }
}

}

#endif
