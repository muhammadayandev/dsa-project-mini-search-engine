#include "AppSettings.h"
#include <QCoreApplication>

AppSettings::AppSettings()
    : store(QSettings::IniFormat, QSettings::UserScope, QCoreApplication::organizationName(), QCoreApplication::applicationName()){
}

ThemeMode AppSettings::themeMode() const{
    QString value = store.value("appearance/theme").toString();
    return value == "light" ? ThemeMode::Light : value == "dark" ? ThemeMode::Dark : ThemeMode::System;
}

void AppSettings::setThemeMode(ThemeMode mode){
    store.setValue("appearance/theme", mode == ThemeMode::Light ? "light" : mode == ThemeMode::Dark ? "dark" : "system");
}

MotionMode AppSettings::motionMode() const{
    QString value = store.value("appearance/motion").toString();
    return value == "full" ? MotionMode::Full : value == "reduced" ? MotionMode::Reduced : MotionMode::System;
}

void AppSettings::setMotionMode(MotionMode mode){
    store.setValue("appearance/motion", mode == MotionMode::Full ? "full" : mode == MotionMode::Reduced ? "reduced" : "system");
}

int AppSettings::suggestionCount() const{
    bool valid = false;
    int count = store.value("search/suggestions", 5).toInt(&valid);
    return valid && (count == 0 || count == 3) ? count : 5;
}

void AppSettings::setSuggestionCount(int count){
    store.setValue("search/suggestions", count);
}

bool AppSettings::offersAllWords() const{
    return store.value("search/offerAllWords", true).toBool();
}

void AppSettings::setOffersAllWords(bool offer){
    store.setValue("search/offerAllWords", offer);
}

QString AppSettings::libraryFolder() const{
    return store.value("library/folder").toString();
}

void AppSettings::setLibraryFolder(const QString& folder){
    store.setValue("library/folder", folder);
}

QByteArray AppSettings::windowGeometry() const{
    return store.value("window/geometry").toByteArray();
}

void AppSettings::setWindowGeometry(const QByteArray& geometry){
    store.setValue("window/geometry", geometry);
}
