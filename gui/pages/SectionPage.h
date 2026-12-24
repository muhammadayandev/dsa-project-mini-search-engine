#ifndef SECTION_PAGE_H
#define SECTION_PAGE_H

#include "ScrollPage.h"

class Label;
class QHBoxLayout;

// A scrolling screen with a title and a line of facts below it
class SectionPage : public ScrollPage{
    Q_OBJECT

private:
    Label* facts;

protected:
    QHBoxLayout* header;

public:
    explicit SectionPage(const QString& title, QWidget* parent = nullptr);
    void setFacts(const QString& text);
    QString factsText() const;
};

#endif
