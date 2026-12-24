#ifndef DOCUMENT_MANAGER_H
#define DOCUMENT_MANAGER_H

#include <string>
#include <vector>

// Stores metadata and text content of one loaded document
struct DocumentInfo{
    int docId;
    std::string fileName;
    std::string filePath;
    int totalWords;
    std::string content;

    DocumentInfo(){
        docId = -1;
        fileName = "";
        filePath = "";
        totalWords = 0;
        content = "";
    }

    DocumentInfo(int id, std::string name, std::string path, int words, std::string text){
        docId = id;
        fileName = name;
        filePath = path;
        totalWords = words;
        content = text;
    }
};

// Why loading a document worked or not
enum class DocumentLoadResult{
    Loaded,
    FileNotReadable,
    DuplicateName
};

// Manages the local collection of .txt files
class DocumentManager{
private:
    std::vector<DocumentInfo> documents;
    std::string docsDirectory;

    std::string extractFileName(std::string path) const;
    static bool readTextFile(const std::string& filePath, std::string& content);

public:
    DocumentManager();

    void setDocsDirectory(std::string directory);
    std::string getDocsDirectory() const;

    bool loadDocumentFromFile(std::string filePath);
    DocumentLoadResult loadDocument(std::string filePath);
    bool hasDocumentNamed(std::string fileName) const;

    // Read every file again and keep the document IDs. A file that can no longer be
    // read keeps its last known text. Returns how many files could not be read.
    int reloadFromDisk();

    // Changes whenever a document is added, removed, renamed or edited
    unsigned long long getContentFingerprint() const;

    int loadDefaultCollection(std::vector<std::string> fileNames);
    const DocumentInfo* getDocumentById(int docId) const;
    const std::vector<DocumentInfo>& getAllDocuments() const;
    int getDocumentCount() const;
    int getTotalWordsAcrossDocs() const;
    std::string getSnippet(int docId, std::string term) const;
    void clear();
};

#endif
