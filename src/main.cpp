#include <iostream>
#include <string>
#include <vector>
#include <iomanip>
#include <cctype>
#include <cstdlib>
#include "../include/SearchEngine.h"
#include "../include/TextProcessor.h"
using namespace std;

void printHeader(){
    cout << "\n============================================================\n";
    cout << "                    MINI SEARCH ENGINE                      \n";
    cout << "       FAST-NUCES Data Structures Semester Project          \n";
    cout << "============================================================\n";
}

void printMenu(){
    cout << "\n------------------------ MAIN MENU -------------------------\n";
    cout << " 1. Single-Word Keyword Search\n";
    cout << " 2. Boolean AND Search (2 or 3 terms)\n";
    cout << " 3. Boolean OR Search  (2 or 3 terms)\n";
    cout << " 4. Exact Phrase Search (Positional Matching)\n";
    cout << " 5. Smart Unified Search Bar (Auto-detects AND, OR, \"phrase\")\n";
    cout << " 6. Prefix Autocomplete (Trie Suggestions)\n";
    cout << " 7. View / Manage Search History (Stack - LIFO)\n";
    cout << " 8. View Indexed Documents & Read Document Content\n";
    cout << " 9. Add New Text Document & Rebuild Index\n";
    cout << "10. View Search Engine Statistics\n";
    cout << " 0. Exit Application\n";
    cout << "------------------------------------------------------------\n";
    cout << "Enter your choice (0-10): ";
}

// Helper to check if user input is a positive integer (for Doc ID input)
int parsePositiveInt(string text){
    text = TextProcessor::trim(text);
    if(text.empty()){
        return -1;
    }
    for(int i = 0; i < (int)text.length(); i++){
        if(!isdigit((unsigned char)text[i])){
            return -1;
        }
    }
    return atoi(text.c_str());
}

// Display search results already sorted from highest to lowest score by MaxHeap
void displayResults(vector<SearchResult> results, const SearchEngine& engine, string previewTerm){
    if(results.empty()){
        cout << "\n[!] No matching documents found for your query.\n";
        return;
    }

    cout << "\nFound " << results.size() << " matching document(s) (Ranked by Max Heap):\n";
    cout << "--------------------------------------------------------------------\n";
    cout << left << setw(6) << "Rank"
         << setw(8) << "Doc ID"
         << setw(36) << "Document Name"
         << setw(10) << "Matches"
         << "Score\n";
    cout << "--------------------------------------------------------------------\n";

    for(int i = 0; i < (int)results.size(); i++){
        cout << left << setw(6) << (i + 1)
             << setw(8) << results[i].docId
             << setw(36) << results[i].docName
             << setw(10) << results[i].matchCount
             << fixed << setprecision(2) << results[i].score << "\n";

        if(!previewTerm.empty()){
            string snippet = engine.getDocumentManager().getSnippet(results[i].docId, previewTerm);
            if(!snippet.empty()){
                cout << "      Preview: \"" << snippet << "\"\n";
            }
        }
    }
    cout << "--------------------------------------------------------------------\n";
}

// Option 1: Look up a single word in the Hash Table inverted index
void handleSingleWordSearch(SearchEngine& engine){
    cout << "\n--- Single-Word Keyword Search ---\n";
    cout << "Enter a keyword to search: ";
    string word;
    getline(cin, word);

    string cleaned = TextProcessor::normalizeWord(word);
    if(cleaned.empty()){
        cout << "[Error] Invalid or empty keyword entered.\n";
        return;
    }

    vector<SearchResult> results = engine.searchSingleWord(cleaned, true);
    displayResults(results, engine, cleaned);

    // If no result found, suggest words starting with first 3 letters from Trie
    if(results.empty()){
        vector<string> suggestions = engine.getAutocompleteSuggestions(cleaned.substr(0, 3), 5);
        if(!suggestions.empty()){
            cout << "Did you mean one of these indexed words? ";
            for(int i = 0; i < (int)suggestions.size(); i++){
                cout << suggestions[i];
                if(i + 1 < (int)suggestions.size()){
                    cout << ", ";
                }
                else{
                    cout << "\n";
                }
            }
        }
    }
}

