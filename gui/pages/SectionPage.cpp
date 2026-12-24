#include "SectionPage.h"
#include "../widgets/Label.h"

SectionPage::SectionPage(const QString& title, QWidget* parent) : ScrollPage(parent){
    column->setContentsMargins(36, 24, 36, 32);
    header = new QHBoxLayout();
    header->setSpacing(4);
    QVBoxLayout* titles = new QVBoxLayout();
    titles->setSpacing(2);
    titles->addWidget(new Label(title, TextStyle::Title));
    facts = new Label("", TextStyle::Meta, TextColor::Ink3);
    titles->addWidget(facts);
    header->addLayout(titles, 1);
    column->addLayout(header);
    facts->hide();
}

void SectionPage::setFacts(const QString& text){
    facts->setText(text);
    facts->setVisible(!text.isEmpty());
}

QString SectionPage::factsText() const{
    return facts->text();
}
