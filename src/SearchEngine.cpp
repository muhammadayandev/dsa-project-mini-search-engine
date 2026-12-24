#include "../include/SearchEngine.h"
#include "../include/PathUtil.h"
#include "../include/TextProcessor.h"
#include <algorithm>
#include <cmath>
#include <cctype>
#include <filesystem>
#include <fstream>
using namespace std;

SearchEngine::SearchEngine(string dataDirectory) : fileManager(dataDirectory){
    docManager.setDocsDirectory(dataDirectory + "/docs");
    totalSearches = 0;
    lastSaveSucceeded = true;
}

// Load documents, saved history, and saved index (or build index if needed)
bool SearchEngine::initializeSystem(const IndexProgress& progress){
    vector<string> defaultDocs = fileManager.loadDocumentList();
    bool usingDefaults = defaultDocs.empty();
    if(usingDefaults){
        defaultDocs.push_back("doc1_data_structures.txt");
        defaultDocs.push_back("doc2_hash_tables.txt");
        defaultDocs.push_back("doc3_trees_and_tries.txt");
        defaultDocs.push_back("doc4_heaps_and_priority_queues.txt");
        defaultDocs.push_back("doc5_search_engines.txt");
        defaultDocs.push_back("doc6_sorting_and_searching.txt");
    }

    docManager.clear();
    int loadedCount = docManager.loadDefaultCollection(defaultDocs);
    if(usingDefaults && loadedCount > 0){
        // Not saved for an empty folder, which would list documents that do not exist
        lastSaveSucceeded = fileManager.saveDocumentList(defaultDocs);
    }

    fileManager.loadHistoryFromFile(searchHistory);
    totalSearches = searchHistory.getSize();

    // The saved index is reused only if it was built from exactly these documents
    int documentCount = docManager.getDocumentCount();
    int totalWords = docManager.getTotalWordsAcrossDocs();
    unsigned long long fingerprint = docManager.getContentFingerprint();
    if(fileManager.isIndexCurrent(fingerprint)
        && fileManager.loadIndexFromFile(invertedIndex, vocabularyTrie, documentCount, totalWords)){
        return true;
    }

    invertedIndex.clear();
    vocabularyTrie.clear();
    if(!buildIndex(docManager, invertedIndex, vocabularyTrie, progress)){
        invertedIndex.clear();
        vocabularyTrie.clear();
        return false;
    }

    // An index.dat from an older build has no index.meta yet. If it turns out to be
    // correct, leave the file as it is and only add the missing information.
    HashTable savedIndex;
    Trie unusedVocabulary;
    if(fileManager.loadIndexFromFile(savedIndex, unusedVocabulary, documentCount, totalWords)
        && savedIndex.hasSameContent(invertedIndex)){
        lastSaveSucceeded = fileManager.saveIndexInfo(fingerprint);
    }
    else{
        saveIndex();
    }
    return true;
}

// Tokenize every document and populate both HashTable and Trie
bool SearchEngine::buildIndex(const DocumentManager& documents, HashTable& index, Trie& vocabulary, const IndexProgress& progress){
    const vector<DocumentInfo>& docs = documents.getAllDocuments();
    for(int i = 0; i < (int)docs.size(); i++){
        vector<string> tokens = TextProcessor::tokenize(docs[i].content);
        for(int pos = 0; pos < (int)tokens.size(); pos++){
            index.insertWord(tokens[pos], docs[i].docId, pos);
            vocabulary.insert(tokens[pos]);
        }
        if(progress && !progress(i + 1, (int)docs.size())){
            return false;
        }
    }
    return true;
}

void SearchEngine::saveIndex(){
    lastSaveSucceeded = fileManager.saveIndexToFile(invertedIndex, docManager)
        && fileManager.saveIndexInfo(docManager.getContentFingerprint());
}

// Read every document from disk again and replace the index in one step at the end
bool SearchEngine::rebuildIndex(const IndexProgress& progress){
    DocumentManager freshDocuments = docManager;
    return replaceIndex(freshDocuments, progress);
}

