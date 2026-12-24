#include "../include/DocumentManager.h"
#include "../include/PathUtil.h"
#include "../include/TextProcessor.h"
#include <fstream>
using namespace std;

DocumentManager::DocumentManager(){
    docsDirectory = "data/docs";
}

void DocumentManager::setDocsDirectory(string directory){
    docsDirectory = directory;
}

string DocumentManager::getDocsDirectory() const{
    return docsDirectory;
}

// Get just the file name from a full path (e.g. "data/docs/doc1.txt" -> "doc1.txt")
string DocumentManager::extractFileName(string path) const{
    int pos = -1;
    for(int i = (int)path.length() - 1; i >= 0; i--){
        if(path[i] == '/' || path[i] == '\\'){
            pos = i;
            break;
        }
    }
    if(pos == -1){
        return path;
    }
    return path.substr(pos + 1);
}

// Read a whole text file line by line into a single string
bool DocumentManager::readTextFile(const string& filePath, string& content){
    filesystem::path path = PathUtil::toPath(filePath);
    error_code ignored;
    if(!filesystem::is_regular_file(path, ignored)){
        return false;
    }
    ifstream inFile(path);
    if(!inFile.is_open()){
        return false;
    }

    content = "";
    string line;
    while(getline(inFile, line)){
        if(!content.empty()){
            content += "\n";
        }
        content += line;
    }
    return !inFile.bad();
}

bool DocumentManager::hasDocumentNamed(string fileName) const{
    for(int i = 0; i < (int)documents.size(); i++){
        if(documents[i].fileName == fileName){
            return true;
        }
    }
    return false;
}

bool DocumentManager::loadDocumentFromFile(string filePath){
    return loadDocument(filePath) == DocumentLoadResult::Loaded;
}

// Read a .txt file from disk and add it to the document list
DocumentLoadResult DocumentManager::loadDocument(string filePath){
    string content;
    if(!readTextFile(filePath, content)){
        return DocumentLoadResult::FileNotReadable;
    }

    // Prevent duplicate documents with the same file name
    string fileName = extractFileName(filePath);
    if(hasDocumentNamed(fileName)){
        return DocumentLoadResult::DuplicateName;
    }

    vector<string> tokens = TextProcessor::tokenize(content);
    int newDocId = (int)documents.size() + 1;

    DocumentInfo info(newDocId, fileName, filePath, (int)tokens.size(), content);
    documents.push_back(info);
    return DocumentLoadResult::Loaded;
}

int DocumentManager::reloadFromDisk(){
    int unreadable = 0;
    for(int i = 0; i < (int)documents.size(); i++){
        string content;
        if(!readTextFile(documents[i].filePath, content)){
            unreadable++;
            continue;
        }
        documents[i].content = content;
        documents[i].totalWords = (int)TextProcessor::tokenize(content).size();
    }
    return unreadable;
}

// FNV-1a hash over every file name and text, in document order
unsigned long long DocumentManager::getContentFingerprint() const{
    unsigned long long hash = 14695981039346656037ULL;
    for(int i = 0; i < (int)documents.size(); i++){
        const string* parts[2] = {&documents[i].fileName, &documents[i].content};
        for(int p = 0; p < 2; p++){
            for(size_t c = 0; c <= parts[p]->size(); c++){
                // The extra zero byte separates one part from the next
                unsigned char byte = c < parts[p]->size() ? (unsigned char)(*parts[p])[c] : 0;
                hash = (hash ^ byte) * 1099511628211ULL;
            }
        }
    }
    return hash;
}

int DocumentManager::loadDefaultCollection(vector<string> fileNames){
    int loadedCount = 0;
    for(int i = 0; i < (int)fileNames.size(); i++){
        string fullPath = docsDirectory + "/" + fileNames[i];
        if(loadDocumentFromFile(fullPath)){
            loadedCount++;
        }
    }
    return loadedCount;
}

const DocumentInfo* DocumentManager::getDocumentById(int docId) const{
    for(int i = 0; i < (int)documents.size(); i++){
        if(documents[i].docId == docId){
            return &(documents[i]);
        }
    }
    return nullptr;
}

const vector<DocumentInfo>& DocumentManager::getAllDocuments() const{
    return documents;
}

int DocumentManager::getDocumentCount() const{
    return (int)documents.size();
}

int DocumentManager::getTotalWordsAcrossDocs() const{
    int total = 0;
    for(int i = 0; i < (int)documents.size(); i++){
        total += documents[i].totalWords;
    }
    return total;
}

// Return a short text preview around the searched word
string DocumentManager::getSnippet(int docId, string term) const{
    const DocumentInfo* doc = getDocumentById(docId);
    if(doc == nullptr || doc->content.empty()){
        return "";
    }

    string lowerContent = TextProcessor::toLowerCase(doc->content);
    string lowerTerm = TextProcessor::toLowerCase(term);

    size_t foundPos = lowerContent.find(lowerTerm);
    int pos = 0;
    if(foundPos != string::npos){
        pos = (int)foundPos;
    }

    int start = 0;
    if(pos > 35){
        start = pos - 35;
    }

    int length = 90;
    if(start + length > (int)doc->content.length()){
        length = (int)doc->content.length() - start;
    }

    string snippet = doc->content.substr(start, length);
    for(int i = 0; i < (int)snippet.length(); i++){
        if(snippet[i] == '\n' || snippet[i] == '\r'){
            snippet[i] = ' ';
        }
    }

    if(start > 0){
        snippet = "..." + snippet;
    }
    if(start + length < (int)doc->content.length()){
        snippet = snippet + "...";
    }
    return snippet;
}

void DocumentManager::clear(){
    documents.clear();
}
