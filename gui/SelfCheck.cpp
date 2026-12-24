#include "SelfCheck.h"
#include "MainWindow.h"
#include "platform/WindowFrame.h"
#include "pages/HomePage.h"
#include "pages/LibraryPage.h"
#include "pages/ResultsPage.h"
#include "service/DisplayText.h"
#include "theme/Theme.h"
#include "theme/Type.h"
#include "widgets/PreviewPane.h"
#include "widgets/ResultsList.h"
#include "widgets/SearchField.h"
#include "widgets/Sidebar.h"
#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFontInfo>
#include <QScreen>
#include <QSysInfo>
#include <QTemporaryDir>
#include <QTimer>
#include <QWindow>
#include <functional>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <psapi.h>
#endif

namespace{

class Report{
private:
    QStringList lines;
    int problems = 0;

public:
    void note(const QString& name, const QString& value){
        lines.append("      " + name + ": " + value);
    }

    bool check(const QString& what, bool passed){
        lines.append((passed ? "ok    " : "FAIL  ") + what);
        problems += passed ? 0 : 1;
        return passed;
    }

    int save(const QString& folder){
        lines.append(problems == 0 ? "Result: everything works" : "Result: " + QString::number(problems) + " problem(s)");
        QFile file(folder + "/report.txt");
        if(!file.open(QIODevice::WriteOnly)){
            return 2;
        }
        file.write(lines.join("\r\n").toUtf8() + "\r\n");
        return problems == 0 ? 0 : 1;
    }
};

void pause(int milliseconds){
    QEventLoop loop;
    QTimer::singleShot(milliseconds, &loop, &QEventLoop::quit);
    loop.exec();
}

bool waitFor(const std::function<bool()>& condition, int longest = 20000){
    QElapsedTimer timer;
    timer.start();
    while(!condition() && timer.elapsed() < longest){
        pause(10);
    }
    return condition();
}

// The part of the screen that the window covers. Only this includes the title bar
// buttons, because Windows adds them on top. The window stays in front while it is checked.
void takePicture(MainWindow& window, const QString& folder, const QString& name){
    pause(700);
    const QScreen* screen = window.screen();
    const QRect area = window.geometry().intersected(screen->geometry()).translated(-screen->geometry().topLeft());
    QPixmap picture = window.screen()->grabWindow(0, area.x(), area.y(), area.width(), area.height());
    if(picture.isNull()){
        picture = window.grab();
    }
    picture.save(folder + "/" + name + ".png");
}

QString text(const QRect& r){
    return QString("%1 x %2 at %3, %4").arg(r.width()).arg(r.height()).arg(r.x()).arg(r.y());
}

// Libraries that were loaded from neither the program's folder nor Windows itself
QStringList foreignLibraries(){
    QStringList foreign;
#ifdef Q_OS_WIN
    HMODULE modules[1024];
    DWORD bytes = 0;
    if(!EnumProcessModules(GetCurrentProcess(), modules, sizeof(modules), &bytes)){
        return {"could not be determined"};
    }
    wchar_t buffer[MAX_PATH];
    GetWindowsDirectoryW(buffer, MAX_PATH);
    const QString windows = QDir::fromNativeSeparators(QString::fromWCharArray(buffer)) + "/";
    const QString own = QCoreApplication::applicationDirPath() + "/";
    for(DWORD i = 0; i < qMin<DWORD>(bytes / sizeof(HMODULE), 1024); i++){
        DWORD length = GetModuleFileNameW(modules[i], buffer, MAX_PATH);
        QString path = QDir::fromNativeSeparators(QString::fromWCharArray(buffer, length));
        if(!path.startsWith(windows, Qt::CaseInsensitive) && !path.startsWith(own, Qt::CaseInsensitive)){
            foreign.append(path);
        }
    }
#endif
    return foreign;
}

void copyLibrary(const QString& from, const QString& to){
    QDir().mkpath(to + "/docs");
    QFile::copy(from + "/doc_list.txt", to + "/doc_list.txt");
    for(const QString& name : QDir(from + "/docs").entryList(QDir::Files)){
        QFile::copy(from + "/docs/" + name, to + "/docs/" + name);
    }
}

}

