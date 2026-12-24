#ifndef SEARCH_FIELD_H
#define SEARCH_FIELD_H

#include <QWidget>
#include "../service/EngineTypes.h"
#include "../theme/Motion.h"

class QLineEdit;
class Button;
class SuggestionList;

enum class SearchFieldSize{
    Large,     // On the home page, with a Search button
    Compact    // Above the results, with a button that clears it
};

// The search field. A soft halo grows around it when it is focused, and words from the
// index are suggested below it while typing.
class SearchField : public QWidget{
    Q_OBJECT

private:
    QLineEdit* edit;
    Button* button;
    SuggestionList* suggestions;
    SearchFieldSize size;
    bool typing = false;       // Late suggestions are dropped once typing has ended
    AnimatedValue hoverAmount;
    AnimatedValue focusAmount;

    void applyTheme();
    void submit();
    void useSuggestion(const QString& word);
    void hideSuggestions();

public:
    static constexpr int MARGIN = 16;   // Room for the halo and shadow

    explicit SearchField(SearchFieldSize fieldSize = SearchFieldSize::Large, QWidget* parent = nullptr);
    void setSuggestionArea(QWidget* area);   // The widget over which suggestions may be drawn
    void setSuggestions(const QVector<WordSuggestion>& words);
    const SuggestionList* suggestionList() const;
    QString text() const;
    void setText(const QString& text);
    void focusField();
    bool isFieldFocused() const;
    qreal focusProgress() const;

signals:
    void typed(const QString& text);      // Only when the user edits the text
    void cleared();
    void movedDown();                     // Down arrow while no suggestions are open
    void submitted(const QString& text);

protected:
    void paintEvent(QPaintEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    bool event(QEvent* event) override;
    void hideEvent(QHideEvent* event) override;
};

#endif
