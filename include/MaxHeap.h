#ifndef MAX_HEAP_H
#define MAX_HEAP_H

#include <string>

// Holds one search result before/during ranking
struct SearchResult{
    int docId;
    std::string docName;
    double score;
    int matchCount;

    SearchResult(){
        docId = -1;
        docName = "";
        score = 0.0;
        matchCount = 0;
    }

    SearchResult(int id, std::string name, double sc, int matches){
        docId = id;
        docName = name;
        score = sc;
        matchCount = matches;
    }
};

// Dynamic array-based Max Heap used to extract highest-scoring documents first
class MaxHeap{
private:
    SearchResult* heapArray;
    int capacity;
    int size;

    void resize();
    void heapifyUp(int index);
    void heapifyDown(int index);
    bool isHigher(SearchResult a, SearchResult b) const;

public:
    MaxHeap(int initialCapacity = 32);
    ~MaxHeap();

    void insert(SearchResult result);
    SearchResult extractMax();
    bool isEmpty() const;
    int getSize() const;
    void clear();
};

#endif