bool SearchEngine::replaceIndex(DocumentManager& documents, const IndexProgress& progress){
    documents.reloadFromDisk();

    HashTable freshIndex;
    Trie freshVocabulary;
    if(!buildIndex(documents, freshIndex, freshVocabulary, progress)){
        return false;
    }

    docManager = documents;
    invertedIndex.swapWith(freshIndex);
    vocabularyTrie.swapWith(freshVocabulary);
    saveIndex();
    return true;
}

bool SearchEngine::addNewDocument(string filePath){
    return addDocument(filePath) == AddDocumentResult::Added;
}

AddDocumentResult SearchEngine::addDocument(string filePath){
    vector<AddDocumentResult> results;
    addDocuments({filePath}, results);
    return results[0];
}

// A file from another folder is copied into the library first, so it is still there at
// the next start. The original file is never moved or changed.
AddDocumentResult SearchEngine::copyIntoLibrary(const string& filePath, DocumentManager& documents, vector<string>& copiedFiles) const{
    filesystem::path source = PathUtil::toPath(filePath);
    error_code error;
    if(!filesystem::is_regular_file(source, error) || !ifstream(source).is_open()){
        return AddDocumentResult::FileNotReadable;
    }

    string fileName = PathUtil::toText(source.filename());
    if(documents.hasDocumentNamed(fileName)){
        return AddDocumentResult::DuplicateName;
    }

    string libraryPath = documents.getDocsDirectory() + "/" + fileName;
    filesystem::path target = PathUtil::toPath(libraryPath);
    bool copied = false;
    if(filesystem::exists(target, error)){
        if(!filesystem::equivalent(source, target, error)){
            return AddDocumentResult::DuplicateName;
        }
    }
    else{
        filesystem::create_directories(target.parent_path(), error);
        copied = filesystem::copy_file(source, target, error);
        if(!copied){
            if(error != errc::file_exists){
                filesystem::remove(target, error);   // Half a file, for example on a full disk
            }
            return AddDocumentResult::CopyFailed;
        }
    }

    if(documents.loadDocument(libraryPath) != DocumentLoadResult::Loaded){
        if(copied){
            filesystem::remove(target, error);
        }
        return AddDocumentResult::FileNotReadable;
    }
    if(copied){
        copiedFiles.push_back(libraryPath);
    }
    return AddDocumentResult::Added;
}

bool SearchEngine::addDocuments(const vector<string>& filePaths, vector<AddDocumentResult>& results, const IndexProgress& progress){
    results.clear();
    DocumentManager documents = docManager;
    vector<string> copiedFiles;
    for(int i = 0; i < (int)filePaths.size(); i++){
        results.push_back(copyIntoLibrary(filePaths[i], documents, copiedFiles));
    }
    if(documents.getDocumentCount() == docManager.getDocumentCount()){
        return true;   // Nothing could be added
    }

    // Names in the old list stay even if their files can't be read at the moment
    vector<string> oldList = fileManager.loadDocumentList();
    vector<string> newList = oldList;
    const vector<DocumentInfo>& docs = documents.getAllDocuments();
    for(int i = 0; i < (int)docs.size(); i++){
        if(find(newList.begin(), newList.end(), docs[i].fileName) == newList.end()){
            newList.push_back(docs[i].fileName);
        }
    }

    // The list is saved before indexing: if the program is interrupted, the next start
    // finds the new documents and indexes them
    bool listSaved = fileManager.saveDocumentList(newList);
    if(listSaved && replaceIndex(documents, progress)){
        return true;
    }

    // Cancelled, or not saved: undo everything
    error_code ignored;
    for(int i = 0; i < (int)copiedFiles.size(); i++){
        filesystem::remove(PathUtil::toPath(copiedFiles[i]), ignored);
    }
    if(listSaved){
        lastSaveSucceeded = fileManager.saveDocumentList(oldList);
        return false;
    }
    lastSaveSucceeded = false;
    for(int i = 0; i < (int)results.size(); i++){
        if(results[i] == AddDocumentResult::Added){
            results[i] = AddDocumentResult::CopyFailed;
        }
    }
    return true;
}

// Get all document IDs from a word's posting list
vector<int> SearchEngine::getDocIdsForWord(string word) const{
    vector<int> docIds;
    PostingList* postings = invertedIndex.searchWord(word);
    if(postings == nullptr){
        return docIds;
    }

    PostingNode* curr = postings->getHead();
    while(curr != nullptr){
        docIds.push_back(curr->docId);
        curr = curr->next;
    }
    return docIds;
}

