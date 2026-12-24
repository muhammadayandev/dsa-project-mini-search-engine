#include "PreviewPane.h"
#include "../pages/ScrollPage.h"
#include "../service/DisplayText.h"
#include "../theme/Theme.h"
#include "../theme/Type.h"
#include "Button.h"
#include "Label.h"
#include "MarkedText.h"
#include "PageStack.h"
#include "Painting.h"
#include <QAbstractTextDocumentLayout>
#include <QKeyEvent>
#include <QTextBlock>
#include <QVBoxLayout>

static const int SIDE = 26;

// ---------------------------------------------------------------- MarkedDocument

MarkedDocument::MarkedDocument(QWidget* parent) : QTextEdit(parent){
    setReadOnly(true);
    setUndoRedoEnabled(false);
    setTabChangesFocus(true);
    setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setAccessibleName(tr("Document text"));
    document()->setDocumentMargin(0);
    setFont(Type::font(TextStyle::Reading));
    viewport()->setAutoFillBackground(false);
    setViewportMargins(0, 0, SIDE - 6, 0);
    connect(&Theme::instance(), &Theme::changed, this, [this]{
        int position = verticalScrollBar()->value();
        render();
        verticalScrollBar()->setValue(position);
    });
    render();
}

void MarkedDocument::showText(const QString& newText, const QVector<TextMark>& found){
    shownText = newText;
    marks = found;
    render();
    verticalScrollBar()->setValue(0);
    if(!marks.isEmpty()){
        // Only move if the first match would be out of sight
        QTextCursor first(document());
        first.setPosition((int)marks.first().start);
        int y = cursorRect(first).top();
        if(y > viewport()->height() - 60){
            verticalScrollBar()->setValue(y - viewport()->height() / 4);
        }
    }
}

QTextCharFormat MarkedDocument::plainFormat(){
    QTextCharFormat plain;
    plain.setFont(Type::font(TextStyle::Reading));
    plain.setForeground(Theme::colors().ink2);
    return plain;
}

void MarkedDocument::appendText(const QString& text){
    shownText += text;
    QTextCursor end(document());
    end.movePosition(QTextCursor::End);
    end.insertText(text, plainFormat());
}

qsizetype MarkedDocument::shownLength() const{
    return shownText.size();
}

void MarkedDocument::render(){
    QPalette colors = palette();
    colors.setColor(QPalette::Base, Qt::transparent);
    colors.setColor(QPalette::Text, Theme::colors().ink2);
    setPalette(colors);
    ScrollPage::styleScrollBar(verticalScrollBar());

    QTextBlockFormat block;
    block.setLineHeight(Type::lineHeight(TextStyle::Reading), QTextBlockFormat::FixedHeight);
    block.setBottomMargin(9);
    const QTextCharFormat plain = plainFormat();
    QTextCharFormat marked = plain;
    marked.merge(MarkedText::format());

    clear();
    QTextCursor cursor(document());
    cursor.beginEditBlock();
    cursor.setBlockFormat(block);
    qsizetype position = 0;
    for(const TextMark& mark : std::as_const(marks)){
        cursor.insertText(shownText.mid(position, mark.start - position), plain);
        cursor.insertText(shownText.mid(mark.start, mark.length), marked);
        position = mark.end();
    }
    cursor.insertText(shownText.mid(position), plain);
    cursor.endEditBlock();
}

void MarkedDocument::paintEvent(QPaintEvent* event){
    if(!marks.isEmpty()){
        QPainter painter(viewport());
        painter.setRenderHint(QPainter::Antialiasing);
        const qreal scrolled = verticalScrollBar()->value();
        const QRectF visible = QRectF(event->rect()).translated(0, scrolled);
        for(QTextBlock block = cursorForPosition(event->rect().topLeft()).block(); block.isValid(); block = block.next()){
            QRectF area = document()->documentLayout()->blockBoundingRect(block);
            if(area.top() > visible.bottom()){
                break;
            }
            MarkedText::paintMarkers(painter, *block.layout(), Type::font(TextStyle::Reading),
                                      block.layout()->position() - QPointF(0, scrolled), marks, block.position(), block.length() - 1);
        }
    }
    QTextEdit::paintEvent(event);
}

