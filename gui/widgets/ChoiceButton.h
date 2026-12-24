#ifndef CHOICE_BUTTON_H
#define CHOICE_BUTTON_H

#include <QStringList>
#include "Button.h"

class QMenu;

// Shows the current choice and opens a menu with the others
class ChoiceButton : public ClickableWidget{
    Q_OBJECT

private:
    QString name;
    QStringList choices;
    int current = 0;
    bool framed;

    void openMenu();

public:
    static constexpr int MARGIN = 4;

    // Framed looks like a field; otherwise it is quiet text
    ChoiceButton(const QString& what, const QStringList& options, bool withFrame, QWidget* parent = nullptr);
    int selectedIndex() const;
    void setSelectedIndex(int index);   // Does not emit chosen()
    void choose(int index);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void chosen(int index);

protected:
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
};

#endif
