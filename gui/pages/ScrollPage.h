#ifndef SCROLL_PAGE_H
#define SCROLL_PAGE_H

#include <QScrollArea>
#include <QScrollBar>
#include <QVBoxLayout>

// Base of every screen: content that scrolls when the window is too small for it
class ScrollPage : public QScrollArea{
    Q_OBJECT

private:
    void applyTheme();

protected:
    QWidget* content;
    QVBoxLayout* column;

public:
    static void styleScrollBar(QScrollBar* bar);   // Thin and quiet, in the theme's colours
    explicit ScrollPage(QWidget* parent = nullptr);
};

#endif
