#ifndef TYPE_H
#define TYPE_H

#include <QFont>

// The approved text styles. Sizes are in design pixels at 100% scaling.
enum class TextStyle{
    Title,    // 21 / 28, 600
    Query,    // 18 / 24, 400
    Document, // 18 / 25, 600
    Head,     // 15 / 22, 600
    Reading,  // 15 / 26, 400
    Body,     // 14 / 22, 400
    Label,    // 13 / 18, 500
    Meta      // 12.5 / 18, 400
};

class Type{
public:
    static bool loadFonts();   // False if Inter could not be loaded and Segoe UI is used
    static QFont font(TextStyle style);
    static QFont font(qreal pixels, QFont::Weight weight, qreal trackingInEm);
    static int lineHeight(TextStyle style);
};

#endif
