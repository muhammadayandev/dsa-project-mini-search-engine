#include "../include/HashTable.h"
#include <utility>
using namespace std;

HashTable::HashTable(){
    for(int i = 0; i < TABLE_SIZE; i++){
        buckets[i] = nullptr;
    }
    uniqueWordCount = 0;
}

HashTable::~HashTable(){
    clear();
}

// Polynomial rolling hash function using multiplier 31
int HashTable::hashFunction(string word) const{
    unsigned long hash = 0;
    for(int i = 0; i < (int)word.length(); i++){
        hash = (hash * 31) + (unsigned char)word[i];
    }
    return hash % TABLE_SIZE;
}

// Insert a word occurrence into the inverted index
void HashTable::insertWord(string word, int docId, int position){
    if(word.empty()){
        return;
    }

    int index = hashFunction(word);
    HashEntry* curr = buckets[index];

    // Check if word already exists in this bucket's linked list
    while(curr != nullptr){
        if(curr->word == word){
            curr->postings.addOccurrence(docId, position);
            return;
        }
        curr = curr->next;
    }

    // Separate chaining: add new word at the head of the bucket
    HashEntry* newNode = new HashEntry(word);
    newNode->postings.addOccurrence(docId, position);
    newNode->next = buckets[index];
    buckets[index] = newNode;
    uniqueWordCount++;
}

// Insert pre-built posting data loaded from index.dat
void HashTable::insertLoadedPosting(string word, int docId, int frequency, vector<int> positions){
    if(word.empty()){
        return;
    }

    int index = hashFunction(word);
    HashEntry* curr = buckets[index];

    while(curr != nullptr){
        if(curr->word == word){
            curr->postings.addLoadedNode(docId, frequency, positions);
            return;
        }
        curr = curr->next;
    }

    HashEntry* newNode = new HashEntry(word);
    newNode->postings.addLoadedNode(docId, frequency, positions);
    newNode->next = buckets[index];
    buckets[index] = newNode;
    uniqueWordCount++;
}

// Average O(1) lookup for a word's posting list
PostingList* HashTable::searchWord(string word) const{
    if(word.empty()){
        return nullptr;
    }

    int index = hashFunction(word);
    HashEntry* curr = buckets[index];

    while(curr != nullptr){
        if(curr->word == word){
            return &(curr->postings);
        }
        curr = curr->next;
    }
    return nullptr;
}

int HashTable::getUniqueWordCount() const{
    return uniqueWordCount;
}

int HashTable::getTableSize() const{
    return TABLE_SIZE;
}

HashEntry* HashTable::getBucketHead(int index) const{
    if(index < 0 || index >= TABLE_SIZE){
        return nullptr;
    }
    return buckets[index];
}

void HashTable::clear(){
    for(int i = 0; i < TABLE_SIZE; i++){
        HashEntry* curr = buckets[i];
        while(curr != nullptr){
            HashEntry* temp = curr;
            curr = curr->next;
            delete temp;
        }
        buckets[i] = nullptr;
    }
    uniqueWordCount = 0;
}

// Exchange contents without copying any entry
void HashTable::swapWith(HashTable& other){
    for(int i = 0; i < TABLE_SIZE; i++){
        swap(buckets[i], other.buckets[i]);
    }
    swap(uniqueWordCount, other.uniqueWordCount);
}

// True if both tables hold the same words with the same postings, in any bucket order
bool HashTable::hasSameContent(const HashTable& other) const{
    if(uniqueWordCount != other.uniqueWordCount){
        return false;
    }
    for(int i = 0; i < TABLE_SIZE; i++){
        for(HashEntry* entry = buckets[i]; entry != nullptr; entry = entry->next){
            PostingList* otherPostings = other.searchWord(entry->word);
            if(otherPostings == nullptr || otherPostings->getDocCount() != entry->postings.getDocCount()){
                return false;
            }
            PostingNode* a = entry->postings.getHead();
            PostingNode* b = otherPostings->getHead();
            while(a != nullptr && b != nullptr){
                if(a->docId != b->docId || a->frequency != b->frequency || a->positions != b->positions){
                    return false;
                }
                a = a->next;
                b = b->next;
            }
        }
    }
    return true;
}
