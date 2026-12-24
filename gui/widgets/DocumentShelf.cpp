#include "DocumentShelf.h"
#include "../service/DisplayText.h"
#include "../theme/Theme.h"
#include "../theme/Type.h"
#include "Painting.h"

static const int GAP = 20;
static const int LIFT = 6;          // Room above for the hover movement and shadow
static const int SIDE = 4;          // Room at the sides for the outline
static const int CAPTION = 50;      // Title and word count below the page

DocumentPicture DocumentPicture::of(const QString& text, const QVector<TextMark>& marks){
    DocumentPicture picture;
    qreal x = 12;
    qreal y = 13;
    qsizetype i = 0;
    qsizetype mark = 0;
    bool first = true;
    bool newLine = false;
    while(i < text.size() && y < 146){
        if(!text[i].isLetterOrNumber()){
            newLine = newLine || text[i] == '\n';
            i++;
            continue;
        }
        qsizetype start = i;
        while(i < text.size() && text[i].isLetterOrNumber()){
            i++;
        }
        qreal width = qMin(97.0, (i - start) * 2.25);
        if(newLine && !first){
            x = 12;
            y += 10;
        }
        else if(x + width > 109){
            x = 12;
            y += 6.4;
        }
        while(mark < marks.size() && marks[mark].end() <= start){
            mark++;
        }
        bool lit = mark < marks.size() && marks[mark].start < i;
        if(y < 146){
            if(lit){
                picture.found.addRect(QRectF(x - 1, y - 1, width + 2, 5));
            }
            else{
                picture.words.addRect(QRectF(x, y, width, 3));
            }
        }
        x += width + 3;
        first = false;
        newLine = false;
    }
    return picture;
}

void DocumentPicture::paint(QPainter& painter, const QRectF& area, qreal glow, qreal radius) const{
    const Palette& c = Theme::colors();
    painter.setPen(Qt::NoPen);
    painter.setBrush(c.page);
    painter.drawRoundedRect(area, radius, radius);
    Painting::outline(painter, area, radius, c.line);
    painter.save();
    painter.translate(area.topLeft());
    painter.scale(area.width() / 120.0, area.height() / 158.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(c.pageWord);
    painter.drawPath(words);
    painter.setBrush(Theme::blend(c.pageWord, c.pageMarker, glow));
    painter.drawPath(found);
    painter.restore();
}

DocumentCard::DocumentCard(QWidget* parent)
    : ClickableWidget(parent), arrival(this, 1.0, [this]{ update(); }),
      glow(this, 0.0, [this]{ update(); }), dimming(this, 0.0, [this]{ update(); }){
}

void DocumentCard::setDocument(const DocumentSummary& summary){
    document = summary;
    picture = DocumentPicture::of(summary.openingText);
    matches = -1;
    glow.jumpTo(0.0);
    dimming.jumpTo(0.0);
    setToolTip(summary.fileName);
    setAccessibleName(summary.title);
    update();
}

int DocumentCard::documentId() const{
    return document.id;
}

void DocumentCard::setLiveQuery(const LiveQuery& query){
    if(query.words.isEmpty() && query.prefix.isEmpty()){
        matches = -1;
        glow.animateTo(0.0, Motion::FADE);
        dimming.animateTo(0.0, Motion::FADE);
        update();
        return;
    }
    picture = DocumentPicture::of(document.openingText, TextMarks::findLive(document.openingText, query.words, query.prefix));
    if(glow.targetValue() < 1.0){
        glow.animateTo(1.0, Motion::FADE);
    }
    update();
}

void DocumentCard::setLiveMatches(int count){
    matches = count;
    dimming.animateTo(count == 0 ? 1.0 : 0.0, Motion::GLIDE);
    setAccessibleDescription(DisplayText::count(count, tr("match"), tr("matches")));
    update();
}

int DocumentCard::liveMatches() const{
    return matches;
}

void DocumentCard::arrive(int position){
    arrival.jumpTo(0.0);
    arrival.animateTo(1.0, Motion::ENTER, qMin(position, Motion::STAGGER_LIMIT - 1) * Motion::STAGGER + 1);
}

int DocumentCard::heightFor(int width){
    return LIFT + qRound((width - 2 * SIDE) * 158.0 / 120.0) + CAPTION;
}

void DocumentCard::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setOpacity(arrival.value());
    qreal hover = hoverAmount.value();
    painter.translate(0, (1.0 - arrival.value()) * 10.0 - 3.0 * hover);

    qreal pageWidth = width() - 2 * SIDE;
    QRectF page(SIDE, LIFT, pageWidth, pageWidth * 158.0 / 120.0);
    Painting::softShadow(painter, page, 5, 4 + qRound(6 * hover), 1 + qRound(3 * hover), 0.45 + 0.4 * hover);
    painter.setOpacity(arrival.value() * (1.0 - 0.55 * dimming.value()));
    picture.paint(painter, page, glow.value());
    painter.setOpacity(arrival.value());

    QFont titleFont = Type::font(TextStyle::Label);
    painter.setFont(titleFont);
    painter.setPen(Theme::blend(c.ink, c.ink3, dimming.value()));
    painter.drawText(QRectF(SIDE, page.bottom() + 10, pageWidth, 18), Qt::AlignVCenter | Qt::AlignLeft,
                     QFontMetricsF(titleFont).elidedText(document.title, Qt::ElideRight, pageWidth));
    painter.setFont(Type::font(TextStyle::Meta));
    painter.setPen(c.ink3);
    painter.drawText(QRectF(SIDE, page.bottom() + 28, pageWidth, 18), Qt::AlignVCenter | Qt::AlignLeft,
                     matches < 0 ? DisplayText::count(document.words, tr("word"), tr("words"))
                                 : DisplayText::count(matches, tr("match"), tr("matches")));
    if(keyboardFocus){
        Painting::focusRing(painter, page, 5);
    }
}

