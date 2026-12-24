#include "SettingsPage.h"
#include "../AppSettings.h"
#include "../widgets/Button.h"
#include "../widgets/ChoiceButton.h"
#include "../widgets/Label.h"
#include "../widgets/SegmentedControl.h"
#include "../widgets/Switch.h"
#include <QCoreApplication>
#include <QDir>
#include <QHBoxLayout>
#include <QPainter>

namespace{

const int SUGGESTION_COUNTS[] = {5, 3, 0};

// A setting with its control on the right and a hairline below
class SettingRow : public QWidget{
public:
    SettingRow(){
        connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
    }

protected:
    void paintEvent(QPaintEvent*) override{
        QPainter painter(this);
        painter.fillRect(QRectF(0, height() - 1, width(), 1), Theme::colors().line);
    }
};

}

SettingsPage::SettingsPage(const AppSettings& settings, QWidget* parent) : SectionPage(tr("Settings"), parent){
    content->setMaximumWidth(660 + 72);

    addHeading(tr("Appearance"), 20);
    theme = new SegmentedControl(tr("Theme"), {tr("Match Windows"), tr("Light"), tr("Dark")}, (int)settings.themeMode());
    addRow(tr("Theme"), nullptr, theme);
    motion = new SegmentedControl(tr("Motion"), {tr("Match Windows"), tr("Full"), tr("Reduced")}, (int)settings.motionMode());
    addRow(tr("Motion"), new Label(tr("Reduced keeps progress and drops everything decorative."), TextStyle::Meta, TextColor::Ink3), motion);

    addHeading(tr("Search"), 28);
    suggestions = new ChoiceButton(tr("Suggestions while typing"), {tr("5 words"), tr("3 words"), tr("Off")}, true);
    for(int i = 0; i < 3; i++){
        if(SUGGESTION_COUNTS[i] == settings.suggestionCount()){
            suggestions->setSelectedIndex(i);
        }
    }
    addRow(tr("Suggestions while typing"), nullptr, suggestions);
    offerAllWords = new Switch(tr("Offer to match all words when a phrase isn't found"), settings.offersAllWords());
    addRow(tr("Offer \u201Cmatch all words\u201D when a phrase isn't found"), nullptr, offerAllWords);

    addHeading(tr("Library"), 28);
    folder = new Label("", TextStyle::Meta, TextColor::Ink3);
    Button* change = new Button(tr("Change"), ButtonKind::Secondary);
    addRow(tr("Data folder"), folder, change);

    column->addSpacing(22);
    Label* about = new Label(tr("Mini Search Engine %1. C++17 engine with a Qt %2 interface. Changed documents are noticed at every start.")
        .arg(QCoreApplication::applicationVersion(), QString::fromLatin1(qVersion())), TextStyle::Meta, TextColor::Ink3);
    about->setWordWrap(true);
    column->addWidget(about);
    column->addStretch(1);

    connect(theme, &SegmentedControl::selected, this, [this](int index){ emit themeChosen((ThemeMode)index); });
    connect(motion, &SegmentedControl::selected, this, [this](int index){ emit motionChosen((MotionMode)index); });
    connect(suggestions, &ChoiceButton::chosen, this, [this](int index){ emit suggestionCountChosen(SUGGESTION_COUNTS[index]); });
    connect(offerAllWords, &QAbstractButton::toggled, this, &SettingsPage::offerAllWordsChosen);
    connect(change, &QAbstractButton::clicked, this, &SettingsPage::changeFolderRequested);
}

void SettingsPage::addHeading(const QString& text, int spaceAbove){
    column->addSpacing(spaceAbove);
    column->addWidget(new Label(text, TextStyle::Head));
}

void SettingsPage::addRow(const QString& title, Label* detail, QWidget* control){
    SettingRow* row = new SettingRow();
    QHBoxLayout* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 12, 0, 13);
    layout->setSpacing(24);
    QVBoxLayout* texts = new QVBoxLayout();
    texts->setSpacing(0);
    texts->addWidget(new Label(title, TextStyle::Body));
    if(detail != nullptr){
        texts->addWidget(detail);
    }
    layout->addLayout(texts, 1);
    layout->addWidget(control, 0, Qt::AlignVCenter);
    column->addWidget(row);
}

void SettingsPage::setLibraryFolder(const QString& path){
    folder->setText(path.isEmpty() ? tr("Not chosen yet") : QDir::toNativeSeparators(path));
    folder->setToolTip(folder->text());
}

SegmentedControl* SettingsPage::themeControl() const{
    return theme;
}

SegmentedControl* SettingsPage::motionControl() const{
    return motion;
}

ChoiceButton* SettingsPage::suggestionControl() const{
    return suggestions;
}

Switch* SettingsPage::allWordsControl() const{
    return offerAllWords;
}
