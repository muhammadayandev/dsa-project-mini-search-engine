#ifndef HISTORY_STACK_H
#define HISTORY_STACK_H

#include <string>
#include <vector>

// Represents one saved search query
struct HistoryEntry{
    std::string queryText;
    std::string queryType;
    int resultCount;

    HistoryEntry(){
        queryText = "";
        queryType = "";
        resultCount = 0;
    }

    HistoryEntry(std::string q, std::string type, int count){
        queryText = q;
        queryType = type;
        resultCount = count;
    }
};

struct StackNode{
    HistoryEntry entry;
    StackNode* next;

    StackNode(HistoryEntry e){
        entry = e;
        next = nullptr;
    }
};

// Linked-list Stack (LIFO) for storing user search history
class HistoryStack{
private:
    StackNode* topNode;
    int count;

public:
    HistoryStack();
    ~HistoryStack();

    void push(std::string queryText, std::string queryType, int resultCount);
    bool pop(HistoryEntry& removedEntry);
    bool peek(HistoryEntry& topEntry) const;
    bool isEmpty() const;
    int getSize() const;
    std::vector<HistoryEntry> getAllFromTop() const;
    void clear();
};

#endif
