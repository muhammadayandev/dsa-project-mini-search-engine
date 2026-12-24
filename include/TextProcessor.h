#ifndef TEXT_PROCESSOR_H
#define TEXT_PROCESSOR_H

#include <string>
#include <vector>

// Handles cleaning text (lowercase, remove punctuation) and splitting into words
class TextProcessor{
public:
    static std::string normalizeWord(std::string rawWord);
    static std::vector<std::string> tokenize(std::string text);
    static std::string toLowerCase(std::string text);
    static std::string trim(std::string text);
};

#endif
