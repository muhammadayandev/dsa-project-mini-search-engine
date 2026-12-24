#ifndef THEME_H
#define THEME_H

#include <QColor>
#include <QObject>

enum class ThemeMode{
    System,
    Light,
    Dark
};

// Every colour in the application. Graphite only, except the marker, which means
// "the engine found this".
struct Palette{
    QColor window;        // Behind the sidebar and title bar
    QColor surface;       // The sheet that holds each screen
    QColor raised;        // Fields and secondary buttons
    QColor ink;           // Main text
    QColor ink2;          // Supporting text
    QColor ink3;          // Quiet details
    QColor line;
    QColor line2;
    QColor hover;
    QColor selected;
    QColor marker;
    QColor markerInk;
    QColor button;
    QColor buttonHover;
    QColor buttonInk;
    QColor ring;
    QColor pageWord;      // Words on the small drawn pages
    QColor page;
    QColor pageMarker;
    QColor danger;
    QColor shadow;        // Alpha is the strength of a full shadow
};

class Theme : public QObject{
    Q_OBJECT

private:
    ThemeMode currentMode = ThemeMode::System;
    bool dark = false;
    Palette colours;

    explicit Theme(QObject* parent);
    void refresh();
    void applyToApplication();

public:
    static Theme& instance();
    static const Palette& colors();
    static Palette paletteFor(bool dark);
    static QColor blend(const QColor& from, const QColor& to, qreal amount);

    ThemeMode mode() const;
    void setMode(ThemeMode mode);
    bool isDark() const;

signals:
    void aboutToChange();   // Lets the window keep a picture for a soft cross-fade
    void changed();
};

#endif
