#include "FileActions.h"
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStringList>
#include <QUrl>

// The library accepts any readable file. Handing a program or script to Windows would
// start it, so only files that hold text are opened.
bool FileActions::isPlainText(const QString& path){
    static const QStringList endings = {"txt", "text", "md", "log", "csv"};
    return endings.contains(QFileInfo(path).suffix().toLower());
}

bool FileActions::open(const QString& path){
    return QFileInfo(path).isFile() && isPlainText(path) && QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

bool FileActions::showInFolder(const QString& path){
    if(!QFileInfo::exists(path)){
        return false;
    }
#ifdef Q_OS_WIN
    // Explorer wants its argument quoted in its own way: /select,"C:\folder\file.txt"
    QProcess explorer;
    explorer.setProgram("explorer.exe");
    explorer.setNativeArguments("/select,\"" + QDir::toNativeSeparators(path) + "\"");
    return explorer.startDetached();
#else
    return QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
#endif
}
