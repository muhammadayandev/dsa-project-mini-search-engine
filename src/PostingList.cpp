#include "../include/PostingList.h"
using namespace std;

PostingList::PostingList(){
    head = nullptr;
    tail = nullptr;
    highestDocId = -1;
    docCount = 0;
}

PostingList::~PostingList(){
    clear();
}

// Attach a new document node at the end in O(1) using the tail pointer
void PostingList::attachAtEnd(PostingNode* newNode){
    if(head == nullptr || newNode->docId > highestDocId){
        highestDocId = newNode->docId;
    }
    if(head == nullptr){
        head = newNode;
    }
    else{
        tail->next = newNode;
    }
    tail = newNode;
    docCount++;
}

// Add a word occurrence for a document; update frequency if doc already exists.
// Documents are indexed in increasing ID order, so the word nearly always belongs
// to the last node or to a new one. The full scan is kept for any other order.
void PostingList::addOccurrence(int docId, int position){
    PostingNode* existing = nullptr;
    if(tail != nullptr && tail->docId == docId){
        existing = tail;
    }
    else if(head != nullptr && docId <= highestDocId){
        existing = findDoc(docId);
    }

    if(existing != nullptr){
        existing->frequency++;
        existing->positions.push_back(position);
        return;
    }

    // Document not in list yet, attach new node at the end
    attachAtEnd(new PostingNode(docId, position));
}

// Used when reloading saved index data from index.dat
void PostingList::addLoadedNode(int docId, int frequency, vector<int> positions){
    attachAtEnd(new PostingNode(docId, frequency, positions));
}

// Linear search inside the linked list for a given document ID
PostingNode* PostingList::findDoc(int docId) const{
    PostingNode* curr = head;
    while(curr != nullptr){
        if(curr->docId == docId){
            return curr;
        }
        curr = curr->next;
    }
    return nullptr;
}

PostingNode* PostingList::getHead() const{
    return head;
}

int PostingList::getDocCount() const{
    return docCount;
}

void PostingList::clear(){
    PostingNode* curr = head;
    while(curr != nullptr){
        PostingNode* temp = curr;
        curr = curr->next;
        delete temp;
    }
    head = nullptr;
    tail = nullptr;
    highestDocId = -1;
    docCount = 0;
}
