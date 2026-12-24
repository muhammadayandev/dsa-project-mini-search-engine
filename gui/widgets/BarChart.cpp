#include "BarChart.h"
#include "../theme/Motion.h"
#include "../theme/Theme.h"
#include "../theme/Type.h"
#include <QHelpEvent>
#include <QLocale>
#include <QPainter>
#include <QToolTip>

static const int GROW = 520;
static const int STEP = 25;

BarChart::BarChart(const QString& name, int heightOfRow, bool quiet, QWidget* parent)
    : QWidget(parent), rowHeight(heightOfRow), quietLabels(quiet){
    setObjectName(name);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    connect(&growth, &QVariantAnimation::valueChanged, this, qOverload<>(&QWidget::update));
    connect(&growth, &QVariantAnimation::finished, this, qOverload<>(&QWidget::update));
    connect(&Theme::instance(), &Theme::changed, this, qOverload<>(&QWidget::update));
}

void BarChart::setBars(const QVector<Bar>& newBars){
    bars = newBars;
    setFixedHeight(rowHeight * (int)bars.size());
    QStringList spoken = {objectName()};
    for(const Bar& bar : std::as_const(bars)){
        spoken.append(bar.label + " " + QString::number(bar.value));
    }
    setAccessibleName(spoken.join(", "));
    update();
}

const QVector<Bar>& BarChart::shownBars() const{
    return bars;
}

void BarChart::grow(int delay){
    growth.stop();
    if(Motion::isReduced() || bars.isEmpty()){
        update();
        return;
    }
    const int length = GROW + STEP * (int)bars.size();
    growth.setStartValue(-delay);      // Counts milliseconds; the bars wait below zero
    growth.setEndValue(length);
    growth.setDuration(delay + length);
    growth.start();
}

qreal BarChart::growthOf(int row) const{
    if(growth.state() != QAbstractAnimation::Running){
        return 1.0;
    }
    static const QEasingCurve curve = Motion::easing();
    return curve.valueForProgress(qBound(0.0, (growth.currentValue().toInt() - row * STEP) / (qreal)GROW, 1.0));
}

void BarChart::paintEvent(QPaintEvent*){
    const Palette& c = Theme::colors();
    const QLocale english(QLocale::English);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QFont font = Type::font(TextStyle::Body);
    const QFontMetricsF metrics(font);
    painter.setFont(font);

    int largest = 1;
    qreal numbers = 26;
    for(const Bar& bar : std::as_const(bars)){
        largest = qMax(largest, bar.value);
        numbers = qMax(numbers, metrics.horizontalAdvance(english.toString(bar.value)) + 2);
    }
    const qreal labels = quietLabels ? 122 : 112;
    const qreal space = width() - labels - 12 - 12 - numbers;
    for(int i = 0; i < bars.size(); i++){
        QRectF row(0, i * rowHeight, width(), rowHeight);
        painter.setPen(quietLabels ? c.ink2 : c.ink);
        painter.drawText(QRectF(0, row.top(), labels, rowHeight), Qt::AlignVCenter | Qt::AlignLeft,
                         metrics.elidedText(bars[i].label, Qt::ElideRight, labels));
        painter.setPen(c.ink2);
        painter.drawText(row, Qt::AlignVCenter | Qt::AlignRight, english.toString(bars[i].value));
        if(bars[i].value > 0){
            painter.setPen(Qt::NoPen);
            painter.setBrush(c.ink);
            qreal length = qMax(2.0, space * bars[i].value / largest) * growthOf(i);
            painter.drawRoundedRect(QRectF(labels + 12, row.center().y() - 4, length, 8), 2, 2);
        }
    }
}

bool BarChart::event(QEvent* event){
    if(event->type() == QEvent::ToolTip){
        QHelpEvent* help = static_cast<QHelpEvent*>(event);
        int row = help->pos().y() / rowHeight;
        if(row >= 0 && row < bars.size() && !bars[row].hint.isEmpty()){
            QToolTip::showText(help->globalPos(), bars[row].hint, this);
        }
        else{
            QToolTip::hideText();
        }
        return true;
    }
    return QWidget::event(event);
}