// Set Intersection for Boolean AND: keep IDs present in BOTH lists
vector<int> SearchEngine::intersectDocSets(vector<int> setA, vector<int> setB){
    vector<int> result;
    for(int i = 0; i < (int)setA.size(); i++){
        for(int j = 0; j < (int)setB.size(); j++){
            if(setA[i] == setB[j]){
                result.push_back(setA[i]);
                break;
            }
        }
    }
    return result;
}

// Set Union for Boolean OR: combine both lists without duplicates
vector<int> SearchEngine::unionDocSets(vector<int> setA, vector<int> setB){
    vector<int> result = setA;
    for(int i = 0; i < (int)setB.size(); i++){
        bool found = false;
        for(int j = 0; j < (int)result.size(); j++){
            if(setB[i] == result[j]){
                found = true;
                break;
            }
        }
        if(!found){
            result.push_back(setB[i]);
        }
    }
    return result;
}

// Positional matching: check if phrase words appear consecutively (pos, pos+1, pos+2...)
int SearchEngine::countPhraseMatches(vector<string> terms, int docId) const{
    if(terms.empty()){
        return 0;
    }

    PostingList* firstList = invertedIndex.searchWord(terms[0]);
    if(firstList == nullptr){
        return 0;
    }

    PostingNode* firstNode = firstList->findDoc(docId);
    if(firstNode == nullptr){
        return 0;
    }

    if(terms.size() == 1){
        return firstNode->frequency;
    }

    int phraseCount = 0;
    vector<int> startPositions = firstNode->positions;

    for(int i = 0; i < (int)startPositions.size(); i++){
        int basePos = startPositions[i];
        bool matchedAll = true;

        for(int t = 1; t < (int)terms.size(); t++){
            PostingList* nextList = invertedIndex.searchWord(terms[t]);
            if(nextList == nullptr){
                matchedAll = false;
                break;
            }
            PostingNode* nextNode = nextList->findDoc(docId);
            if(nextNode == nullptr){
                matchedAll = false;
                break;
            }

            int expectedPos = basePos + t;
            bool posFound = false;
            for(int p = 0; p < (int)nextNode->positions.size(); p++){
                if(nextNode->positions[p] == expectedPos){
                    posFound = true;
                    break;
                }
            }

            if(!posFound){
                matchedAll = false;
                break;
            }
        }

        if(matchedAll){
            phraseCount++;
        }
    }

    return phraseCount;
}

// Relevance formula using TF-IDF (Term Frequency * Inverse Document Frequency)
double SearchEngine::calculateScore(string word, int docId) const{
    PostingList* postings = invertedIndex.searchWord(word);
    if(postings == nullptr){
        return 0.0;
    }

    PostingNode* node = postings->findDoc(docId);
    if(node == nullptr){
        return 0.0;
    }

    int totalDocs = docManager.getDocumentCount();
    int docsWithWord = postings->getDocCount();
    double tf = (double)node->frequency;
    double idf = 1.0 + log((double)(totalDocs + 1) / (double)(docsWithWord + 1));

    return tf * idf;
}

// Insert all matching documents into MaxHeap, then extract highest scores first
vector<SearchResult> SearchEngine::rankWithHeap(vector<int> docIds, vector<string> terms, bool isPhrase){
    MaxHeap heap;

    for(int i = 0; i < (int)docIds.size(); i++){
        int docId = docIds[i];
        const DocumentInfo* doc = docManager.getDocumentById(docId);
        if(doc == nullptr){
            continue;
        }

        double totalScore = 0.0;
        int totalMatches = 0;

        if(isPhrase){
            int phraseHits = countPhraseMatches(terms, docId);
            if(phraseHits <= 0){
                continue;
            }
            totalMatches = phraseHits;
            for(int t = 0; t < (int)terms.size(); t++){
                totalScore += calculateScore(terms[t], docId);
            }
            totalScore += (phraseHits * 5.0); // Extra bonus for exact phrase match
        }
        else{
            for(int t = 0; t < (int)terms.size(); t++){
                PostingList* pList = invertedIndex.searchWord(terms[t]);
                if(pList != nullptr){
                    PostingNode* pNode = pList->findDoc(docId);
                    if(pNode != nullptr){
                        totalMatches += pNode->frequency;
                        totalScore += calculateScore(terms[t], docId);
                    }
                }
            }
        }

        // Round score to 2 decimal places
        totalScore = floor(totalScore * 100.0 + 0.5) / 100.0;
        SearchResult res(docId, doc->fileName, totalScore, totalMatches);
        heap.insert(res);
    }

    vector<SearchResult> ranked;
    while(!heap.isEmpty()){
        ranked.push_back(heap.extractMax());
    }
    return ranked;
}

