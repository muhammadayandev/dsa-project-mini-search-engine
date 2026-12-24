#include "Icons.h"
#include <QPainterPath>
#include <QPen>
#include <QPixmap>

static void line(QPainterPath& path, std::initializer_list<QPointF> points){
    bool first = true;
    for(const QPointF& point : points){
        if(first){
            path.moveTo(point);
        }
        else{
            path.lineTo(point);
        }
        first = false;
    }
}

static QPainterPath pathFor(Icon icon){
    QPainterPath path;
    switch(icon){
        case Icon::None:
            break;
        case Icon::Search:
            path.addEllipse(QPointF(11, 11), 6.5, 6.5);
            line(path, {{16, 16}, {20.5, 20.5}});
            break;
        case Icon::Library:
            line(path, {{7, 3.5}, {14, 3.5}, {18.5, 8}, {18.5, 20.5}, {7, 20.5}, {7, 3.5}});
            path.closeSubpath();
            line(path, {{14, 3.5}, {14, 8}, {18.5, 8}});
            line(path, {{10, 12.5}, {15.5, 12.5}});
            line(path, {{10, 16.5}, {15.5, 16.5}});
            break;
        case Icon::History:
            path.addEllipse(QPointF(12, 12), 8.2, 8.2);
            line(path, {{12, 7.5}, {12, 12}, {15, 14}});
            break;
        case Icon::Statistics:
            line(path, {{5, 19.5}, {5, 13.5}});
            line(path, {{12, 19.5}, {12, 4.5}});
            line(path, {{19, 19.5}, {19, 10.5}});
            break;
        case Icon::Settings:
            line(path, {{4, 7.5}, {12, 7.5}});
            line(path, {{18, 7.5}, {20, 7.5}});
            line(path, {{4, 16.5}, {6, 16.5}});
            line(path, {{12, 16.5}, {20, 16.5}});
            path.addEllipse(QPointF(15, 7.5), 2.6, 2.6);
            path.addEllipse(QPointF(9, 16.5), 2.6, 2.6);
            break;
        case Icon::Check:
            line(path, {{5.5, 12.5}, {10, 17}, {18.5, 7.5}});
            break;
        case Icon::Close:
            line(path, {{7, 7}, {17, 17}});
            line(path, {{17, 7}, {7, 17}});
            break;
        case Icon::Filter:
            line(path, {{4, 7}, {20, 7}});
            line(path, {{7.5, 12}, {16.5, 12}});
            line(path, {{10.5, 17}, {13.5, 17}});
            break;
        case Icon::OpenFile:
            line(path, {{10, 6}, {6, 6}, {6, 18}, {18, 18}, {18, 14}});
            line(path, {{13.5, 5}, {19, 5}, {19, 10.5}});
            line(path, {{19, 5}, {11, 13}});
            break;
        case Icon::Plus:
            line(path, {{12, 6}, {12, 18}});
            line(path, {{6, 12}, {18, 12}});
            break;
        case Icon::ChevronDown:
            line(path, {{7, 10}, {12, 15}, {17, 10}});
            break;
        case Icon::Folder:
            line(path, {{3.5, 18.5}, {3.5, 5.5}, {9.5, 5.5}, {11.5, 8}, {20.5, 8}, {20.5, 18.5}});
            path.closeSubpath();
            break;
    }
    return path;
}

// drawnPart below 1 draws only the beginning of the line, for the animated tick
void Icons::paint(QPainter& painter, Icon icon, const QRectF& area, const QColor& color, qreal drawnPart){
    if(icon == Icon::None || drawnPart <= 0.0){
        return;
    }
    const qreal stroke = 1.65;
    QPainterPath path = pathFor(icon);
    QPen pen(color, stroke, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    if(drawnPart < 1.0){
        qreal length = path.length() / stroke;
        pen.setDashPattern({length * drawnPart, length + 1.0});
        pen.setCapStyle(Qt::FlatCap);
    }
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(area.topLeft());
    painter.scale(area.width() / 24.0, area.height() / 24.0);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(path);
    painter.restore();
}

// Three lines of text with the found one marked, on an 18-unit grid
void Icons::paintLogo(QPainter& painter, const QRectF& area, const QColor& ink){
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(area.topLeft());
    painter.scale(area.width() / 18.0, area.height() / 18.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(ink);
    painter.drawRoundedRect(QRectF(1, 3, 10, 2.6), 1.3, 1.3);
    painter.drawRoundedRect(QRectF(1, 12.4, 7, 2.6), 1.3, 1.3);
    painter.setBrush(QColor("#F2C230"));
    painter.drawRoundedRect(QRectF(1, 7.7, 16, 2.6), 1.3, 1.3);
    painter.restore();
}

QIcon Icons::applicationIcon(){
    QIcon icon;
    for(int size : {16, 20, 24, 32, 48, 64, 128, 256}){
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor("#1D2026"));
        painter.drawRoundedRect(QRectF(0, 0, size, size), size * 0.22, size * 0.22);
        qreal inset = size * 0.2;
        paintLogo(painter, QRectF(inset, inset, size - 2 * inset, size - 2 * inset), Qt::white);
        painter.end();
        icon.addPixmap(pixmap);
    }
    return icon;
}
