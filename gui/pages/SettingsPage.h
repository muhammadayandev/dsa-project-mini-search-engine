#ifndef SETTINGS_PAGE_H
#define SETTINGS_PAGE_H

#include "../theme/Motion.h"
#include "../theme/Theme.h"
#include "SectionPage.h"

class AppSettings;
class ChoiceButton;
class SegmentedControl;
class Switch;

class SettingsPage : public SectionPage{
    Q_OBJECT

private:
    SegmentedControl* theme;
    SegmentedControl* motion;
    ChoiceButton* suggestions;
    Switch* offerAllWords;
    Label* folder;

    void addHeading(const QString& text, int spaceAbove);
    void addRow(const QString& title, Label* detail, QWidget* control);

public:
    explicit SettingsPage(const AppSettings& settings, QWidget* parent = nullptr);
    void setLibraryFolder(const QString& path);
    SegmentedControl* themeControl() const;
    SegmentedControl* motionControl() const;
    ChoiceButton* suggestionControl() const;
    Switch* allWordsControl() const;

signals:
    void themeChosen(ThemeMode mode);
    void motionChosen(MotionMode mode);
    void suggestionCountChosen(int count);
    void offerAllWordsChosen(bool offer);
    void changeFolderRequested();
};

#endif
