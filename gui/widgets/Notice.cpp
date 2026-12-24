#include "Notice.h"
#include "../theme/Theme.h"
#include "Button.h"
#include "Label.h"
#include <QHBoxLayout>
#include <QPainter>

Notice::Notice(QWidget* parent) : QWidget(parent){
    title = new Label("", TextStyle::Label);
    text = new Label("", TextStyle::Meta, TextColor::Ink2);
    text->setWordWrap(true);
    Button* close = new Button(QString(), ButtonKind::Ghost);
    close->setIconShape(Icon::Close);
    close->setShape(28, 6, 6);
    close->setAccessibleName(tr("Close message"));
    close->setToolTip(tr("Close message"));
    connect(close, &QAbstractButton::clicked, this, &QWidget::hide);

    QVBoxLayout* texts = new QVBoxLayout();
    texts->setSpacing(3);
    texts->addWidget(title);
    texts->addWidget(text);
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(12, 10, 4, 10);
    layout->addLayout(texts, 1);
    layout->addWidget(close, 0, Qt::AlignTop);
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
    hide();
}

void Notice::showMessage(const QString& heading, const QStringList& lines){
    QStringList shown = lines.mid(0, lines.size() > MOST_LINES ? MOST_LINES - 1 : MOST_LINES);
    if(shown.size() < lines.size()){
        shown.append(tr("and %1 more").arg(lines.size() - shown.size()));
    }
    title->setText(heading);
    text->setText(shown.join('\n'));
    text->setToolTip(lines.size() > shown.size() ? lines.mid(0, 40).join('\n') : QString());
    text->updateGeometry();
    setAccessibleName(heading + ". " + shown.join(". "));
    show();
}

QString Notice::message() const{
    return isHidden() ? QString() : title->text() + "\n" + text->text();
}

void Notice::paintEvent(QPaintEvent*){
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::colors().hover);
    painter.drawRoundedRect(rect(), 8, 8);
}
