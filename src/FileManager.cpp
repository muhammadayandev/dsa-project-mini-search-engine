#include "../include/FileManager.h"
#include "../include/PathUtil.h"
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <thread>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
using namespace std;

FileManager::FileManager(string directory){
    setDataDirectory(directory);
}

void FileManager::setDataDirectory(string directory){
    dataDirectory = directory;
    indexFilePath = directory + "/index.dat";
    indexInfoFilePath = directory + "/index.meta";
    historyFilePath = directory + "/history.txt";
    docListFilePath = directory + "/doc_list.txt";
}

string FileManager::getDataDirectory() const{
    return dataDirectory;
}

bool FileManager::writeSafely(const string& filePath, const function<void(ostream&)>& write){
    filesystem::path target = PathUtil::toPath(filePath);
    filesystem::path temporary = target;
    temporary += ".tmp";
    error_code error;

    {
        ofstream outFile(temporary);
        if(!outFile.is_open()){
            return false;
        }
        write(outFile);
        outFile.flush();
        if(!outFile.good()){
            outFile.close();
            filesystem::remove(temporary, error);
            return false;
        }
    }

    // A sync or antivirus program may hold the old file for a moment, so try again briefly
    for(int attempt = 0; attempt < 10; attempt++){
        filesystem::rename(temporary, target, error);
        if(!error){
            return true;
        }
        this_thread::sleep_for(chrono::milliseconds(50));
    }
    filesystem::remove(temporary, error);
    return false;
}

// Save the inverted index (Hash Table + Posting Lists) to index.dat
bool FileManager::saveIndexToFile(const HashTable& indexTable, const DocumentManager& docManager) const{
    return writeSafely(indexFilePath, [&](ostream& outFile){
        outFile << "DOC_COUNT " << docManager.getDocumentCount() << "\n";
        outFile << "WORD_COUNT " << indexTable.getUniqueWordCount() << "\n";

        // Format per line: word docId frequency posCount pos1 pos2 ...
        int tableSize = indexTable.getTableSize();
        for(int i = 0; i < tableSize; i++){
            HashEntry* entry = indexTable.getBucketHead(i);
            while(entry != nullptr){
                PostingNode* pNode = entry->postings.getHead();
                while(pNode != nullptr){
                    outFile << entry->word << " " << pNode->docId << " " << pNode->frequency << " " << pNode->positions.size();
                    for(int k = 0; k < (int)pNode->positions.size(); k++){
                        outFile << " " << pNode->positions[k];
                    }
                    outFile << "\n";
                    pNode = pNode->next;
                }
                entry = entry->next;
            }
        }
    });
}

// Load saved index from disk if it is complete and matches the documents.
// Returns false, with both structures empty, if anything about the file looks wrong.
bool FileManager::loadIndexFromFile(HashTable& indexTable, Trie& vocabularyTrie, int expectedDocCount, int expectedTotalWords) const{
    indexTable.clear();
    vocabularyTrie.clear();

    ifstream inFile(PathUtil::toPath(indexFilePath));
    if(!inFile.is_open()){
        return false;
    }

    string label1, label2;
    int savedDocCount = 0;
    int savedWordCount = 0;

    if(!(inFile >> label1 >> savedDocCount) || label1 != "DOC_COUNT"){
        inFile.close();
        return false;
    }
    if(!(inFile >> label2 >> savedWordCount) || label2 != "WORD_COUNT"){
        inFile.close();
        return false;
    }

    // Rebuild index if document count changed
    if(savedDocCount != expectedDocCount || savedDocCount == 0){
        inFile.close();
        return false;
    }

    string word;
    string previousWord;
    int previousDocId = 0;
    long long totalWords = 0;
    bool valid = true;

    while(valid && inFile >> word){
        int docId = 0;
        int frequency = 0;
        int posCount = 0;
        valid = (bool)(inFile >> docId >> frequency >> posCount)
            && docId >= 1 && docId <= savedDocCount
            && frequency >= 1 && posCount == frequency
            && (word != previousWord || docId > previousDocId);

        vector<int> positions;
        for(int i = 0; valid && i < posCount; i++){
            int pos = 0;
            valid = (bool)(inFile >> pos) && pos >= 0 && (i == 0 || pos > positions[i - 1]);
            positions.push_back(pos);
        }
        if(valid){
            indexTable.insertLoadedPosting(word, docId, frequency, positions);
            vocabularyTrie.insert(word);
            totalWords += frequency;
            previousWord = word;
            previousDocId = docId;
        }
    }

    // Every saved line ends with a line break, so a missing one means the end was cut off
    char lastCharacter = 0;
    inFile.clear();
    inFile.seekg(-1, ios::end);
    inFile.get(lastCharacter);
    inFile.close();
    valid = valid && lastCharacter == '\n';

    valid = valid && indexTable.getUniqueWordCount() > 0
        && indexTable.getUniqueWordCount() == savedWordCount
        && (expectedTotalWords < 0 || totalWords == expectedTotalWords);
    if(!valid){
        indexTable.clear();
        vocabularyTrie.clear();
    }
    return valid;
}

