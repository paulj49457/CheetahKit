/*
 * SPDX-FileCopyrightText: 2011 Mark Liversedge (liversedge@gmail.com)
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _CK_ChartBar_h
#define _CK_ChartBar_h 1

#include <QtGui>
#include <QList>
#include <QAction>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QPushButton>
#include <QToolButton>
#include <QObject>
#include <QEvent>
#include <QPropertyAnimation>

class MainWindow;
class ChartBarItem;
class GcLabel;
class ButtonBar;

class ChartBar : public QWidget
{
    Q_OBJECT

    friend class ::ChartBarItem;

public:

    ChartBar(MainWindow *mainWindow);
    ~ChartBar();


public slots:

    void paintEvent (QPaintEvent *event);
    bool eventFilter(QObject *object, QEvent *e); // trap resize
    void addWidget(QString);
    void clear();
    void clicked(int);
    void triggerContextMenu(int);
    void removeWidget(int);
    void setText(int index, QString);
    void setColor(int index, QColor);
    void setWarning(int index, bool warning);
    void setCurrentIndex(int index);
    void scrollLeft();
    void scrollRight();
    void tidy(bool setwidth);
    void setChartMenu();
    void addChart(QAction*);
    void menuPopup();
    void configChanged(qint32); // appearance

signals:
    void contextMenu(int,int);
    void currentIndexChanged(int);
    void itemMoved(int from, int to);

protected:

    // dragging needs to work with these
    QScrollArea *scrollArea;
    QHBoxLayout *layout;
    QList<ChartBarItem*> buttons;

private:

    void paintBackground(QPaintEvent *);

    MainWindow *mainWindow;

    ButtonBar *buttonBar;
    QPushButton *left, *right; // scrollers, hidden if menu fits
    QPropertyAnimation *anim; // scroll left and right - animated to show whats happening
    QPushButton *menuButton;

    QFont buttonFont;
    QSignalMapper *signalMapper, *menuMapper;

    QMenu *barMenu, *chartMenu;

    int currentIndex_;
    bool state;
};

class ButtonBar : public QWidget
{
    Q_OBJECT;

public:

    ButtonBar(ChartBar *parent) : QWidget(parent), chartbar(parent) {}

public slots:

    void paintEvent (QPaintEvent *event);

private:

    void paintBackground(QPaintEvent *);
    ChartBar *chartbar;

};

class ChartBarItem : public QWidget
{
    Q_OBJECT

    public:
        ChartBarItem(ChartBar *parent);
        void setText(QString _text) { text = _text; }
        void setColor(QColor _color) { color = _color; update(); }
        void setWarning(bool _warning) { warning = _warning; update(); };
        void setChecked(bool _checked) { checked = _checked; update(); }
        bool isChecked() { return checked; }
        void setWidth(int x) { setFixedWidth(x); }
        void setHighlighted(bool x) { highlighted = x; }
        bool ishighlighted() const { return highlighted; }

        QString text;
    signals:
        void clicked(bool);
        void contextMenu();

    public slots:
        void paintEvent(QPaintEvent *);
        bool event(QEvent *e);

    private:
        ChartBar *chartbar;

        // managing dragging of tabs
        enum { Idle, Click, Clone, Drag } state;
        QPoint clickpos;
        int originalindex;
        int indexPos(int); // calculating drop position
        ChartBarItem *dragging;

        QColor color; // background when selected
        bool warning; // override text color
        bool checked;
        bool highlighted;

        QPainterPath triangle, hotspot;
};
#endif
