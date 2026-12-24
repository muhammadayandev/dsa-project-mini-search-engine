#include "Sidebar.h"
#include "../theme/Theme.h"
#include "Label.h"
#include "Painting.h"
#include <QEvent>
#include <QVBoxLayout>

static const int ITEM_HEIGHT = 34;
static const int ITEM_STEP = 36;

NavigationItem::NavigationItem(Icon itemIcon, const QString& text, QWidget* parent)
    : ClickableWidget(parent), icon(itemIcon){
    setText(text);
    setAccessibleName(text);
    setCheckable(true);
    setFont(Type::font(13.5, QFont::Medium, -0.006));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void NavigationItem::setCount(const QString& text){
    count = text;
    update();
}

QSize NavigationItem::sizeHint() const{
    return QSize(180, ITEM_HEIGHT);
}

void NavigationItem::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    if(!isChecked() && hoverAmount.value() > 0.0){
        painter.setPen(Qt::NoPen);
        painter.setBrush(Theme::blend(QColor(0, 0, 0, 0), c.hover, hoverAmount.value()));
        painter.drawRoundedRect(rect(), 7, 7);
    }
    QColor ink = isChecked() ? c.ink : c.ink2;
    Icons::paint(painter, icon, QRectF(10, (height() - 17) / 2.0, 17, 17), ink);
    painter.setPen(ink);
    painter.setFont(font());
    painter.drawText(QRectF(37, 0, width() - 75, height()), Qt::AlignVCenter | Qt::AlignLeft, text());
    if(!count.isEmpty()){
        painter.setPen(isChecked() ? c.ink2 : c.ink3);   // The quiet tone is too faint on the highlight
        painter.setFont(Type::font(TextStyle::Meta));
        painter.drawText(QRectF(0, 0, width() - 10, height()), Qt::AlignVCenter | Qt::AlignRight, count);
    }
    if(keyboardFocus){
        Painting::outline(painter, QRectF(rect()).adjusted(1.5, 1.5, -1.5, -1.5), 5.5, c.ink, 1.75);
    }
}

RecentItem::RecentItem(QWidget* parent) : ClickableWidget(parent){
    setFont(Type::font(13, QFont::Normal, -0.006));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

QSize RecentItem::sizeHint() const{
    return QSize(180, 30);
}

void RecentItem::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::blend(QColor(0, 0, 0, 0), c.hover, hoverAmount.value()));
    painter.drawRoundedRect(rect(), 7, 7);
    painter.setPen(Theme::blend(c.ink2, c.ink, hoverAmount.value()));
    painter.setFont(font());
    QString shown = QFontMetricsF(font()).elidedText(text(), Qt::ElideRight, width() - 20);
    painter.drawText(QRectF(10, 0, width() - 20, height()), Qt::AlignVCenter | Qt::AlignLeft, shown);
    if(keyboardFocus){
        Painting::outline(painter, QRectF(rect()).adjusted(1.5, 1.5, -1.5, -1.5), 5.5, c.ink, 1.75);
    }
}

Sidebar::Sidebar(QWidget* parent)
    : QWidget(parent), pillTop(this, 0.0, [this]{ navigation->update(); }){
    setFixedWidth(WIDTH);
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 8, 10, 34);
    layout->setSpacing(0);

    navigation = new QWidget(this);
    navigation->installEventFilter(this);
    QVBoxLayout* navigationLayout = new QVBoxLayout(navigation);
    navigationLayout->setContentsMargins(0, 0, 0, 0);
    navigationLayout->setSpacing(ITEM_STEP - ITEM_HEIGHT);
    addItem(navigationLayout, Icon::Search, tr("Search"));
    addItem(navigationLayout, Icon::Library, tr("Library"));
    addItem(navigationLayout, Icon::History, tr("History"));
    addItem(navigationLayout, Icon::Statistics, tr("Statistics"));
    addItem(navigationLayout, Icon::Settings, tr("Settings"));
    items.first()->setChecked(true);
    layout->addWidget(navigation);

    layout->addSpacing(24);
    recentHeading = new Label(tr("Recent"), TextStyle::Meta, TextColor::Ink3, this);
    recentHeading->setContentsMargins(0, 0, 0, 0);
    QHBoxLayout* headingRow = new QHBoxLayout();
    headingRow->setContentsMargins(10, 0, 0, 5);
    headingRow->addWidget(recentHeading);
    layout->addLayout(headingRow);
    for(int i = 0; i < RECENT_COUNT; i++){
        RecentItem* item = new RecentItem(this);
        connect(item, &QAbstractButton::clicked, this, [this, item]{ emit recentChosen(item->text()); });
        recentItems.append(item);
        layout->addWidget(item);
        layout->addSpacing(1);
    }
    layout->addStretch(1);
    setRecentSearches({});

    connect(&group, &QButtonGroup::idClicked, this, [this](int id){
        setSection((Section)id);
        emit sectionChosen((Section)id);
    });
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
}

void Sidebar::addItem(QVBoxLayout* layout, Icon icon, const QString& text){
    NavigationItem* item = new NavigationItem(icon, text, navigation);
    group.addButton(item, (int)items.size());
    items.append(item);
    layout->addWidget(item);
}

void Sidebar::setSection(Section section){
    items[(int)section]->setChecked(true);
    qreal target = (int)section * ITEM_STEP;
    if(isVisible()){
        pillTop.animateTo(target, Motion::GLIDE);
    }
    else{
        pillTop.jumpTo(target);
    }
}

void Sidebar::setDocumentCount(int count){
    items[(int)Section::Library]->setCount(count > 0 ? QString::number(count) : QString());
}

// The newest five different searches
void Sidebar::setRecentSearches(const QStringList& queries){
    QStringList shown;
    for(const QString& query : queries){
        if(shown.size() == RECENT_COUNT){
            break;
        }
        if(!shown.contains(query)){
            shown.append(query);
        }
    }
    recentHeading->setVisible(!shown.isEmpty());
    for(int i = 0; i < recentItems.size(); i++){
        bool used = i < shown.size();
        recentItems[i]->setVisible(used);
        if(used){
            recentItems[i]->setText(shown[i]);
            recentItems[i]->setAccessibleName(shown[i]);
        }
    }
}

void Sidebar::setStatus(const QString& text, bool busy){
    if(text != statusText || busy != statusBusy){
        statusText = text;
        statusBusy = busy;
        update(0, height() - 34, width(), 34);
    }
}

QString Sidebar::status() const{
    return statusText;
}

qreal Sidebar::pillPosition() const{
    return pillTop.value();
}

// The gliding highlight is drawn behind the navigation items
bool Sidebar::eventFilter(QObject* watched, QEvent* event){
    if(watched == navigation && event->type() == QEvent::Paint){
        QPainter painter(navigation);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(Theme::colors().selected);
        painter.drawRoundedRect(QRectF(0, pillTop.value(), navigation->width(), ITEM_HEIGHT), 7, 7);
        return true;
    }
    return QWidget::eventFilter(watched, event);
}

void Sidebar::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    qreal centre = height() - 21;
    painter.setPen(QPen(c.ink3, 1.4));
    painter.setBrush(statusBusy ? QBrush(Qt::NoBrush) : QBrush(c.ink3));
    painter.drawEllipse(QPointF(24, centre), 3, 3);
    painter.setPen(c.ink3);
    painter.setFont(Type::font(TextStyle::Meta));
    QString shown = QFontMetricsF(painter.font()).elidedText(statusText, Qt::ElideRight, width() - 50);
    painter.drawText(QRectF(37, centre - 10, width() - 47, 20), Qt::AlignVCenter | Qt::AlignLeft, shown);
}
