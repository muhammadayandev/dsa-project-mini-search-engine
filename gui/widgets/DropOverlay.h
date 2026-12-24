#ifndef DROP_OVERLAY_H
#define DROP_OVERLAY_H

#include <QWidget>
#include "../theme/Motion.h"

// Covers the screen while files are dragged over the window and says what will happen
class DropOverlay : public QWidget{
    Q_OBJECT

private:
    AnimatedValue shown;
    QString message;
    bool possible = true;

public:
    explicit DropOverlay(QWidget* parent);
    void appear(const QString& text, bool canDrop);
    void leave();
    QString currentMessage() const;

protected:
    void paintEvent(QPaintEvent* event) override;
};

#endif
