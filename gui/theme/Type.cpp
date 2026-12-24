#include "Type.h"
#include <QFontDatabase>
#include <QMap>
#include <QStringList>

// Windows may register Inter Medium as its own family or as a weight of "Inter".
// Remembering the name each file reports works in both cases.
static QMap<int, QString> interFamilies;

bool Type::loadFonts(){
    const QMap<int, QString> files = {
        {QFont::Normal, ":/fonts/Inter-Regular.ttf"},
        {QFont::Medium, ":/fonts/Inter-Medium.ttf"},
        {QFont::DemiBold, ":/fonts/Inter-SemiBold.ttf"}
    };
    for(auto file = files.begin(); file != files.end(); ++file){
        int id = QFontDatabase::addApplicationFont(file.value());
        QStringList families = id < 0 ? QStringList() : QFontDatabase::applicationFontFamilies(id);
        if(!families.isEmpty()){
            interFamilies[file.key()] = families.first();
        }
    }
    return interFamilies.size() == files.size();
}

QFont Type::font(qreal pixels, QFont::Weight weight, qreal trackingInEm){
    QStringList families;
    if(interFamilies.contains(weight)){
        families.append(interFamilies[weight]);
    }
    families << "Inter" << "Segoe UI Variable Text" << "Segoe UI";

    QFont font;
    font.setFamilies(families);
    font.setPointSizeF(pixels * 0.75);   // Point sizes allow fractions, pixel sizes do not
    font.setWeight(weight);
    font.setLetterSpacing(QFont::AbsoluteSpacing, pixels * trackingInEm);
    font.setHintingPreference(QFont::PreferNoHinting);
    font.setFeature("tnum", 1);          // Digits of equal width line up in columns
    return font;
}

QFont Type::font(TextStyle style){
    switch(style){
        case TextStyle::Title:   return font(21, QFont::DemiBold, -0.019);
        case TextStyle::Query:   return font(18, QFont::Normal, -0.016);
        case TextStyle::Document: return font(18, QFont::DemiBold, -0.016);
        case TextStyle::Head:    return font(15, QFont::DemiBold, -0.011);
        case TextStyle::Reading: return font(15, QFont::Normal, -0.008);
        case TextStyle::Body:    return font(14, QFont::Normal, -0.006);
        case TextStyle::Label:   return font(13, QFont::Medium, -0.003);
        case TextStyle::Meta:    return font(12.5, QFont::Normal, 0);
    }
    return QFont();
}

int Type::lineHeight(TextStyle style){
    switch(style){
        case TextStyle::Title:   return 28;
        case TextStyle::Query:   return 24;
        case TextStyle::Document: return 25;
        case TextStyle::Reading: return 26;
        case TextStyle::Head:
        case TextStyle::Body:    return 22;
        case TextStyle::Label:
        case TextStyle::Meta:    return 18;
    }
    return 22;
}