vector<SearchResult> SearchEngine::searchSingleWord(string rawWord, bool recordHistory){
    string word = TextProcessor::normalizeWord(rawWord);
    vector<SearchResult> results;
    if(word.empty()){
        return results;
    }

    vector<int> docIds = getDocIdsForWord(word);
    vector<string> terms;
    terms.push_back(word);

    results = rankWithHeap(docIds, terms, false);

    if(recordHistory){
        searchHistory.push(word, "KEYWORD", (int)results.size());
        totalSearches++;
        lastSaveSucceeded = fileManager.saveHistoryToFile(searchHistory);
    }
    return results;
}

vector<SearchResult> SearchEngine::searchBooleanAnd(vector<string> rawTerms, bool recordHistory){
    vector<string> terms;
    string queryLabel = "";

    for(int i = 0; i < (int)rawTerms.size(); i++){
        string clean = TextProcessor::normalizeWord(rawTerms[i]);
        if(!clean.empty()){
            terms.push_back(clean);
            if(!queryLabel.empty()){
                queryLabel += " AND ";
            }
            queryLabel += clean;
        }
    }

    vector<SearchResult> results;
    if(terms.empty()){
        return results;
    }

    // Start with first word's documents, then intersect with each next word
    vector<int> commonDocs = getDocIdsForWord(terms[0]);
    for(int i = 1; i < (int)terms.size(); i++){
        vector<int> nextDocs = getDocIdsForWord(terms[i]);
        commonDocs = intersectDocSets(commonDocs, nextDocs);
    }

    results = rankWithHeap(commonDocs, terms, false);

    if(recordHistory){
        searchHistory.push(queryLabel, "BOOLEAN_AND", (int)results.size());
        totalSearches++;
        lastSaveSucceeded = fileManager.saveHistoryToFile(searchHistory);
    }
    return results;
}

vector<SearchResult> SearchEngine::searchBooleanOr(vector<string> rawTerms, bool recordHistory){
    vector<string> terms;
    string queryLabel = "";

    for(int i = 0; i < (int)rawTerms.size(); i++){
        string clean = TextProcessor::normalizeWord(rawTerms[i]);
        if(!clean.empty()){
            terms.push_back(clean);
            if(!queryLabel.empty()){
                queryLabel += " OR ";
            }
            queryLabel += clean;
        }
    }

    vector<SearchResult> results;
    if(terms.empty()){
        return results;
    }

    // Combine documents of all words using set union
    vector<int> combinedDocs;
    for(int i = 0; i < (int)terms.size(); i++){
        vector<int> nextDocs = getDocIdsForWord(terms[i]);
        combinedDocs = unionDocSets(combinedDocs, nextDocs);
    }

    results = rankWithHeap(combinedDocs, terms, false);

    if(recordHistory){
        searchHistory.push(queryLabel, "BOOLEAN_OR", (int)results.size());
        totalSearches++;
        lastSaveSucceeded = fileManager.saveHistoryToFile(searchHistory);
    }
    return results;
}

