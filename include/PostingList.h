#ifndef POSTING_LIST_H
#define POSTING_LIST_H

#include <vector>

// One node in the posting list stores a document's ID, word count, and word positions
struct PostingNode{
    int docId;
    int frequency;
    std::vector<int> positions;
    PostingNode* next;

    PostingNode(int id, int pos){
        docId = id;
        frequency = 1;
        positions.push_back(pos);
        next = nullptr;
    }

    PostingNode(int id, int freq, std::vector<int> posList){
        docId = id;
        frequency = freq;
        positions = posList;
        next = nullptr;
    }
};

// Singly linked list that stores all documents where a word appears
class PostingList{
private:
    PostingNode* head;
    PostingNode* tail;   // Last node, so new documents are attached without walking the list
    int highestDocId;    // A larger ID than this cannot be in the list yet
    int docCount;

    void attachAtEnd(PostingNode* newNode);

public:
    PostingList();
    ~PostingList();

    void addOccurrence(int docId, int position);
    void addLoadedNode(int docId, int frequency, std::vector<int> positions);
    PostingNode* findDoc(int docId) const;
    PostingNode* getHead() const;
    int getDocCount() const;
    void clear();
};

#endif
