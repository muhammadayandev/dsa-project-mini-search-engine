#include "StatisticsPage.h"
#include "../service/DisplayText.h"
#include "../theme/Theme.h"
#include "../widgets/BarChart.h"
#include "../widgets/Label.h"
#include "../widgets/Switch.h"
#include <QHBoxLayout>
#include <QLocale>
#include <QPainter>
#include <cmath>

// A large number with what it counts below it
class StatisticsPage::Total : public QWidget{
private:
    QString number;
    QString name;

public:
    Total(){
        setFixedHeight(34 + 18);
        connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
    }

    void show(int value, const QString& what){
        number = QLocale(QLocale::English).toString(value);
        name = what;
        setAccessibleName(number + " " + name);
        qreal width = qMax(QFontMetricsF(numberFont()).horizontalAdvance(number), QFontMetricsF(Type::font(TextStyle::Meta)).horizontalAdvance(name));
        setFixedWidth((int)std::ceil(width) + 2);
        update();
    }

protected:
    static QFont numberFont(){
        return Type::font(28, QFont::DemiBold, -0.026);
    }

    void paintEvent(QPaintEvent*) override{
        const Palette& c = Theme::colors();
        QPainter painter(this);
        painter.setFont(numberFont());
        painter.setPen(c.ink);
        painter.drawText(QRectF(0, 0, width(), 34), Qt::AlignVCenter | Qt::AlignLeft, number);
        painter.setFont(Type::font(TextStyle::Meta));
        painter.setPen(c.ink3);
        painter.drawText(QRectF(0, 34, width(), 18), Qt::AlignVCenter | Qt::AlignLeft, name);
    }
};

namespace{

const int SIDE_BY_SIDE = 760;    // From this width on, the two charts stand next to each other

class Hairline : public QWidget{
public:
    Hairline(){
        setFixedHeight(1);
        connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
    }
protected:
    void paintEvent(QPaintEvent*) override{
        QPainter(this).fillRect(rect(), Theme::colors().line);
    }
};

Label* addTiming(QVBoxLayout* rows, const QString& name, const QString& until){
    QHBoxLayout* row = new QHBoxLayout();
    row->setContentsMargins(0, 5, 0, 5);
    row->addWidget(new Label(name, TextStyle::Body, TextColor::Ink2), 1);
    Label* value = new Label(until, TextStyle::Meta, TextColor::Ink3);
    row->addWidget(value);
    rows->addLayout(row);
    return value;
}

}

StatisticsPage::StatisticsPage(QWidget* parent) : SectionPage(tr("Statistics"), parent){
    filled = new QWidget();
    QVBoxLayout* rows = new QVBoxLayout(filled);
    rows->setContentsMargins(0, 24, 0, 0);
    rows->setSpacing(0);

    QHBoxLayout* totalsRow = new QHBoxLayout();
    totalsRow->setSpacing(56);
    for(int i = 0; i < 4; i++){
        totals.append(new Total());
        totalsRow->addWidget(totals.last());
    }
    totalsRow->addStretch(1);
    rows->addLayout(totalsRow);
    rows->addSpacing(26);
    rows->addWidget(new Hairline());
    rows->addSpacing(26);

    // Most frequent words
    QWidget* left = new QWidget();
    QVBoxLayout* leftRows = new QVBoxLayout(left);
    leftRows->setContentsMargins(0, 0, 0, 0);
    leftRows->setSpacing(0);
    QHBoxLayout* wordHead = new QHBoxLayout();
    wordHead->setSpacing(6);
    hideShort = new Switch(tr("Hide short words"), true);
    hideShort->setToolTip(tr("Words of up to three letters"));
    wordHead->addWidget(new Label(tr("Most frequent words"), TextStyle::Head), 1);
    wordHead->addWidget(new Label(tr("Hide short words"), TextStyle::Meta, TextColor::Ink3));
    wordHead->addWidget(hideShort);
    leftRows->addLayout(wordHead);
    leftRows->addSpacing(10);
    words = new BarChart(tr("Most frequent words"), 31, false);
    leftRows->addWidget(words);
    leftRows->addStretch(1);

    // How widely words are shared, and speed
    QWidget* right = new QWidget();
    QVBoxLayout* rightRows = new QVBoxLayout(right);
    rightRows->setContentsMargins(0, 3, 0, 0);
    rightRows->setSpacing(0);
    rightRows->addWidget(new Label(tr("How widely words are shared"), TextStyle::Head));
    rightRows->addSpacing(2);
    rightRows->addWidget(new Label(tr("Words found in fewer documents score higher."), TextStyle::Meta, TextColor::Ink3));
    rightRows->addSpacing(14);
    spread = new BarChart(tr("How widely words are shared"), 26, true);
    rightRows->addWidget(spread);
    rightRows->addSpacing(26);
    rightRows->addWidget(new Label(tr("Speed"), TextStyle::Head));
    rightRows->addSpacing(4);
    searchTime = addTiming(rightRows, tr("Last search"), tr("Timed after your next search"));
    indexTime = addTiming(rightRows, tr("Last index build"), tr("Timed after your next rebuild"));
    rightRows->addStretch(1);

    columns = new QBoxLayout(QBoxLayout::LeftToRight);
    columns->setSpacing(64);
    columns->addWidget(left, 5);
    columns->addWidget(right, 4);
    rows->addLayout(columns);
    column->addWidget(filled);
    column->addStretch(1);
    filled->hide();

    connect(hideShort, &QAbstractButton::toggled, this, [this]{
        showWords();
        words->grow(0);
    });
}

