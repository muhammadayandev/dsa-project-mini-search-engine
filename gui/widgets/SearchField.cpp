#include "SearchField.h"
#include "../theme/Icons.h"
#include "../theme/Theme.h"
#include "../theme/Type.h"
#include "Button.h"
#include "Painting.h"
#include "SuggestionList.h"
#include <QEvent>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QKeyEvent>
#include <QMouseEvent>

SearchField::SearchField(SearchFieldSize fieldSize, QWidget* parent)
    : QWidget(parent), size(fieldSize),
      hoverAmount(this, 0.0, [this]{ update(); }),
      focusAmount(this, 0.0, [this]{ update(); }){
    setAttribute(Qt::WA_Hover);
    setCursor(Qt::IBeamCursor);
    const bool large = size == SearchFieldSize::Large;
    setFixedHeight((large ? 58 : 42) + 2 * MARGIN);

    edit = new QLineEdit(this);
    edit->setFrame(false);
    edit->setFont(large ? Type::font(TextStyle::Query) : Type::font(15, QFont::Normal, -0.01));
    edit->setPlaceholderText(tr("A word, a phrase, or terms joined by AND, OR"));
    edit->setAccessibleName(tr("Search your library"));
    edit->installEventFilter(this);

    button = new Button(large ? tr("Search") : QString(), large ? ButtonKind::Primary : ButtonKind::Ghost, this);
    if(large){
        button->setShape(40, 17, 9);
    }
    else{
        button->setIconShape(Icon::Close);
        button->setShape(32, 8, 7);
        button->setAccessibleName(tr("Clear search"));
        button->setToolTip(tr("Clear search"));
    }
    button->setCursor(Qt::ArrowCursor);

    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(MARGIN + (large ? 19 + 20 + 10 : 14 + 17 + 10), MARGIN, MARGIN + (large ? 10 : 5) - Button::MARGIN, MARGIN);
    layout->setSpacing(8);
    layout->addWidget(edit, 1);
    layout->addWidget(button);

    suggestions = new SuggestionList(this);
    connect(suggestions, &SuggestionList::chosen, this, &SearchField::useSuggestion);
    connect(edit, &QLineEdit::textEdited, this, [this](const QString& text){
        typing = true;
        suggestions->clearCurrent();   // It was chosen for the text before this change
        emit typed(text);
    });
    connect(edit, &QLineEdit::returnPressed, this, &SearchField::submit);
    connect(button, &QAbstractButton::clicked, this, [this]{
        if(size == SearchFieldSize::Large){
            submit();
        }
        else{
            emit cleared();
        }
    });
    connect(&Theme::instance(), &Theme::changed, this, &SearchField::applyTheme);
    applyTheme();
}

void SearchField::applyTheme(){
    QPalette palette = edit->palette();
    palette.setColor(QPalette::Base, Qt::transparent);
    palette.setColor(QPalette::Text, Theme::colors().ink);
    palette.setColor(QPalette::PlaceholderText, Theme::colors().ink3);
    edit->setPalette(palette);
    update();
}

void SearchField::submit(){
    hideSuggestions();
    emit submitted(edit->text());
}

void SearchField::setSuggestionArea(QWidget* area){
    suggestions->setParent(area);
}

const SuggestionList* SearchField::suggestionList() const{
    return suggestions;
}

void SearchField::setSuggestions(const QVector<WordSuggestion>& words){
    if(!typing || !edit->hasFocus()){
        return;
    }
    if(words.isEmpty()){
        suggestions->close();
        return;
    }
    int typedLength = (int)LiveQuery::read(edit->text()).prefix.size();
    QPoint corner = mapTo(suggestions->parentWidget(), QPoint(MARGIN, height() - MARGIN + 8));
    suggestions->open(words, typedLength, corner, width() - 2 * MARGIN);
}

// Completes the word being typed and searches at once
void SearchField::useSuggestion(const QString& word){
    QString prefix = LiveQuery::read(edit->text()).prefix;
    if(prefix.isEmpty() || !word.startsWith(prefix)){
        return;   // Clicked just as the text changed
    }
    edit->setText(edit->text().chopped(prefix.size()) + word);
    submit();
}

void SearchField::hideSuggestions(){
    typing = false;
    suggestions->close();
}

QString SearchField::text() const{
    return edit->text();
}

void SearchField::setText(const QString& text){
    hideSuggestions();
    edit->setText(text);
}

void SearchField::focusField(){
    edit->setFocus(Qt::OtherFocusReason);
}

bool SearchField::isFieldFocused() const{
    return edit->hasFocus();
}

qreal SearchField::focusProgress() const{
    return focusAmount.value();
}

bool SearchField::eventFilter(QObject* watched, QEvent* event){
    if(watched == edit){
        if(event->type() == QEvent::FocusIn){
            focusAmount.animateTo(1.0, Motion::FOCUS);
        }
        else if(event->type() == QEvent::FocusOut){
            focusAmount.animateTo(0.0, Motion::FOCUS);
            hideSuggestions();
        }
        else if(event->type() == QEvent::KeyPress){
            int key = static_cast<QKeyEvent*>(event)->key();
            if(suggestions->isOpen()){
                if(key == Qt::Key_Down || key == Qt::Key_Up){
                    suggestions->move(key == Qt::Key_Down ? 1 : -1);
                    edit->setAccessibleDescription(suggestions->currentWord());   // Read out by screen readers
                    return true;
                }
                if(key == Qt::Key_Escape){
                    hideSuggestions();
                    return true;
                }
                if((key == Qt::Key_Return || key == Qt::Key_Enter) && !suggestions->currentWord().isEmpty()){
                    useSuggestion(suggestions->currentWord());
                    return true;
                }
            }
            else if(key == Qt::Key_Down){
                emit movedDown();
                return true;
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

bool SearchField::event(QEvent* event){
    if(event->type() == QEvent::HoverEnter){
        hoverAmount.animateTo(1.0, Motion::FOCUS);
    }
    else if(event->type() == QEvent::HoverLeave){
        hoverAmount.animateTo(0.0, Motion::FOCUS);
    }
    else if(event->type() == QEvent::MouseButtonPress){
        edit->setFocus(Qt::MouseFocusReason);   // The icon and padding belong to the field too
        return true;
    }
    return QWidget::event(event);
}

void SearchField::hideEvent(QHideEvent* event){
    hideSuggestions();
    QWidget::hideEvent(event);
}

void SearchField::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    const bool large = size == SearchFieldSize::Large;
    const qreal radius = large ? 13 : 9;
    qreal focus = focusAmount.value();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    QRectF box = QRectF(rect()).adjusted(MARGIN, MARGIN, -MARGIN, -MARGIN);

    Painting::softShadow(painter, box, radius, 3, 1, 0.5);
    Painting::softShadow(painter, box, radius, 16, 5, 0.75 * focus);
    if(focus > 0.0){
        Painting::outline(painter, box.adjusted(-1, -1, 1, 1), radius + 1, Theme::blend(QColor(0, 0, 0, 0), c.ring, focus), 4.0 * focus);
    }
    painter.setPen(Qt::NoPen);
    painter.setBrush(c.raised);
    painter.drawRoundedRect(box, radius, radius);
    Painting::outline(painter, box, radius, Theme::blend(Theme::blend(c.line2, c.ink3, hoverAmount.value()), c.ink2, focus));

    Icons::paint(painter, Icon::Search, large ? QRectF(box.left() + 19, box.center().y() - 10, 20, 20)
        : QRectF(box.left() + 14, box.center().y() - 8.5, 17, 17), c.ink3);
}
