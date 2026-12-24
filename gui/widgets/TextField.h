#ifndef TEXT_FIELD_H
#define TEXT_FIELD_H

#include <QLineEdit>
#include "../theme/Motion.h"

// A small one-line text field
class TextField : public QLineEdit{
    Q_OBJECT

private:
    AnimatedValue focusAmount;

    void applyTheme();

public:
    static constexpr int MARGIN = 4;   // Room for the ring

    explicit TextField(const QString& name, QWidget* parent = nullptr);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
};

#endif