// ---------------------------------------------------------------- ScoreBreakdown

ScoreBreakdown::ScoreBreakdown(QWidget* parent) : QWidget(parent){
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
}

void ScoreBreakdown::showParts(const DocumentPreview& preview){
    total = preview.score;
    rows.clear();
    double others = 0.0;
    int left = 0;
    for(const ScorePart& part : preview.parts){
        bool phrase = part.word.isEmpty();
        // Long queries: the last row stands for the remaining words
        if(!phrase && preview.parts.size() > MOST_ROWS && rows.size() >= MOST_ROWS - 1){
            others += part.score;
            left++;
            continue;
        }
        if(phrase){
            rows.append({DisplayText::count(part.count, tr("exact phrase match"), tr("exact phrase matches")), "+" + QString::number(part.score, 'f', 2)});
        }
        else{
            rows.append({tr("%1, %2 in this document").arg(part.word, DisplayText::count(part.count, tr("time"), tr("times"))), QString::number(part.score, 'f', 2)});
        }
    }
    if(left > 0){
        rows.append({DisplayText::count(left, tr("more word"), tr("more words")), QString::number(others, 'f', 2)});
    }

    QStringList spoken = {tr("Relevance %1").arg(QString::number(total, 'f', 2))};
    for(const auto& row : std::as_const(rows)){
        spoken.append(row.first + ": " + row.second);
    }
    setAccessibleName(spoken.join(". "));
    setFixedHeight(14 + 18 + 6 + 22 * (int)rows.size() + 18);
    update();
}

void ScoreBreakdown::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    QPainter painter(this);
    painter.fillRect(QRectF(0, 0, width(), 1), c.line);
    auto line = [&](qreal y, const QString& left, const QString& right, const QFont& font, const QColor& color){
        painter.setFont(font);
        painter.setPen(color);
        QRectF area(SIDE, y, width() - 2 * SIDE, 18);
        QFontMetricsF metrics(font);
        painter.drawText(area, Qt::AlignVCenter | Qt::AlignRight, right);
        painter.drawText(area, Qt::AlignVCenter | Qt::AlignLeft, metrics.elidedText(left, Qt::ElideMiddle, area.width() - metrics.horizontalAdvance(right) - 12));
    };
    line(14, tr("Relevance"), QString::number(total, 'f', 2), Type::font(TextStyle::Label), c.ink);
    for(int i = 0; i < rows.size(); i++){
        line(14 + 18 + 6 + 2 + i * 22, rows[i].first, rows[i].second, Type::font(TextStyle::Meta), c.ink3);
    }
}

// ------------------------------------------------------------------- PreviewPane

static Button* iconButton(Icon icon, const QString& name){
    Button* button = new Button(QString(), ButtonKind::Ghost);
    button->setIconShape(icon);
    button->setShape(32, 8, 7);
    button->setAccessibleName(name);
    button->setToolTip(name);
    return button;
}