void StatisticsPage::setLibrary(const LibrarySnapshot& library, bool open){
    filled->setVisible(open);
    if(open){
        totals[0]->show((int)library.documents.size(), library.documents.size() == 1 ? tr("document") : tr("documents"));
        totals[1]->show(library.totalWords, tr("words in total"));
        totals[2]->show(library.uniqueWords, tr("different words"));
        setSearchCount((int)library.history.size());
    }
}

void StatisticsPage::setSearchCount(int searches){
    totals[3]->show(searches, searches == 1 ? tr("search saved") : tr("searches saved"));
}

void StatisticsPage::showWords(){
    QVector<Bar> bars;
    for(const WordCount& word : hideShort->isChecked() ? statistics.frequentLongWords : statistics.frequentWords){
        bars.append({word.word, word.occurrences, tr("%1, %2 in %3").arg(word.word,
            DisplayText::count(word.occurrences, tr("time"), tr("times")), DisplayText::count(word.documents, tr("document"), tr("documents")))});
    }
    words->setBars(bars);
}

QVector<QPair<QString, int>> StatisticsPage::spreadRows(const QVector<int>& spread){
    const int documents = (int)spread.size();
    QVector<QPair<QString, int>> rows;
    if(documents <= 8){
        for(int i = 0; i < documents; i++){
            rows.append({DisplayText::count(i + 1, tr("document"), tr("documents")), spread[i]});
        }
        return rows;
    }
    for(int first = 1, last = 1; first <= documents; first = last + 1, last = qMin(documents, last * 2)){
        int sum = 0;
        for(int i = first; i <= last; i++){
            sum += spread[i - 1];
        }
        rows.append({first == last ? DisplayText::count(first, tr("document"), tr("documents"))
            : tr("%1\u2013%2 documents").arg(first).arg(last), sum});
    }
    while(rows.size() > 1 && rows.last().second == 0){
        rows.removeLast();
    }
    return rows;
}

void StatisticsPage::setStatistics(const Statistics& newStatistics){
    statistics = newStatistics;
    showWords();
    QVector<Bar> bars;
    for(const auto& row : spreadRows(statistics.spread)){
        bars.append({row.first, row.second, QString()});
    }
    spread->setBars(bars);
}

void StatisticsPage::setSearchTime(double milliseconds){
    searchTime->setText(DisplayText::duration(milliseconds));
    searchTime->updateGeometry();
}

void StatisticsPage::setIndexTime(double milliseconds){
    indexTime->setText(DisplayText::duration(milliseconds));
    indexTime->updateGeometry();
}

void StatisticsPage::growBars(int delay){
    words->grow(delay);
    spread->grow(delay);
}

BarChart* StatisticsPage::wordChart() const{
    return words;
}

BarChart* StatisticsPage::spreadChart() const{
    return spread;
}

Switch* StatisticsPage::shortWordSwitch() const{
    return hideShort;
}

QString StatisticsPage::searchTimeText() const{
    return searchTime->text();
}

QString StatisticsPage::indexTimeText() const{
    return indexTime->text();
}

void StatisticsPage::resizeEvent(QResizeEvent* event){
    columns->setDirection(width() >= SIDE_BY_SIDE ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
    columns->setSpacing(width() >= SIDE_BY_SIDE ? 64 : 32);
    SectionPage::resizeEvent(event);
}