// FNV-1a hash of a file's bytes
bool FileManager::fingerprintFile(const string& filePath, unsigned long long& fingerprint){
    ifstream inFile(PathUtil::toPath(filePath), ios::binary);
    if(!inFile.is_open()){
        return false;
    }
    fingerprint = 14695981039346656037ULL;
    char buffer[65536];
    while(inFile.read(buffer, sizeof(buffer)) || inFile.gcount() > 0){
        for(streamsize i = 0; i < inFile.gcount(); i++){
            fingerprint = (fingerprint ^ (unsigned char)buffer[i]) * 1099511628211ULL;
        }
    }
    return true;
}

// Note which documents the current index.dat belongs to
bool FileManager::saveIndexInfo(unsigned long long documentsFingerprint) const{
    unsigned long long indexFingerprint = 0;
    if(!fingerprintFile(indexFilePath, indexFingerprint)){
        return false;
    }
    return writeSafely(indexInfoFilePath, [&](ostream& outFile){
        outFile << "INDEX_META 1\n";
        outFile << "DOCUMENTS " << documentsFingerprint << "\n";
        outFile << "INDEX " << indexFingerprint << "\n";
    });
}

// True only if index.dat is untouched since it was saved for exactly these documents
bool FileManager::isIndexCurrent(unsigned long long documentsFingerprint) const{
    ifstream inFile(PathUtil::toPath(indexInfoFilePath));
    string label1, label2, label3;
    int version = 0;
    unsigned long long savedDocuments = 0;
    unsigned long long savedIndex = 0;
    if(!(inFile >> label1 >> version >> label2 >> savedDocuments >> label3 >> savedIndex)){
        return false;
    }
    unsigned long long actualIndex = 0;
    return label1 == "INDEX_META" && version == 1 && label2 == "DOCUMENTS" && label3 == "INDEX"
        && savedDocuments == documentsFingerprint
        && fingerprintFile(indexFilePath, actualIndex) && savedIndex == actualIndex;
}

// Save search history stack to history.txt (oldest first so LIFO order stays same on reload)
bool FileManager::saveHistoryToFile(const HistoryStack& historyStack) const{
    vector<HistoryEntry> entries = historyStack.getAllFromTop();
    return writeSafely(historyFilePath, [&](ostream& outFile){
        for(int i = (int)entries.size() - 1; i >= 0; i--){
            outFile << entries[i].queryType << "|" << entries[i].resultCount << "|" << entries[i].queryText << "\n";
        }
    });
}

bool FileManager::loadHistoryFromFile(HistoryStack& historyStack) const{
    ifstream inFile(PathUtil::toPath(historyFilePath));
    if(!inFile.is_open()){
        return false;
    }

    historyStack.clear();
    string line;
    while(getline(inFile, line)){
        if(line.empty()){
            continue;
        }
        size_t firstBar = line.find('|');
        if(firstBar == string::npos){
            continue;
        }
        size_t secondBar = line.find('|', firstBar + 1);
        if(secondBar == string::npos){
            continue;
        }

        string queryType = line.substr(0, firstBar);
        string countStr = line.substr(firstBar + 1, secondBar - firstBar - 1);
        string queryText = line.substr(secondBar + 1);
        int resultCount = atoi(countStr.c_str());

        historyStack.push(queryText, queryType, resultCount);
    }

    inFile.close();
    return true;
}

bool FileManager::saveDocumentList(vector<string> fileNames) const{
    return writeSafely(docListFilePath, [&](ostream& outFile){
        for(int i = 0; i < (int)fileNames.size(); i++){
            outFile << fileNames[i] << "\n";
        }
    });
}

vector<string> FileManager::loadDocumentList() const{
    vector<string> list;
    ifstream inFile(PathUtil::toPath(docListFilePath));
    if(!inFile.is_open()){
        return list;
    }

    string line;
    while(getline(inFile, line)){
        if(!line.empty()){
            list.push_back(line);
        }
    }
    inFile.close();
    return list;
}

// ---- PathUtil. It lives in this file so that build commands which list every
// source file by name, such as .vscode/tasks.json, keep working unchanged.

filesystem::path PathUtil::toPath(const string& text){
#ifdef _WIN32
    if(text.empty()){
        return filesystem::path();
    }
    unsigned int codePage = CP_UTF8;
    int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), (int)text.size(), nullptr, 0);
    if(length == 0){
        codePage = CP_ACP;
        length = MultiByteToWideChar(CP_ACP, 0, text.data(), (int)text.size(), nullptr, 0);
    }
    wstring wide(length, L'\0');
    MultiByteToWideChar(codePage, 0, text.data(), (int)text.size(), &wide[0], length);
    return filesystem::path(wide);
#else
    return filesystem::path(text);
#endif
}

string PathUtil::toText(const filesystem::path& path){
    return path.u8string();
}