PreviewPane::PreviewPane(QWidget* parent) : QWidget(parent){
    setAccessibleName(tr("Document preview"));
    title = new Label("", TextStyle::Document);
    title->setWordWrap(true);
    fileName = new Label("", TextStyle::Meta, TextColor::Ink3);
    note = new Label(tr("This document is long, so only the part around the first match is shown. Open the file to read all of it."), TextStyle::Meta, TextColor::Ink2);
    note->setWordWrap(true);
    text = new MarkedDocument();
    score = new ScoreBreakdown();
    Button* open = iconButton(Icon::OpenFile, tr("Open file"));
    Button* folder = iconButton(Icon::Folder, tr("Show in folder"));
    closeButton = iconButton(Icon::Close, tr("Close preview"));
    closeButton->hide();

    QVBoxLayout* names = new QVBoxLayout();
    names->setContentsMargins(0, 6, 0, 0);
    names->setSpacing(3);
    names->addWidget(title);
    names->addWidget(fileName);
    names->addStretch(1);
    QHBoxLayout* head = new QHBoxLayout();
    head->setContentsMargins(SIDE, 16, SIDE - 8 - Button::MARGIN, 0);
    head->setSpacing(0);
    head->addLayout(names, 1);
    head->addSpacing(8);
    for(Button* button : {open, folder, closeButton}){
        head->addWidget(button, 0, Qt::AlignTop);
    }
    QHBoxLayout* noteRow = new QHBoxLayout();
    noteRow->setContentsMargins(SIDE, 10, SIDE, 0);
    noteRow->addWidget(note);
    QHBoxLayout* body = new QHBoxLayout();
    body->setContentsMargins(SIDE, 14, 6, 0);
    body->addWidget(text);

    QVBoxLayout* rows = new QVBoxLayout(this);
    rows->setContentsMargins(1, 0, 0, 0);
    rows->setSpacing(0);
    rows->addLayout(head);
    rows->addLayout(noteRow);
    rows->addLayout(body, 1);
    rows->addWidget(score);
    transition = new FadingPicture(this);

    connect(open, &QAbstractButton::clicked, this, [this]{ emit openRequested(document.filePath); });
    connect(folder, &QAbstractButton::clicked, this, [this]{ emit folderRequested(document.filePath); });
    connect(text->verticalScrollBar(), &QScrollBar::valueChanged, this, &PreviewPane::askForMore);
    connect(closeButton, &QAbstractButton::clicked, this, &PreviewPane::closeRequested);
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
}

void PreviewPane::showPreview(const DocumentPreview& preview, bool animated){
    document = preview;
    note->setVisible(preview.shortened);
    score->show();
    score->showParts(preview);
    present(preview.title, preview.fileName, preview.filePath, animated);
}

void PreviewPane::showDocument(const DocumentSummary& summary, const DocumentPart& firstPart, bool animated){
    document = DocumentPreview();
    document.documentId = summary.id;
    document.title = summary.title;
    document.fileName = summary.fileName;
    document.filePath = summary.filePath;
    document.text = firstPart.text;
    moreText = !firstPart.isLast;
    waitingForMore = false;
    note->hide();
    score->hide();
    present(summary.title, summary.fileName, summary.filePath, animated);
}

void PreviewPane::appendPart(const DocumentPart& part){
    if(part.documentId != document.documentId || part.start != text->shownLength()){
        return;
    }
    waitingForMore = false;
    moreText = !part.isLast;
    text->appendText(part.text);
}

void PreviewPane::askForMore(){
    QScrollBar* bar = text->verticalScrollBar();
    if(moreText && !waitingForMore && bar->value() > bar->maximum() - 3 * text->viewport()->height()){
        waitingForMore = true;
        emit moreNeeded(document.documentId, text->shownLength());
    }
}

int PreviewPane::documentId() const{
    return document.documentId;
}

void PreviewPane::setClosable(bool canClose){
    closable = canClose;
    closeButton->setVisible(closable || floating);
}

void PreviewPane::present(const QString& newTitle, const QString& name, const QString& path, bool animated){
    transition->hide();
    title->setText(newTitle);
    fileName->setText(name);
    fileName->setToolTip(path);
    layout()->activate();
    text->showText(document.text, document.marks);
    if(animated && isVisible() && !Motion::isReduced()){
        QRect inside = rect().adjusted(1, 0, 0, 0);
        transition->setGeometry(inside);
        transition->arrive(grab(inside), Motion::PAGE);
    }
}

const DocumentPreview& PreviewPane::preview() const{
    return document;
}

MarkedDocument* PreviewPane::textView() const{
    return text;
}

void PreviewPane::setFloating(bool above){
    floating = above;
    closeButton->setVisible(closable || floating);
    update();
}

void PreviewPane::keyPressEvent(QKeyEvent* event){
    if((closable || floating) && event->key() == Qt::Key_Escape){
        emit closeRequested();
        return;
    }
    QWidget::keyPressEvent(event);
}

void PreviewPane::resizeEvent(QResizeEvent* event){
    QWidget::resizeEvent(event);
    transition->hide();
}

void PreviewPane::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    QPainter painter(this);
    painter.fillRect(rect(), c.surface);
    painter.fillRect(QRectF(0, 0, 1, height()), floating ? c.line2 : c.line);
}
