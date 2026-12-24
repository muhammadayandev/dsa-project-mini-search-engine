#ifndef DISPLAY_TEXT_H
#define DISPLAY_TEXT_H

#include <QString>

// Turns stored names and numbers into text for people
class DisplayText{
public:
    static QString titleFromFileName(const QString& fileName);
    static QString duration(double milliseconds);
    static QString fileSize(qint64 bytes);
    static QString count(qint64 number, const QString& one, const QString& many);
};

#endif
