#ifndef APP_SETTINGS_H
#define APP_SETTINGS_H

#include <QByteArray>
#include <QSettings>
#include "theme/Motion.h"
#include "theme/Theme.h"

// Choices remembered between runs, in %APPDATA%\MiniSearchEngine
class AppSettings{
private:
    QSettings store;

public:
    AppSettings();

    ThemeMode themeMode() const;
    void setThemeMode(ThemeMode mode);
    MotionMode motionMode() const;
    void setMotionMode(MotionMode mode);
    int suggestionCount() const;          // 0 turns suggestions off
    void setSuggestionCount(int count);
    bool offersAllWords() const;          // When a phrase is not found
    void setOffersAllWords(bool offer);
    QString libraryFolder() const;
    void setLibraryFolder(const QString& folder);
    QByteArray windowGeometry() const;
    void setWindowGeometry(const QByteArray& geometry);
};

#endif