int SelfCheck::run(const QString& libraryFolder, const QString& reportFolder, bool blendedTitleBar){
    QDir().mkpath(reportFolder);
    Report report;
    QScreen* screen = QGuiApplication::primaryScreen();
    report.note("Program", QApplication::applicationVersion() + ", Qt " + qVersion());
    report.note("System", QSysInfo::prettyProductName() + ", build " + QSysInfo::kernelVersion());
    report.note("Display", QGuiApplication::platformName() + ", " + text(screen->geometry()) + ", scale " + QString::number(screen->devicePixelRatio()));
    report.check("The Inter typeface is used", QFontInfo(Type::font(TextStyle::Body)).family().startsWith("Inter"));

    QTemporaryDir temporary;
    const QString library = temporary.path() + "/data";
    copyLibrary(libraryFolder, library);

    MainWindow window(blendedTitleBar);
    window.setWindowFlag(Qt::WindowStaysOnTopHint);
    window.resize(1280, 800);
    window.show();
    window.activateWindow();
    EngineService& service = window.engineService();
    window.openLibrary(library, false);
    report.check("The library opens", waitFor([&]{ return service.getState() == EngineService::State::Ready; }));
    report.check("It has documents", !service.getLibrary().documents.isEmpty());
    report.note("Library", DisplayText::count(service.getLibrary().documents.size(), "document", "documents") + ", "
        + DisplayText::count(service.getLibrary().uniqueWords, "different word", "different words"));
    takePicture(window, reportFolder, "1-home");

    // A search for the most frequent longer word must find something
    Statistics statistics;
    QObject::connect(&service, &EngineService::statisticsReady, &window, [&](const Statistics& s){ statistics = s; });
    service.requestStatistics();
    waitFor([&]{ return !statistics.spread.isEmpty(); });
    const QString word = statistics.frequentLongWords.isEmpty() ? QString() : statistics.frequentLongWords.first().word;
    ResultsPage* results = window.findChild<ResultsPage*>();
    emit window.findChild<HomePage*>()->searchField()->submitted(word);
    report.check("Searching finds documents", waitFor([&]{ return results->isVisible() && results->resultsList()->count() > 0; }, 5000));
    report.check("The preview marks the words", !results->previewPane()->preview().marks.isEmpty());
    report.note("Search", results->countText() + " in " + DisplayText::duration(results->currentOutcome().milliseconds));
    takePicture(window, reportFolder, "2-results");

    Sidebar* sidebar = window.findChild<Sidebar*>();
    LibraryPage* libraryPage = window.findChild<LibraryPage*>();
    emit sidebar->sectionChosen(Section::Library);
    libraryPage->readDocument(1);
    report.check("A document opens for reading", waitFor([&]{ return libraryPage->readingPane()->isVisible(); }, 5000));
    bool finished = false;
    bool completed = false;
    QObject::connect(&service, &EngineService::indexingFinished, &window, [&](bool success){
        finished = true;
        completed = success;
    });
    report.check("The index can be rebuilt", service.rebuildIndex() && waitFor([&]{ return finished; }) && completed);
    takePicture(window, reportFolder, "3-library");
    emit sidebar->sectionChosen(Section::History);
    report.check("The search is in the history", service.getLibrary().history.size() == 1);
    takePicture(window, reportFolder, "4-history");
    emit sidebar->sectionChosen(Section::Statistics);
    pause(600);
    takePicture(window, reportFolder, "5-statistics");
    Theme::instance().setMode(ThemeMode::Dark);
    emit sidebar->sectionChosen(Section::Settings);
    takePicture(window, reportFolder, "6-settings-dark");

    // How the window itself behaves
    const QRect normal = window.geometry();
    window.showMaximized();
    report.check("The window maximises", waitFor([&]{ return window.isMaximized() && window.width() > normal.width(); }, 3000) || screen->availableSize().width() <= normal.width());
    pause(300);
    report.note("Maximised", text(window.geometry()) + ", free desktop area " + text(window.screen()->availableGeometry()));
    report.note("Title bar area", QString("%1 px high, blended: %2").arg(WindowFrame::buttonsHeight(&window)).arg(blendedTitleBar ? "yes" : "no"));
    takePicture(window, reportFolder, "7-maximised-dark");
    window.showNormal();
    report.check("It returns to its old size", waitFor([&]{ return !window.isMaximized() && window.size() == normal.size(); }, 3000));
#ifdef Q_OS_WIN
    if(QGuiApplication::platformName() == "windows"){
        HWND handle = reinterpret_cast<HWND>(window.winId());
        wchar_t name[100] = {};
        GetWindowTextW(handle, name, 100);
        report.check("The taskbar shows the name and the icon", QString::fromWCharArray(name) == QApplication::applicationName()
            && SendMessageW(handle, WM_GETICON, ICON_BIG, 0) != 0 && SendMessageW(handle, WM_GETICON, ICON_SMALL, 0) != 0);
        report.check("The title is not drawn twice", !blendedTitleBar || window.windowHandle()->title().trimmed().isEmpty());
        LONG_PTR style = GetWindowLongPtrW(handle, GWL_STYLE);
        report.check("Windows animations and snapping are kept", (style & WS_CAPTION) == WS_CAPTION && (style & WS_THICKFRAME) != 0 && (style & WS_MAXIMIZEBOX) != 0);
    }
#endif
    const QStringList foreign = foreignLibraries();
    bool dependsOnMsys = false;
    for(const QString& path : foreign){
        dependsOnMsys = dependsOnMsys || path.contains("msys64", Qt::CaseInsensitive) || path.contains("/ucrt64/", Qt::CaseInsensitive);
    }
    report.check("Nothing is loaded from MSYS2", !dependsOnMsys);
    if(!foreign.isEmpty()){
        report.note("Loaded by other programs on this PC", foreign.join(", "));
    }
    window.close();
    return report.save(reportFolder);
}
