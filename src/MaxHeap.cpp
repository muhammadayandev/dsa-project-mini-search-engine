#include "../include/MaxHeap.h"
using namespace std;

MaxHeap::MaxHeap(int initialCapacity){
    if(initialCapacity < 4){
        initialCapacity = 4;
    }
    capacity = initialCapacity;
    size = 0;
    heapArray = new SearchResult[capacity];
}

MaxHeap::~MaxHeap(){
    delete[] heapArray;
}

// Higher score comes first; break ties using smaller docId
bool MaxHeap::isHigher(SearchResult a, SearchResult b) const{
    if(a.score != b.score){
        return a.score > b.score;
    }
    return a.docId < b.docId;
}

// Double array capacity when heap gets full
void MaxHeap::resize(){
    int newCapacity = capacity * 2;
    SearchResult* newArray = new SearchResult[newCapacity];
    for(int i = 0; i < size; i++){
        newArray[i] = heapArray[i];
    }
    delete[] heapArray;
    heapArray = newArray;
    capacity = newCapacity;
}

// Move a newly inserted item up until parent has higher priority
void MaxHeap::heapifyUp(int index){
    while(index > 0){
        int parent = (index - 1) / 2;
        if(isHigher(heapArray[index], heapArray[parent])){
            SearchResult temp = heapArray[index];
            heapArray[index] = heapArray[parent];
            heapArray[parent] = temp;
            index = parent;
        }
        else{
            break;
        }
    }
}

// Push the root item down until max-heap property is restored
void MaxHeap::heapifyDown(int index){
    while(true){
        int left = (2 * index) + 1;
        int right = (2 * index) + 2;
        int largest = index;

        if(left < size && isHigher(heapArray[left], heapArray[largest])){
            largest = left;
        }
        if(right < size && isHigher(heapArray[right], heapArray[largest])){
            largest = right;
        }

        if(largest != index){
            SearchResult temp = heapArray[index];
            heapArray[index] = heapArray[largest];
            heapArray[largest] = temp;
            index = largest;
        }
        else{
            break;
        }
    }
}

void MaxHeap::insert(SearchResult result){
    if(size >= capacity){
        resize();
    }
    heapArray[size] = result;
    heapifyUp(size);
    size++;
}

// Remove and return the highest-scoring document from the root (index 0)
SearchResult MaxHeap::extractMax(){
    if(isEmpty()){
        return SearchResult();
    }

    SearchResult maxItem = heapArray[0];
    size--;

    if(size > 0){
        heapArray[0] = heapArray[size];
        heapifyDown(0);
    }

    return maxItem;
}

bool MaxHeap::isEmpty() const{
    return size == 0;
}

int MaxHeap::getSize() const{
    return size;
}

void MaxHeap::clear(){
    size = 0;
}
