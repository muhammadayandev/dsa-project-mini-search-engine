#ifndef TITLE_BAR_H
#define TITLE_BAR_H

#include <QWidget>

// The strip at the top with the name. Windows itself adds the minimise, maximise and
// close buttons on the right, and lets the strip move the window.
class TitleBar : public QWidget{
    Q_OBJECT

public:
    static constexpr int HEIGHT = 38;
    explicit TitleBar(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
};

#endif
