#ifndef TRIE_H
#define TRIE_H

#include <string>
#include <vector>

// Each Trie node holds 36 pointers: 0-25 for 'a'-'z' and 26-35 for '0'-'9'
struct TrieNode{
    TrieNode* children[36];
    bool isEndOfWord;

    TrieNode(){
        for(int i = 0; i < 36; i++){
            children[i] = nullptr;
        }
        isEndOfWord = false;
    }
};

// Prefix tree used for fast autocomplete word suggestions
class Trie{
private:
    TrieNode* root;

    int charToIndex(char c) const;
    char indexToChar(int index) const;
    void collectWords(TrieNode* node, std::string prefix, std::vector<std::string>& results, int maxResults) const;
    void destroyNode(TrieNode* node);

public:
    Trie();
    ~Trie();

    void insert(std::string word);
    std::vector<std::string> getSuggestions(std::string prefix, int maxResults = 10) const;
    void clear();
    void swapWith(Trie& other);
};

#endif