vector<SearchResult> SearchEngine::searchPhrase(string rawPhrase, bool recordHistory){
    vector<string> terms = TextProcessor::tokenize(rawPhrase);
    vector<SearchResult> results;
    if(terms.empty()){
        return results;
    }

    // First narrow down to documents containing all words in the phrase
    vector<int> candidateDocs = getDocIdsForWord(terms[0]);
    for(int i = 1; i < (int)terms.size(); i++){
        vector<int> nextDocs = getDocIdsForWord(terms[i]);
        candidateDocs = intersectDocSets(candidateDocs, nextDocs);
    }

    results = rankWithHeap(candidateDocs, terms, true);

    if(recordHistory){
        string cleanPhrase = "";
        for(int i = 0; i < (int)terms.size(); i++){
            if(i > 0){
                cleanPhrase += " ";
            }
            cleanPhrase += terms[i];
        }
        searchHistory.push("\"" + cleanPhrase + "\"", "PHRASE", (int)results.size());
        totalSearches++;
        lastSaveSucceeded = fileManager.saveHistoryToFile(searchHistory);
    }
    return results;
}

// Auto-detect whether user typed "phrase", AND query, OR query, or single word
QueryDescription SearchEngine::describeQuery(string rawQuery){
    QueryDescription query;
    string trimmed = TextProcessor::trim(rawQuery);
    if(trimmed.empty()){
        return query;
    }

    // Check if query starts and ends with double quotes -> Phrase Search
    int len = (int)trimmed.length();
    if(len >= 2 && trimmed[0] == '"' && trimmed[len - 1] == '"'){
        query.kind = QueryKind::Phrase;
        query.phraseText = trimmed.substr(1, len - 2);
        query.terms = TextProcessor::tokenize(query.phraseText);
        return query;
    }

    // Split query by spaces to check for AND / OR keywords
    vector<string> parts;
    string current = "";
    for(int i = 0; i < len; i++){
        if(isspace((unsigned char)trimmed[i])){
            if(!current.empty()){
                parts.push_back(current);
                current = "";
            }
        }
        else{
            current += trimmed[i];
        }
    }
    if(!current.empty()){
        parts.push_back(current);
    }

    bool hasAnd = false;
    bool hasOr = false;
    vector<string> terms;

    for(int i = 0; i < (int)parts.size(); i++){
        string upper = parts[i];
        for(int c = 0; c < (int)upper.length(); c++){
            upper[c] = (char)toupper((unsigned char)upper[c]);
        }

        if(upper == "AND"){
            hasAnd = true;
        }
        else if(upper == "OR"){
            hasOr = true;
        }
        else{
            string cleanTerm = TextProcessor::normalizeWord(parts[i]);
            if(!cleanTerm.empty()){
                terms.push_back(cleanTerm);
            }
        }
    }

    if(terms.empty()){
        return query;
    }

    query.terms = terms;
    if(hasAnd){
        query.kind = QueryKind::AllWords;
        query.mixesAndWithOr = hasOr;
    }
    else if(hasOr){
        query.kind = QueryKind::AnyWord;
    }
    else if(terms.size() == 1){
        query.kind = QueryKind::SingleWord;
    }
    else{
        query.kind = QueryKind::Phrase;
        query.phraseText = trimmed;
        query.terms = TextProcessor::tokenize(trimmed);
    }
    return query;
}

vector<SearchResult> SearchEngine::executeSmartQuery(string rawQuery, string& detectedMode){
    QueryDescription query = describeQuery(rawQuery);
    switch(query.kind){
        case QueryKind::AllWords:
            detectedMode = "Boolean AND Search";
            return searchBooleanAnd(query.terms, true);
        case QueryKind::AnyWord:
            detectedMode = "Boolean OR Search";
            return searchBooleanOr(query.terms, true);
        case QueryKind::SingleWord:
            detectedMode = "Single-Word Search";
            return searchSingleWord(query.terms[0], true);
        case QueryKind::Phrase:
            detectedMode = "Phrase Search";
            return searchPhrase(query.phraseText, true);
        case QueryKind::Invalid:
            break;
    }
    detectedMode = "INVALID";
    return vector<SearchResult>();
}

vector<string> SearchEngine::getAutocompleteSuggestions(string rawPrefix, int maxResults){
    string prefix = TextProcessor::normalizeWord(rawPrefix);
    if(prefix.empty()){
        return vector<string>();
    }
    return vocabularyTrie.getSuggestions(prefix, maxResults);
}

const HistoryStack& SearchEngine::getHistoryStack() const{
    return searchHistory;
}

