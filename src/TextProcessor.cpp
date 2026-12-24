#include "../include/TextProcessor.h"
#include <cctype>
using namespace std;

// Keep only letters and digits, and convert letters to lowercase
string TextProcessor::normalizeWord(string rawWord){
    string cleaned = "";
    for(int i = 0; i < (int)rawWord.length(); i++){
        char ch = rawWord[i];
        if(isalnum((unsigned char)ch)){
            cleaned += (char)tolower((unsigned char)ch);
        }
    }
    return cleaned;
}

// Split a line or document text into normalized individual words
vector<string> TextProcessor::tokenize(string text){
    vector<string> tokens;
    string word = "";

    for(int i = 0; i < (int)text.length(); i++){
        char ch = text[i];
        if(isalnum((unsigned char)ch)){
            word += (char)tolower((unsigned char)ch);
        }
        else{
            if(!word.empty()){
                tokens.push_back(word);
                word = "";
            }
        }
    }

    if(!word.empty()){
        tokens.push_back(word);
    }

    return tokens;
}

string TextProcessor::toLowerCase(string text){
    for(int i = 0; i < (int)text.length(); i++){
        text[i] = (char)tolower((unsigned char)text[i]);
    }
    return text;
}

// Remove leading and trailing spaces/tabs/newlines
string TextProcessor::trim(string text){
    int start = 0;
    while(start < (int)text.length() && isspace((unsigned char)text[start])){
        start++;
    }
    if(start == (int)text.length()){
        return "";
    }

    int end = (int)text.length() - 1;
    while(end > start && isspace((unsigned char)text[end])){
        end--;
    }
    return text.substr(start, end - start + 1);
}
