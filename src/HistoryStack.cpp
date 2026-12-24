#include "../include/HistoryStack.h"
using namespace std;

HistoryStack::HistoryStack(){
    topNode = nullptr;
    count = 0;
}

HistoryStack::~HistoryStack(){
    clear();
}

// Push most recent search onto the top of the stack (LIFO)
void HistoryStack::push(string queryText, string queryType, int resultCount){
    HistoryEntry item(queryText, queryType, resultCount);
    StackNode* newNode = new StackNode(item);
    newNode->next = topNode;
    topNode = newNode;
    count++;
}

// Pop and return the top search entry
bool HistoryStack::pop(HistoryEntry& removedEntry){
    if(isEmpty()){
        return false;
    }

    StackNode* temp = topNode;
    removedEntry = topNode->entry;
    topNode = topNode->next;
    delete temp;
    count--;
    return true;
}

bool HistoryStack::peek(HistoryEntry& topEntry) const{
    if(isEmpty()){
        return false;
    }
    topEntry = topNode->entry;
    return true;
}

bool HistoryStack::isEmpty() const{
    return topNode == nullptr;
}

int HistoryStack::getSize() const{
    return count;
}

vector<HistoryEntry> HistoryStack::getAllFromTop() const{
    vector<HistoryEntry> list;
    StackNode* curr = topNode;
    while(curr != nullptr){
        list.push_back(curr->entry);
        curr = curr->next;
    }
    return list;
}

void HistoryStack::clear(){
    StackNode* curr = topNode;
    while(curr != nullptr){
        StackNode* temp = curr;
        curr = curr->next;
        delete temp;
    }
    topNode = nullptr;
    count = 0;
}
