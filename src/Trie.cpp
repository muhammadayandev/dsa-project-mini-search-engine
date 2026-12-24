#include "../include/Trie.h"
#include <utility>
using namespace std;

Trie::Trie(){
    root = new TrieNode();
}

Trie::~Trie(){
    destroyNode(root);
}

// Convert 'a'-'z' to 0-25 and '0'-'9' to 26-35
int Trie::charToIndex(char c) const{
    if(c >= 'a' && c <= 'z'){
        return c - 'a';
    }
    if(c >= '0' && c <= '9'){
        return 26 + (c - '0');
    }
    return -1;
}

char Trie::indexToChar(int index) const{
    if(index >= 0 && index < 26){
        return (char)('a' + index);
    }
    if(index >= 26 && index < 36){
        return (char)('0' + (index - 26));
    }
    return '?';
}

// Insert a normalized word character by character into the Trie
void Trie::insert(string word){
    if(word.empty()){
        return;
    }

    TrieNode* curr = root;
    for(int i = 0; i < (int)word.length(); i++){
        int index = charToIndex(word[i]);
        if(index == -1){
            continue;
        }
        if(curr->children[index] == nullptr){
            curr->children[index] = new TrieNode();
        }
        curr = curr->children[index];
    }
    curr->isEndOfWord = true;
}

// Recursive DFS to collect all complete words below the prefix node
void Trie::collectWords(TrieNode* node, string prefix, vector<string>& results, int maxResults) const{
    if(node == nullptr || (int)results.size() >= maxResults){
        return;
    }

    if(node->isEndOfWord){
        results.push_back(prefix);
    }

    for(int i = 0; i < 36; i++){
        if((int)results.size() >= maxResults){
            return;
        }
        if(node->children[i] != nullptr){
            char nextChar = indexToChar(i);
            collectWords(node->children[i], prefix + nextChar, results, maxResults);
        }
    }
}

// First walk down to the prefix node, then collect suggestions from there
vector<string> Trie::getSuggestions(string prefix, int maxResults) const{
    vector<string> results;
    if(prefix.empty()){
        return results;
    }

    TrieNode* curr = root;
    string cleanPrefix = "";

    for(int i = 0; i < (int)prefix.length(); i++){
        int index = charToIndex(prefix[i]);
        if(index == -1){
            continue;
        }
        if(curr->children[index] == nullptr){
            return results; // Prefix does not exist in vocabulary
        }
        cleanPrefix += indexToChar(index);
        curr = curr->children[index];
    }

    collectWords(curr, cleanPrefix, results, maxResults);
    return results;
}

void Trie::destroyNode(TrieNode* node){
    if(node == nullptr){
        return;
    }
    for(int i = 0; i < 36; i++){
        if(node->children[i] != nullptr){
            destroyNode(node->children[i]);
        }
    }
    delete node;
}

void Trie::clear(){
    destroyNode(root);
    root = new TrieNode();
}

// Exchange contents without copying any node
void Trie::swapWith(Trie& other){
    swap(root, other.root);
}
