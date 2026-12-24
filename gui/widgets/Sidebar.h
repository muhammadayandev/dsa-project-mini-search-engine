#ifndef SIDEBAR_H
#define SIDEBAR_H

#include <QButtonGroup>
#include <QStringList>
#include <QVector>
#include <QWidget>
#include "../theme/Icons.h"
#include "../theme/Motion.h"
#include "Button.h"

class Label;
class QVBoxLayout;

enum class Section{
    Search,
    Library,
    History,
    Statistics,
    Settings
};

// One entry of the main navigation
class NavigationItem : public ClickableWidget{
    Q_OBJECT

private:
    Icon icon;
    QString count;

public:
    NavigationItem(Icon itemIcon, const QString& text, QWidget* parent = nullptr);
    void setCount(const QString& text);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
};

// A recent search
class RecentItem : public ClickableWidget{
    Q_OBJECT

public:
    explicit RecentItem(QWidget* parent = nullptr);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
};

class Sidebar : public QWidget{
    Q_OBJECT

private:
    static constexpr int RECENT_COUNT = 5;

    QWidget* navigation;
    QButtonGroup group;
    QVector<NavigationItem*> items;
    AnimatedValue pillTop;
    Label* recentHeading;
    QVector<RecentItem*> recentItems;
    QString statusText;
    bool statusBusy = false;

    void addItem(QVBoxLayout* layout, Icon icon, const QString& text);

public:
    static constexpr int WIDTH = 228;

    explicit Sidebar(QWidget* parent = nullptr);
    void setSection(Section section);
    void setDocumentCount(int count);
    void setRecentSearches(const QStringList& queries);
    void setStatus(const QString& text, bool busy);
    QString status() const;
    qreal pillPosition() const;

signals:
    void sectionChosen(Section section);
    void recentChosen(const QString& query);

protected:
    void paintEvent(QPaintEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
};

#endif
