#ifndef NOTICE_H
#define NOTICE_H

#include <QStringList>
#include <QWidget>

class Button;
class Label;

// A message that stays until it is closed, for things worth reading twice
class Notice : public QWidget{
    Q_OBJECT

private:
    static constexpr int MOST_LINES = 5;
    Label* title;
    Label* text;

public:
    explicit Notice(QWidget* parent = nullptr);
    void showMessage(const QString& heading, const QStringList& lines);
    QString message() const;       // Empty while nothing is shown

protected:
    void paintEvent(QPaintEvent* event) override;
};

#endif