bool SearchEngine::undoLastHistoryEntry(HistoryEntry& removedEntry){
    if(searchHistory.pop(removedEntry)){
        lastSaveSucceeded = fileManager.saveHistoryToFile(searchHistory);
        return true;
    }
    return false;
}

void SearchEngine::clearSearchHistory(){
    searchHistory.clear();
    lastSaveSucceeded = fileManager.saveHistoryToFile(searchHistory);
}

void SearchEngine::setSearchHistory(const vector<HistoryEntry>& newestFirst){
    searchHistory.clear();
    for(int i = (int)newestFirst.size() - 1; i >= 0; i--){
        searchHistory.push(newestFirst[i].queryText, newestFirst[i].queryType, newestFirst[i].resultCount);
    }
    lastSaveSucceeded = fileManager.saveHistoryToFile(searchHistory);
}

const DocumentManager& SearchEngine::getDocumentManager() const{
    return docManager;
}

int SearchEngine::getUniqueVocabularyCount() const{
    return invertedIndex.getUniqueWordCount();
}

int SearchEngine::getTotalSearchesPerformed() const{
    return totalSearches;
}

string SearchEngine::getDataDirectory() const{
    return fileManager.getDataDirectory();
}

bool SearchEngine::wasLastSaveSuccessful() const{
    return lastSaveSucceeded;
}

// Uses the same formulas as rankWithHeap, split into parts that can be shown
ScoreExplanation SearchEngine::explainScore(vector<string> terms, int docId, bool isPhrase) const{
    ScoreExplanation explanation;
    double total = 0.0;

    if(isPhrase){
        explanation.phraseMatches = countPhraseMatches(terms, docId);
        if(explanation.phraseMatches <= 0){
            return explanation;
        }
    }

    for(int t = 0; t < (int)terms.size(); t++){
        PostingList* postings = invertedIndex.searchWord(terms[t]);
        PostingNode* node = postings == nullptr ? nullptr : postings->findDoc(docId);
        if(node == nullptr){
            continue;
        }
        TermScore part;
        part.word = terms[t];
        part.occurrences = node->frequency;
        part.score = calculateScore(terms[t], docId);
        explanation.terms.push_back(part);
        total += part.score;
    }

    explanation.phraseBonus = explanation.phraseMatches * 5.0;
    total += explanation.phraseBonus;
    explanation.total = floor(total * 100.0 + 0.5) / 100.0;
    return explanation;
}

int SearchEngine::getDocumentCountForWord(string rawWord) const{
    PostingList* postings = invertedIndex.searchWord(TextProcessor::normalizeWord(rawWord));
    return postings == nullptr ? 0 : postings->getDocCount();
}

// Most frequent first; equally frequent words are in alphabetical order
vector<WordStatistic> SearchEngine::getMostFrequentWords(int maxWords, int minimumLength) const{
    vector<WordStatistic> words;
    for(int i = 0; i < invertedIndex.getTableSize(); i++){
        for(HashEntry* entry = invertedIndex.getBucketHead(i); entry != nullptr; entry = entry->next){
            if((int)entry->word.length() < minimumLength){
                continue;
            }
            WordStatistic statistic{entry->word, 0, entry->postings.getDocCount()};
            for(PostingNode* node = entry->postings.getHead(); node != nullptr; node = node->next){
                statistic.occurrences += node->frequency;
            }
            words.push_back(statistic);
        }
    }

    sort(words.begin(), words.end(), [](const WordStatistic& a, const WordStatistic& b){
        if(a.occurrences != b.occurrences){
            return a.occurrences > b.occurrences;
        }
        return a.word < b.word;
    });
    if((int)words.size() > maxWords){
        words.resize(maxWords < 0 ? 0 : maxWords);
    }
    return words;
}

vector<int> SearchEngine::getDocumentSpread() const{
    vector<int> spread(docManager.getDocumentCount(), 0);
    for(int i = 0; i < invertedIndex.getTableSize(); i++){
        for(HashEntry* entry = invertedIndex.getBucketHead(i); entry != nullptr; entry = entry->next){
            int documents = entry->postings.getDocCount();
            if(documents >= 1 && documents <= (int)spread.size()){
                spread[documents - 1]++;
            }
        }
    }
    return spread;
}
