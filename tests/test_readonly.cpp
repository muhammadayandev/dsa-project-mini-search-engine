#include "test_support.h"
#include "../include/SearchEngine.h"

static std::string describe(const std::string& raw){
    static const char* names[] = {"invalid", "word", "all", "any", "phrase"};
    QueryDescription q = SearchEngine::describeQuery(raw);
    std::string text = names[(int)q.kind];
    for(const std::string& term : q.terms){ text += " " + term; }
    return text + (q.mixesAndWithOr ? " (mixed)" : "");
}

TEST(readonly, queries_are_described){
    CHECK_EQUAL(describe("Hash"), std::string("word hash"));
    CHECK_EQUAL(describe("hash and Table"), std::string("all hash table"));
    CHECK_EQUAL(describe("stack OR queue"), std::string("any stack queue"));
    CHECK_EQUAL(describe("\"Inverted  index\""), std::string("phrase inverted index"));
    CHECK_EQUAL(describe("hash collision"), std::string("phrase hash collision"));
    CHECK_EQUAL(describe("hash AND heap OR trie"), std::string("all hash heap trie (mixed)"));
    CHECK_EQUAL(describe("  "), std::string("invalid"));
    CHECK_EQUAL(describe("AND OR"), std::string("invalid"));
}

TEST(readonly, explanations_add_up_to_the_real_scores){
    Sandbox sandbox;
    SearchEngine engine;
    engine.initializeSystem();
    int checked = 0;
    for(const char* raw : {"hash", "the", "stack OR heap OR trie", "data AND structures AND search", "\"inverted index\"",
                           "\"data structures\"", "max heap", "hash AND hash", "hash OR zzz", "\"binary search\""}){
        QueryDescription query = SearchEngine::describeQuery(raw);
        std::string mode;
        for(const SearchResult& result : engine.executeSmartQuery(raw, mode)){
            ScoreExplanation why = engine.explainScore(query.terms, result.docId, query.kind == QueryKind::Phrase);
            CHECK_EQUAL(why.total, result.score);
            int occurrences = 0;
            for(const TermScore& term : why.terms){ occurrences += term.occurrences; }
            CHECK_EQUAL(query.kind == QueryKind::Phrase ? why.phraseMatches : occurrences, result.matchCount);
            checked++;
        }
    }
    CHECK(checked > 20);
    CHECK_EQUAL(engine.explainScore({"zzz"}, 1, false).total, 0.0);
    CHECK_EQUAL(engine.explainScore({"hash"}, 99, false).total, 0.0);
    CHECK_EQUAL(engine.explainScore({}, 1, true).total, 0.0);
}

TEST(readonly, collection_statistics){
    Sandbox sandbox;
    SearchEngine engine;
    engine.initializeSystem();
    int history = engine.getHistoryStack().getSize();

    CHECK_EQUAL(engine.getDocumentCountForWord("Heap"), 2);
    CHECK_EQUAL(engine.getDocumentCountForWord("heapify"), 1);
    CHECK_EQUAL(engine.getDocumentCountForWord("zzz"), 0);
    CHECK_EQUAL(engine.getDocumentCountForWord(""), 0);

    std::string top;
    for(const WordStatistic& w : engine.getMostFrequentWords(5, 4)){
        top += w.word + ":" + std::to_string(w.occurrences) + "/" + std::to_string(w.documents) + " ";
    }
    CHECK_EQUAL(top, std::string("search:13/6 data:10/4 hash:7/2 heap:6/2 structures:6/3 "));
    CHECK_EQUAL((int)engine.getMostFrequentWords(100000).size(), 233);
    CHECK(engine.getMostFrequentWords(0).empty());

    std::string spread;
    for(int count : engine.getDocumentSpread()){ spread += std::to_string(count) + " "; }
    CHECK_EQUAL(spread, std::string("170 41 11 4 3 4 "));

    CHECK_EQUAL(engine.getHistoryStack().getSize(), history);
}
