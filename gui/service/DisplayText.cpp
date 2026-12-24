#include "DisplayText.h"
#include <QLocale>
#include <QRegularExpression>

// "doc4_heaps_and_priority_queues.txt" -> "Heaps and priority queues"
QString DisplayText::titleFromFileName(const QString& fileName){
    static const QRegularExpression numberPrefix("^doc\\d+[_\\- ]+", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression separators("[_\\s]+");

    QString title = fileName;
    int dot = title.lastIndexOf('.');
    if(dot > 0){
        title.truncate(dot);
    }
    title.remove(numberPrefix);
    title.replace(separators, " ");
    title = title.trimmed();
    if(title.isEmpty()){
        return fileName;
    }
    title[0] = title[0].toUpper();
    return title;
}

QString DisplayText::count(qint64 number, const QString& one, const QString& many){
    return QLocale(QLocale::English).toString(number) + " " + (number == 1 ? one : many);
}

// In units of 1024, as Windows Explorer shows them
QString DisplayText::fileSize(qint64 bytes){
    const QLocale english(QLocale::English);
    if(bytes < 1024){
        return english.toString(bytes) + " B";
    }
    const char* units[] = {"KB", "MB", "GB"};
    double size = bytes / 1024.0;
    int unit = 0;
    while(size >= 1024.0 && unit < 2){
        size /= 1024.0;
        unit++;
    }
    return english.toString(size, 'f', size < 10.0 ? 1 : 0) + " " + units[unit];
}

QString DisplayText::duration(double milliseconds){
    const QLocale english(QLocale::English);
    if(milliseconds >= 1000.0){
        return english.toString(milliseconds / 1000.0, 'f', 1) + " s";
    }
    if(milliseconds < 0.01){
        return "under 0.01 ms";
    }
    return english.toString(milliseconds, 'f', milliseconds < 10.0 ? 2 : 0) + " ms";
}
