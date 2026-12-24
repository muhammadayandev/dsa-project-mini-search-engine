#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <string>
#include <vector>
#include "PostingList.h"

// Entry stored in each hash bucket (uses separate chaining for collisions)
struct HashEntry{
    std::string word;
    PostingList postings;
    HashEntry* next;

    HashEntry(std::string w){
        word = w;
        next = nullptr;
    }
};

// Hash table storing the inverted index: word -> PostingList
class HashTable{
private:
    static const int TABLE_SIZE = 503; // Prime table size reduces collisions
    HashEntry* buckets[TABLE_SIZE];
    int uniqueWordCount;

    int hashFunction(std::string word) const;

public:
    HashTable();
    ~HashTable();

    void insertWord(std::string word, int docId, int position);
    void insertLoadedPosting(std::string word, int docId, int frequency, std::vector<int> positions);
    PostingList* searchWord(std::string word) const;

    int getUniqueWordCount() const;
    int getTableSize() const;
    HashEntry* getBucketHead(int index) const;
    void clear();

    void swapWith(HashTable& other);
    bool hasSameContent(const HashTable& other) const;
};

#endif
