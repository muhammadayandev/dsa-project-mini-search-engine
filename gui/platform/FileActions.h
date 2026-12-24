#ifndef FILE_ACTIONS_H
#define FILE_ACTIONS_H

#include <QString>

// Opens documents with other programs on this PC
class FileActions{
public:
    static bool isPlainText(const QString& path);   // Judged by the ending of the name
    static bool open(const QString& path);          // In the program Windows uses for it
    static bool showInFolder(const QString& path);
};

#endif
