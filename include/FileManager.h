#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include <functional>
#include <ostream>
#include <string>
#include <vector>
#include "HashTable.h"
#include "Trie.h"
#include "HistoryStack.h"
#include "DocumentManager.h"

// Handles saving and loading index.dat, history.txt, and doc_list.txt.
// index.meta records which documents index.dat was built from. It is a separate file,
// so the index.dat format is unchanged and older builds can still read it.
class FileManager{
private:
    std::string dataDirectory;
    std::string indexFilePath;
    std::string indexInfoFilePath;
    std::string historyFilePath;
    std::string docListFilePath;

    // Write to a temporary file first, then swap it in, so a crash or a full disk
    // can never leave a half-written file in place of a good one
    static bool writeSafely(const std::string& filePath, const std::function<void(std::ostream&)>& write);
    static bool fingerprintFile(const std::string& filePath, unsigned long long& fingerprint);

public:
    FileManager(std::string directory = "data");

    void setDataDirectory(std::string directory);
    std::string getDataDirectory() const;

    bool saveIndexToFile(const HashTable& indexTable, const DocumentManager& docManager) const;
    bool loadIndexFromFile(HashTable& indexTable, Trie& vocabularyTrie, int expectedDocCount, int expectedTotalWords = -1) const;

    bool saveIndexInfo(unsigned long long documentsFingerprint) const;
    bool isIndexCurrent(unsigned long long documentsFingerprint) const;

    bool saveHistoryToFile(const HistoryStack& historyStack) const;
    bool loadHistoryFromFile(HistoryStack& historyStack) const;

    bool saveDocumentList(std::vector<std::string> fileNames) const;
    std::vector<std::string> loadDocumentList() const;
};

#endif
