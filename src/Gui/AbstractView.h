/*
 * Copyright (c) 2013 Mark Liversedge (liversedge@gmail.com)
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
 * 
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation; either version 2 of the License, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc., 51
 * Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 */

#ifndef _GC_TabView_h
#define _GC_TabView_h 1

#include <QWidget>
#include <QFont>
#include <QFontMetrics>
#include <QMetaObject>
#include <QStackedWidget>

#include "Perspective.h"
#include "Colors.h"

#include "GcWindowRegistry.h"

#include "Settings.h"

class Context;
class BlankStatePage;

class AbstractView : public QWidget
{
    Q_OBJECT

    Q_PROPERTY(bool tiled READ isTiled WRITE setTiled USER true)
    Q_PROPERTY(bool selected READ isSelected WRITE setSelected USER true) // make this last always

    friend class ::MainWindow;

    public:

        virtual ~AbstractView();
        virtual void close() {};

        // get the view's widgets
        Perspective *page() { return perspective_;}

        // sidebar
        static QString ourStyleSheet();

        // tiled
        void setTiled(bool x) { _tiled=x; tileModeChanged(); }
        bool isTiled() const { return _tiled; }

        // load/save perspectives
        void restoreState(bool useDefault = false);
        void saveState();
        void appendPerspective(Perspective *page);

        void setPerspectives(QComboBox *perspectiveSelector, bool selectChart=false); // set the combobox when view selected
        void perspectiveSelected(int index); // combobox selections changed because the user selected a perspective
        int currentPerspective() const { if (pstack && pstack->currentIndex() >=0) return pstack->currentIndex(); else return 0; }

        // add a new perspective
        Perspective *addPerspective(const QString& name);
        void removePerspective(Perspective *);
        void swapPerspective(int from, int to); // reorder by moving 1 pos at a time

        // bottom
        void dragEvent(bool); // showbottom on drag event

        // select / deselect view
        void setSelected(bool x) { _selected=x; selectionChanged(); }
        bool isSelected() const { return _selected; }

        virtual GcViewType viewType() const = 0;
        virtual QString viewsUserName() const = 0; // user name for the view
        virtual QString viewsInternalName() const = 0; // internal name for the view

        void importChart(QMap<QString,QString>properties, bool select) { perspective_->importChart(properties, select); }

        bool importPerspective(const QString& filename);
        void exportPerspective(Perspective *, QString filename);

        AppearanceSettings defaultAppearance; // default state for sidebar etc

    signals:

        void sidebarClosed(); // the user dragged the sidebar closed.
        void onSelectionChanged();

    public slots:

        // interface used by the Tab class - must be implemented by a TabView
        virtual bool isBlank() = 0;
        virtual void setRide(RideItem*);
        virtual void checkBlank();

        // can be overriden by the derived class but we provide a working version
        virtual void sidebarChanged();
        virtual void tileModeChanged();
        virtual void selectionChanged();
        virtual void resetLayout(QComboBox *perspectiveSelector);

        virtual void addChart(GcWinID id);

        void configChanged(qint32);

        void resizeEvent(QResizeEvent*);

    protected:

        // Hide constructor to create an Abstract class
        AbstractView(MainWindow *mainWindow, const QString& viewsInternalName, const QString& heading);
        AbstractView(Context *context, const QString& viewsInternalName, const QString& heading);

        virtual Perspective* getViewsPerspective(const QString& name) const = 0;
        virtual ViewParser* getViewParser(bool useDefault) const = 0;

        Context *context; // this is only set for athlete specific views, otherwise nullptr
        MainWindow *mainWindow;
        const QString _internalViewName; // Cannot use the view's internalViewName() function as this is required in the destructor
        QString viewCfgPath; // directory path to the view's configuration

        // properties
        bool _tiled;
        bool _selected;
        bool active;
        bool perspectiveactive;

        QStackedWidget *stack;
        QPropertyAnimation *anim;

        Perspective *perspective_; // currently selected page
        QList<Perspective *> perspectives_;

        // the perspectives are stacked- charts and their associatated controls
        QStackedWidget *pstack, *cstack;
        BlankStatePage *blank_;

        bool loaded;

        // add the widgets to the view
        void setSidebar(QWidget *sidebar);
        void setPages(QStackedWidget *pages);
        void setBlank(BlankStatePage *blank);
        BlankStatePage *blank() { return blank_; }

        // Support view specific behaviour
        virtual void notifyViewStateRestored();
        virtual void notifyViewPerspectiveAdded(Perspective* page);
        virtual void notifyViewSidebarChanged() {}
        virtual int getViewSpecificPerspective() { return 0; }

    private slots:
        void onIdle();
        void onActive();

    private:
        void initialise(const QString& heading);
};

// reads in perspectives
class ViewParser : public QXmlDefaultHandler
{

public:

    // the results!
    QList<Perspective*> perspectives;
    int style;

    // unmarshall
    bool startDocument();
    bool endDocument();
    bool endElement( const QString&, const QString&, const QString &qName );
    bool startElement( const QString&, const QString&, const QString &name, const QXmlAttributes &attrs );
    bool characters( const QString& str );

protected:

    // Hide constructor to create an Abstract class
    ViewParser(Context* context, MainWindow *mainWindow, bool useDefault) : style(2), context(context), mainWindow(mainWindow), useDefault(useDefault) {}

    virtual Perspective* getViewParsersPerspective(const QString& name) const = 0;

    Context *context;
    MainWindow *mainWindow;
    GcChartWindow *chart;
    Perspective *page; // current
    bool useDefault; // force a reset by using the default layouts

};

#endif // _GC_TabView_h
