#ifndef ICONS_H
#define ICONS_H

#include <QColor>
#include <QIcon>
#include <QPainter>

enum class Icon{
    None,
    Search,
    Library,
    History,
    Statistics,
    Settings,
    Check,
    Close,
    Folder,
    Filter,
    OpenFile,
    ChevronDown,
    Plus
};

// Line icons on one 24-unit grid with a 1.65 stroke and round ends, drawn as
// vectors so they stay sharp at every display scale.
class Icons{
public:
    static void paint(QPainter& painter, Icon icon, const QRectF& area, const QColor& color, qreal drawnPart = 1.0);
    static void paintLogo(QPainter& painter, const QRectF& area, const QColor& ink);
    static QIcon applicationIcon();
};

#endif
