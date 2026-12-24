#include "Theme.h"
#include <QApplication>
#include <QPalette>
#include <QStyleHints>

Theme::Theme(QObject* parent) : QObject(parent){
    dark = QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
    colours = paletteFor(dark);
    applyToApplication();
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, &Theme::refresh);
}

Theme& Theme::instance(){
    static Theme* theme = new Theme(qApp);
    return *theme;
}

const Palette& Theme::colors(){
    return instance().colours;
}

Palette Theme::paletteFor(bool dark){
    Palette p;
    if(dark){
        p.window = QColor("#131417");
        p.surface = QColor("#191B1F");
        p.raised = QColor("#212429");
        p.ink = QColor("#ECEDF0");
        p.ink2 = QColor("#B7BBC4");
        p.ink3 = QColor("#9197A2");
        p.line = QColor(255, 255, 255, 19);
        p.line2 = QColor(255, 255, 255, 38);
        p.hover = QColor(255, 255, 255, 11);
        p.selected = QColor(255, 255, 255, 20);
        p.marker = QColor(242, 194, 48, 59);
        p.markerInk = QColor("#FBE3A0");
        p.button = QColor("#ECEDF0");
        p.buttonHover = QColor("#FFFFFF");
        p.buttonInk = QColor("#16181D");
        p.ring = QColor(255, 255, 255, 28);
        p.pageWord = QColor("#3C4048");
        p.page = QColor("#22252A");
        p.pageMarker = QColor("#E9BB35");
        p.danger = QColor("#F0A39B");
        p.shadow = QColor(0, 0, 0, 130);
    }
    else{
        p.window = QColor("#F3F4F5");
        p.surface = QColor("#FFFFFF");
        p.raised = QColor("#FFFFFF");
        p.ink = QColor("#16181D");
        p.ink2 = QColor("#474C56");
        p.ink3 = QColor("#646A75");
        p.line = QColor(18, 22, 30, 22);
        p.line2 = QColor(18, 22, 30, 38);
        p.hover = QColor(18, 22, 30, 11);
        p.selected = QColor(18, 22, 30, 17);
        p.marker = QColor("#FFE896");
        p.markerInk = QColor("#16181D");
        p.button = QColor("#1D2026");
        p.buttonHover = QColor("#33373F");
        p.buttonInk = QColor("#FFFFFF");
        p.ring = QColor(18, 22, 30, 26);
        p.pageWord = QColor("#D3D6DB");
        p.page = QColor("#FFFFFF");
        p.pageMarker = QColor("#F2C230");
        p.danger = QColor("#A3332A");
        p.shadow = QColor(18, 22, 30, 46);
    }
    return p;
}

QColor Theme::blend(const QColor& from, const QColor& to, qreal amount){
    qreal t = qBound(0.0, amount, 1.0);
    // Mixing with transparency in mind, so a fade from nothing does not turn grey
    qreal alpha = from.alphaF() + (to.alphaF() - from.alphaF()) * t;
    if(alpha <= 0.0){
        return QColor(0, 0, 0, 0);
    }
    auto channel = [&](qreal a, qreal b){
        return qBound(0.0, (a * from.alphaF() * (1.0 - t) + b * to.alphaF() * t) / alpha, 1.0);
    };
    return QColor::fromRgbF(channel(from.redF(), to.redF()), channel(from.greenF(), to.greenF()),
                            channel(from.blueF(), to.blueF()), alpha);
}

ThemeMode Theme::mode() const{
    return currentMode;
}

bool Theme::isDark() const{
    return dark;
}

void Theme::setMode(ThemeMode mode){
    if(mode == currentMode){
        return;
    }
    currentMode = mode;
    // Also tells Windows, so the window buttons and file dialogs follow
    QGuiApplication::styleHints()->setColorScheme(mode == ThemeMode::Light ? Qt::ColorScheme::Light
        : mode == ThemeMode::Dark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Unknown);
    refresh();
}

void Theme::refresh(){
    bool nowDark = currentMode == ThemeMode::Dark
        || (currentMode == ThemeMode::System && QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark);
    if(nowDark == dark){
        return;
    }
    emit aboutToChange();
    dark = nowDark;
    colours = paletteFor(dark);
    applyToApplication();
    emit changed();
}

// Standard Qt parts such as tooltips and text selection use the same colours
void Theme::applyToApplication(){
    QPalette palette;
    palette.setColor(QPalette::Window, colours.surface);
    palette.setColor(QPalette::WindowText, colours.ink);
    palette.setColor(QPalette::Base, colours.raised);
    palette.setColor(QPalette::AlternateBase, colours.window);
    palette.setColor(QPalette::Text, colours.ink);
    palette.setColor(QPalette::Button, colours.raised);
    palette.setColor(QPalette::ButtonText, colours.ink);
    palette.setColor(QPalette::PlaceholderText, colours.ink3);
    palette.setColor(QPalette::ToolTipBase, colours.raised);
    palette.setColor(QPalette::ToolTipText, colours.ink);
    palette.setColor(QPalette::Highlight, dark ? QColor("#4B505B") : QColor("#D5D9E0"));
    palette.setColor(QPalette::HighlightedText, colours.ink);
    QApplication::setPalette(palette);
}