DocumentShelf::DocumentShelf(QWidget* parent) : QWidget(parent){
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    for(int i = 0; i < SHOWN; i++){
        DocumentCard* card = new DocumentCard(this);
        card->hide();
        connect(card, &QAbstractButton::clicked, this, [this, card]{ emit documentChosen(card->documentId()); });
        cards.append(card);
    }
}

void DocumentShelf::setDocuments(const QVector<DocumentSummary>& documents, bool animated){
    used = qMin((int)documents.size(), SHOWN);
    for(int i = 0; i < SHOWN; i++){
        cards[i]->setVisible(i < used);
        if(i < used){
            cards[i]->setDocument(documents[i]);
            if(animated){
                cards[i]->arrive(i);
            }
        }
    }
    placeCards();
}

QVector<int> DocumentShelf::documentIds() const{
    QVector<int> ids;
    for(int i = 0; i < used; i++){
        ids.append(cards[i]->documentId());
    }
    return ids;
}

void DocumentShelf::setLiveQuery(const LiveQuery& query){
    for(int i = 0; i < used; i++){
        cards[i]->setLiveQuery(query);
    }
}

void DocumentShelf::setLiveMatches(const QHash<int, int>& matches){
    for(int i = 0; i < used; i++){
        cards[i]->setLiveMatches(matches.value(cards[i]->documentId()));
    }
}

void DocumentShelf::resizeEvent(QResizeEvent* event){
    QWidget::resizeEvent(event);
    placeCards();
}

// One row of six, or two rows of three in a narrow window. The shelf sets its own
// height, because that follows from its width.
void DocumentShelf::placeCards(){
    int available = qMin(width(), MAXIMUM_WIDTH);
    int left = (width() - available) / 2;
    int perRow = available >= 640 ? 6 : 3;
    int step = GAP - 2 * SIDE;
    int cardWidth = (available - (perRow - 1) * step) / perRow;
    int cardHeight = DocumentCard::heightFor(cardWidth);
    for(int i = 0; i < cards.size(); i++){
        cards[i]->setGeometry(left + (i % perRow) * (cardWidth + step), (i / perRow) * (cardHeight + 12), cardWidth, cardHeight);
    }
    int rows = (used + perRow - 1) / perRow;
    setFixedHeight(rows * cardHeight + qMax(0, rows - 1) * 12);
}