// Options 2 & 3: Boolean AND (intersection) and OR (union) for 2 or 3 terms
void handleBooleanSearch(SearchEngine& engine, bool isAnd){
    if(isAnd){
        cout << "\n--- Boolean AND Search (Set Intersection) ---\n";
    }
    else{
        cout << "\n--- Boolean OR Search (Set Union) ---\n";
    }

    cout << "How many terms do you want to combine (2 or 3)? ";
    string countInput;
    getline(cin, countInput);
    countInput = TextProcessor::trim(countInput);

    int termCount = 2;
    if(countInput == "3"){
        termCount = 3;
    }
    else if(countInput != "2"){
        cout << "[Info] Defaulting to 2 terms.\n";
        termCount = 2;
    }

    vector<string> terms;
    for(int i = 1; i <= termCount; i++){
        cout << "Enter term " << i << ": ";
        string term;
        getline(cin, term);
        string cleaned = TextProcessor::normalizeWord(term);
        if(cleaned.empty()){
            cout << "[Error] Term cannot be empty. Operation cancelled.\n";
            return;
        }
        terms.push_back(cleaned);
    }

    vector<SearchResult> results;
    if(isAnd){
        results = engine.searchBooleanAnd(terms, true);
    }
    else{
        results = engine.searchBooleanOr(terms, true);
    }

    displayResults(results, engine, terms[0]);
}

// Option 4: Check consecutive word positions in documents
void handlePhraseSearch(SearchEngine& engine){
    cout << "\n--- Exact Phrase Search (Positional Matching) ---\n";
    cout << "Enter an exact phrase (e.g., data structures, binary search tree): ";
    string phrase;
    getline(cin, phrase);

    vector<string> tokens = TextProcessor::tokenize(phrase);
    if(tokens.empty()){
        cout << "[Error] Invalid or empty phrase entered.\n";
        return;
    }

    vector<SearchResult> results = engine.searchPhrase(phrase, true);
    displayResults(results, engine, tokens[0]);
}

// Option 5: Single search bar that detects AND, OR, "phrase", or single keyword
void handleSmartSearch(SearchEngine& engine){
    cout << "\n--- Smart Unified Search Bar ---\n";
    cout << "Examples:\n";
    cout << "  - Single word : hash\n";
    cout << "  - Boolean AND : hash AND collision AND table\n";
    cout << "  - Boolean OR  : stack OR queue OR heap\n";
    cout << "  - Exact Phrase: \"inverted index\"\n";
    cout << "Enter query: ";

    string query;
    getline(cin, query);

    string detectedMode = "";
    vector<SearchResult> results = engine.executeSmartQuery(query, detectedMode);

    if(detectedMode == "INVALID"){
        cout << "[Error] Please enter a valid search query.\n";
        return;
    }

    cout << "[Detected Mode: " << detectedMode << "]\n";
    vector<string> tokens = TextProcessor::tokenize(query);
    string previewWord = "";
    if(!tokens.empty()){
        previewWord = tokens[0];
    }
    displayResults(results, engine, previewWord);
}

// Option 6: Prefix autocomplete using Trie traversal
void handleAutocomplete(SearchEngine& engine){
    cout << "\n--- Prefix Autocomplete (Trie Traversal) ---\n";
    cout << "Enter a word prefix (e.g., sea, ha, tr, in): ";
    string prefix;
    getline(cin, prefix);

    string cleanPrefix = TextProcessor::normalizeWord(prefix);
    if(cleanPrefix.empty()){
        cout << "[Error] Please enter valid alphanumeric characters.\n";
        return;
    }

    vector<string> suggestions = engine.getAutocompleteSuggestions(cleanPrefix, 15);
    if(suggestions.empty()){
        cout << "[!] No indexed vocabulary words start with prefix \"" << cleanPrefix << "\".\n";
        return;
    }

    cout << "\nAutocomplete suggestions for \"" << cleanPrefix << "\":\n";
    for(int i = 0; i < (int)suggestions.size(); i++){
        cout << "  " << (i + 1) << ". " << suggestions[i] << "\n";
    }
}

// Option 7: Show LIFO history stack and allow pop/clear operations
void handleSearchHistory(SearchEngine& engine){
    cout << "\n--- Search History (Stack - Most Recent First) ---\n";
    const HistoryStack& history = engine.getHistoryStack();

    if(history.isEmpty()){
        cout << "[Info] Search history is currently empty.\n";
        return;
    }

    vector<HistoryEntry> entries = history.getAllFromTop();
    cout << "--------------------------------------------------------------------\n";
    cout << left << setw(6) << "No."
         << setw(16) << "Query Type"
         << setw(34) << "Search Query"
         << "Matches\n";
    cout << "--------------------------------------------------------------------\n";

    for(int i = 0; i < (int)entries.size(); i++){
        cout << left << setw(6) << (i + 1)
             << setw(16) << entries[i].queryType
             << setw(34) << entries[i].queryText
             << entries[i].resultCount << "\n";
    }
    cout << "--------------------------------------------------------------------\n";

    cout << "\nHistory Options:\n";
    cout << " 1. Pop (Remove) most recent search from Stack\n";
    cout << " 2. Clear entire search history\n";
    cout << " 0. Return to Main Menu\n";
    cout << "Select option: ";

    string subChoice;
    getline(cin, subChoice);
    subChoice = TextProcessor::trim(subChoice);

    if(subChoice == "1"){
        HistoryEntry removed;
        if(engine.undoLastHistoryEntry(removed)){
            cout << "[Success] Popped most recent query: " << removed.queryText << "\n";
        }
    }
    else if(subChoice == "2"){
        engine.clearSearchHistory();
        cout << "[Success] All search history has been cleared.\n";
    }
}

