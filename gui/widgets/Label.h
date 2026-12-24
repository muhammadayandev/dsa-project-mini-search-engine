#ifndef LABEL_H
#define LABEL_H

#include <QLabel>
#include "../theme/Type.h"

enum class TextColor{
    Ink,
    Ink2,
    Ink3
};

// Text in one of the approved styles, with exact line heights and theme colours.
// Single lines are shortened with an ellipsis; wrapping text grows downwards.
class Label : public QLabel{
    Q_OBJECT

private:
    TextStyle style;
    TextColor color;

    int layoutText(int width, QPainter* painter) const;

public:
    Label(const QString& text, TextStyle textStyle, TextColor textColor = TextColor::Ink, QWidget* parent = nullptr);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    bool hasHeightForWidth() const override;
    int heightForWidth(int width) const override;

protected:
    void paintEvent(QPaintEvent* event) override;
};

#endif
