#include "SuggestionList.h"
#include "../service/DisplayText.h"
#include "../theme/Theme.h"
#include "../theme/Type.h"
#include "Painting.h"
#include <QMouseEvent>

SuggestionList::SuggestionList(QWidget* parent) : QWidget(parent), shown(this, 0.0, [this]{ update(); }){
    setFocusPolicy(Qt::NoFocus);
    setMouseTracking(true);
    setAccessibleName(tr("Suggestions"));
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
    hide();
}

void SuggestionList::open(const QVector<WordSuggestion>& suggestions, int typed, const QPoint& corner, int width){
    words = suggestions;
    typedLength = typed;
    current = -1;
    setGeometry(corner.x() - MARGIN, corner.y() - MARGIN, width + 2 * MARGIN, 2 * (MARGIN + PADDING) + ROW * (int)words.size());
    if(!isVisible()){
        shown.jumpTo(0.0);
        show();
        raise();
        shown.animateTo(1.0, Motion::FADE);
    }
    update();
}

void SuggestionList::close(){
    current = -1;
    hide();
}

bool SuggestionList::isOpen() const{
    return isVisible();
}

// Past either end, no word is highlighted and the typed text counts again
void SuggestionList::move(int step){
    int next = current + step;
    setCurrent(next < -1 ? (int)words.size() - 1 : next >= words.size() ? -1 : next);
}

void SuggestionList::clearCurrent(){
    setCurrent(-1);
}

QString SuggestionList::currentWord() const{
    return current >= 0 && current < words.size() ? words[current].word : QString();
}

int SuggestionList::count() const{
    return (int)words.size();
}

QPoint SuggestionList::rowCentre(int row) const{
    return rowArea(row).center().toPoint();
}

void SuggestionList::setCurrent(int row){
    if(row != current){
        current = row;
        update();
    }
}

QRectF SuggestionList::rowArea(int row) const{
    return QRectF(MARGIN + PADDING, MARGIN + PADDING + row * ROW, width() - 2 * (MARGIN + PADDING), ROW);
}

int SuggestionList::rowAt(const QPointF& point) const{
    for(int i = 0; i < words.size(); i++){
        if(rowArea(i).contains(point)){
            return i;
        }
    }
    return -1;
}

void SuggestionList::mouseMoveEvent(QMouseEvent* event){
    setCurrent(rowAt(event->position()));
}

void SuggestionList::mousePressEvent(QMouseEvent* event){
    int row = rowAt(event->position());
    if(row >= 0 && event->button() == Qt::LeftButton){
        emit chosen(words[row].word);
    }
}

void SuggestionList::leaveEvent(QEvent*){
    setCurrent(-1);
}

void SuggestionList::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setOpacity(shown.value());
    painter.translate(0, (shown.value() - 1.0) * 6.0);

    QRectF box = QRectF(rect()).adjusted(MARGIN, MARGIN, -MARGIN, -MARGIN);
    Painting::softShadow(painter, box, 12, 21, 5, 0.8);
    painter.setPen(Qt::NoPen);
    painter.setBrush(c.raised);
    painter.drawRoundedRect(box, 12, 12);
    Painting::outline(painter, box, 12, c.line2);

    QFont bold = Type::font(15, QFont::DemiBold, -0.011);
    QFont normal = Type::font(15, QFont::Normal, -0.008);
    for(int i = 0; i < words.size(); i++){
        QRectF row = rowArea(i);
        if(i == current){
            painter.setPen(Qt::NoPen);
            painter.setBrush(c.selected);
            painter.drawRoundedRect(row, 7, 7);
        }
        QRectF text = row.adjusted(13, 0, -13, 0);
        QString documents = tr("in %1").arg(DisplayText::count(words[i].documents, tr("document"), tr("documents")));
        QFont meta = Type::font(TextStyle::Meta);
        qreal metaWidth = QFontMetricsF(meta).horizontalAdvance(documents);

        QString begin = words[i].word.left(typedLength);
        QString rest = words[i].word.mid(typedLength);
        qreal beginWidth = QFontMetricsF(bold).horizontalAdvance(begin);
        qreal room = text.width() - metaWidth - 16 - beginWidth;
        painter.setFont(bold);
        painter.setPen(c.ink);
        painter.drawText(text, Qt::AlignVCenter | Qt::AlignLeft, begin);
        painter.setFont(normal);
        painter.setPen(c.ink2);
        painter.drawText(text.adjusted(beginWidth, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft,
                         QFontMetricsF(normal).elidedText(rest, Qt::ElideRight, qMax(0.0, room)));
        painter.setFont(meta);
        painter.setPen(i == current ? c.ink2 : c.ink3);
        painter.drawText(text, Qt::AlignVCenter | Qt::AlignRight, documents);
    }
}
