#ifndef SEARCH_ENGINE_H
#define SEARCH_ENGINE_H

#include <functional>
#include <string>
#include <vector>
#include "HashTable.h"
#include "Trie.h"
#include "MaxHeap.h"
#include "HistoryStack.h"
#include "DocumentManager.h"
#include "FileManager.h"

// What happened when a document was added to the library
enum class AddDocumentResult{
    Added,
    FileNotReadable,
    DuplicateName,   // The library already has a document or a file with this name
    CopyFailed       // The file could not be copied into the library folder, or the list not saved
};

// Called after each indexed document. Return false to cancel.
using IndexProgress = std::function<bool(int documentsDone, int documentsTotal)>;

// How the smart search bar understands a query
enum class QueryKind{
    Invalid,
    SingleWord,
    AllWords,
    AnyWord,
    Phrase
};

struct QueryDescription{
    QueryKind kind = QueryKind::Invalid;
    std::vector<std::string> terms;   // Normalized words that are searched for
    std::string phraseText;           // Only for Phrase: the text between the quotes
    bool mixesAndWithOr = false;      // Both were typed; the engine then requires all words
};

// Why a document got its score. The parts add up to total, rounded like SearchResult::score
struct TermScore{
    std::string word;
    int occurrences;
    double score;
};

struct ScoreExplanation{
    std::vector<TermScore> terms;
    int phraseMatches = 0;
    double phraseBonus = 0.0;
    double total = 0.0;
};

struct WordStatistic{
    std::string word;
    int occurrences;   // In the whole collection
    int documents;     // Number of documents containing the word
};

// Main engine connecting Hash Table, Trie, Max Heap, Stack, and File Manager
class SearchEngine{
private:
    HashTable invertedIndex;
    Trie vocabularyTrie;
    HistoryStack searchHistory;
    DocumentManager docManager;
    FileManager fileManager;
    int totalSearches;
    bool lastSaveSucceeded;

    static bool buildIndex(const DocumentManager& documents, HashTable& index, Trie& vocabulary, const IndexProgress& progress);
    void saveIndex();
    bool replaceIndex(DocumentManager& documents, const IndexProgress& progress);
    AddDocumentResult copyIntoLibrary(const std::string& filePath, DocumentManager& documents, std::vector<std::string>& copiedFiles) const;

    std::vector<int> getDocIdsForWord(std::string word) const;
    std::vector<int> intersectDocSets(std::vector<int> setA, std::vector<int> setB);
    std::vector<int> unionDocSets(std::vector<int> setA, std::vector<int> setB);
    int countPhraseMatches(std::vector<std::string> terms, int docId) const;
    double calculateScore(std::string word, int docId) const;
    std::vector<SearchResult> rankWithHeap(std::vector<int> docIds, std::vector<std::string> terms, bool isPhrase);

public:
    explicit SearchEngine(std::string dataDirectory = "data");

    // The index structures own their nodes, so an engine must not be copied
    SearchEngine(const SearchEngine&) = delete;
    SearchEngine& operator=(const SearchEngine&) = delete;

    // Both return false only if the progress callback cancelled the work.
    // A cancelled rebuild leaves the current index and its file untouched.
    bool initializeSystem(const IndexProgress& progress = IndexProgress());
    bool rebuildIndex(const IndexProgress& progress = IndexProgress());

    bool addNewDocument(std::string filePath);
    AddDocumentResult addDocument(std::string filePath);

    // Adds several documents and indexes once at the end. results holds one entry per path.
    // Returns false only if the progress callback cancelled the work; the library is then
    // exactly as it was before.
    bool addDocuments(const std::vector<std::string>& filePaths, std::vector<AddDocumentResult>& results,
                      const IndexProgress& progress = IndexProgress());

    std::vector<SearchResult> searchSingleWord(std::string rawWord, bool recordHistory = true);
    std::vector<SearchResult> searchBooleanAnd(std::vector<std::string> rawTerms, bool recordHistory = true);
    std::vector<SearchResult> searchBooleanOr(std::vector<std::string> rawTerms, bool recordHistory = true);
    std::vector<SearchResult> searchPhrase(std::string rawPhrase, bool recordHistory = true);
    std::vector<SearchResult> executeSmartQuery(std::string rawQuery, std::string& detectedMode);

    std::vector<std::string> getAutocompleteSuggestions(std::string rawPrefix, int maxResults = 10);

    const HistoryStack& getHistoryStack() const;
    bool undoLastHistoryEntry(HistoryEntry& removedEntry);
    void clearSearchHistory();
    void setSearchHistory(const std::vector<HistoryEntry>& newestFirst);   // To undo a removal

    const DocumentManager& getDocumentManager() const;
    int getUniqueVocabularyCount() const;
    int getTotalSearchesPerformed() const;
    std::string getDataDirectory() const;
    bool wasLastSaveSuccessful() const;   // False if the disk refused the latest save

    // Read-only information for the desktop interface. None of these touch the history.
    static QueryDescription describeQuery(std::string rawQuery);
    ScoreExplanation explainScore(std::vector<std::string> terms, int docId, bool isPhrase) const;
    int getDocumentCountForWord(std::string rawWord) const;
    std::vector<WordStatistic> getMostFrequentWords(int maxWords, int minimumLength = 1) const;
    std::vector<int> getDocumentSpread() const;   // Item i: how many words occur in exactly i + 1 documents
};

#endif
