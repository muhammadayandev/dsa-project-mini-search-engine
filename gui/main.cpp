// Entry point of the desktop application
#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFile>
#include "MainWindow.h"
#include "SelfCheck.h"
#include "theme/Theme.h"
#include "theme/Type.h"

// Written beside the program by the build; not part of the packaged program
static QString projectDataFolder(){
    QFile file(QApplication::applicationDirPath() + "/project-data.txt");
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()).trimmed() : QString();
}

// The first folder that holds a library: next to the program, or the project's own
// data folder while developing
static QString defaultLibraryFolder(){
    const QStringList candidates = {
        QApplication::applicationDirPath() + "/data",
        QDir::currentPath() + "/data",
        projectDataFolder()
    };
    for(const QString& folder : candidates){
        if(EngineService::looksLikeLibrary(folder)){
            return folder;
        }
    }
    return QString();
}

int main(int argc, char** argv){
    QApplication app(argc, argv);
    QApplication::setOrganizationName("MiniSearchEngine");
    QApplication::setApplicationName("Mini Search Engine");
    QApplication::setApplicationVersion(MSE_VERSION);
    QApplication::setStyle("Fusion");   // Same behaviour on every Windows version; the look is our own

    QCommandLineParser parser;
    parser.addHelpOption();
    QCommandLineOption dataOption("data", "Open this data folder, without remembering it.", "folder");
    QCommandLineOption titleBarOption("native-title-bar", "Use the ordinary Windows title bar.");
    parser.addOption(dataOption);
    parser.addOption(titleBarOption);
    QCommandLineOption checkOption("self-check", "Try every screen, write a report into this folder and quit.", "folder");
    parser.addOption(checkOption);
    parser.process(app);

    if(!Type::loadFonts()){
        qWarning("Inter could not be loaded, using Segoe UI");
    }
    QApplication::setFont(Type::font(TextStyle::Body));

    if(parser.isSet(checkOption)){
        QApplication::setOrganizationName("MiniSearchEngineCheck");   // Your own settings stay as they are
        Theme::instance().setMode(ThemeMode::Light);
        QString library = parser.isSet(dataOption) ? parser.value(dataOption) : defaultLibraryFolder();
        return SelfCheck::run(library, parser.value(checkOption), !parser.isSet(titleBarOption));
    }

    AppSettings settings;
    Motion::setMode(settings.motionMode());
    Theme::instance().setMode(settings.themeMode());

    MainWindow window(!parser.isSet(titleBarOption));
    window.show();

    if(parser.isSet(dataOption)){
        window.openLibrary(parser.value(dataOption), false);
    }
    else if(EngineService::looksLikeLibrary(settings.libraryFolder())){
        window.openLibrary(settings.libraryFolder(), true);
    }
    else{
        window.openLibrary(defaultLibraryFolder(), false);
    }
    return app.exec();
}