// Option 8: List all loaded documents and let user read any document
void handleViewDocuments(const SearchEngine& engine){
    cout << "\n--- Indexed Document Collection ---\n";
    const vector<DocumentInfo>& docs = engine.getDocumentManager().getAllDocuments();

    if(docs.empty()){
        cout << "[!] No documents are currently indexed.\n";
        return;
    }

    cout << "--------------------------------------------------------------------\n";
    cout << left << setw(8) << "Doc ID"
         << setw(38) << "File Name"
         << "Word Count\n";
    cout << "--------------------------------------------------------------------\n";

    for(int i = 0; i < (int)docs.size(); i++){
        cout << left << setw(8) << docs[i].docId
             << setw(38) << docs[i].fileName
             << docs[i].totalWords << "\n";
    }
    cout << "--------------------------------------------------------------------\n";

    cout << "Enter a Doc ID to read its full content (or 0 to go back): ";
    string idInput;
    getline(cin, idInput);

    int docId = parsePositiveInt(idInput);
    if(docId <= 0){
        return;
    }

    const DocumentInfo* doc = engine.getDocumentManager().getDocumentById(docId);
    if(doc == nullptr){
        cout << "[Error] Document ID not found.\n";
        return;
    }

    cout << "\n================ " << doc->fileName << " ================\n";
    cout << doc->content << "\n";
    cout << "============================================================\n";
}

// Option 9: Add a new .txt file and rebuild index.dat
void handleAddDocument(SearchEngine& engine){
    cout << "\n--- Add New Document & Rebuild Index ---\n";
    cout << "Enter path to a .txt file (e.g., data/docs/my_notes.txt)\n";
    cout << "or press Enter to force rebuild index of existing collection: ";
    string path;
    getline(cin, path);
    path = TextProcessor::trim(path);

    if(path.empty()){
        engine.rebuildIndex();
        cout << "[Success] Inverted index and Trie have been rebuilt and saved to data/index.dat.\n";
        return;
    }

    if(engine.addNewDocument(path)){
        cout << "[Success] Document loaded and index rebuilt successfully!\n";
    }
    else{
        cout << "[Error] Could not open file or document with same file name is already indexed.\n";
    }
}

// Option 10: Print summary statistics
void handleStatistics(const SearchEngine& engine){
    cout << "\n--- Search Engine & Index Statistics ---\n";
    cout << "------------------------------------------------------------\n";
    cout << " Total Indexed Documents    : " << engine.getDocumentManager().getDocumentCount() << "\n";
    cout << " Total Words Across Docs    : " << engine.getDocumentManager().getTotalWordsAcrossDocs() << "\n";
    cout << " Unique Vocabulary Words    : " << engine.getUniqueVocabularyCount() << "\n";
    cout << " Total Searches Performed   : " << engine.getTotalSearchesPerformed() << "\n";
    cout << " Current History Stack Size : " << engine.getHistoryStack().getSize() << "\n";
    cout << " Persistent Index File      : data/index.dat\n";
    cout << " Persistent History File    : data/history.txt\n";
    cout << "------------------------------------------------------------\n";
}

int main(){
    SearchEngine engine;
    engine.initializeSystem();

    printHeader();
    cout << "[System Ready] Loaded " << engine.getDocumentManager().getDocumentCount()
         << " documents and " << engine.getUniqueVocabularyCount() << " unique indexed terms.\n";

    while(true){
        printMenu();
        string choice;
        if(!getline(cin, choice)){
            break;
        }
        choice = TextProcessor::trim(choice);

        if(choice == "0"){
            cout << "\nSaving state and exiting Mini Search Engine. Goodbye!\n";
            break;
        }
        else if(choice == "1"){
            handleSingleWordSearch(engine);
        }
        else if(choice == "2"){
            handleBooleanSearch(engine, true);
        }
        else if(choice == "3"){
            handleBooleanSearch(engine, false);
        }
        else if(choice == "4"){
            handlePhraseSearch(engine);
        }
        else if(choice == "5"){
            handleSmartSearch(engine);
        }
        else if(choice == "6"){
            handleAutocomplete(engine);
        }
        else if(choice == "7"){
            handleSearchHistory(engine);
        }
        else if(choice == "8"){
            handleViewDocuments(engine);
        }
        else if(choice == "9"){
            handleAddDocument(engine);
        }
        else if(choice == "10"){
            handleStatistics(engine);
        }
        else{
            cout << "\n[Error] Invalid menu choice. Please enter a number between 0 and 10.\n";
        }
    }

    return 0;
}
