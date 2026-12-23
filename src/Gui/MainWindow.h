/*
 * Copyright (c) 2006 Sean C. Rhea (srhea@srhea.net)
 * Copyright (c) 2012 Mark Liversedge (liversedge@gmail.com)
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

#ifndef _GC_MainWindow_h
#define _GC_MainWindow_h 1
#include "CheetahKit.h"

#include <memory>

#include <QDir>
#include <QtGui>
#include <QMainWindow>
#include <QStackedWidget>
#include "RideItem.h"
#include "TimeUtils.h"
#include "SplashScreen.h"

#ifdef Q_OS_MACOS
// What versions are supported by this SDK?
#include <AvailabilityMacros.h>
#endif

#if defined(WIN32)
// Macro to avoid Code Duplication in multiple files
// QtWebEngine puts it's cache into the User directory (only on Windows) - so do not show in list
# define SKIP_QTWE_CACHE \
   QStringList webEngineDirs; \
   webEngineDirs << "QtWebEngine" << "cache"; \
   if (webEngineDirs.contains(name)) continue;
#else
# define SKIP_QTWE_CACHE
#endif



class QTFullScreen;
class GcToolBar;
class Library;
class QtSegmentControl;
class SaveSingleDialogWidget;
class EquipmentView;

class MainWindow;
class Athlete;
class AthleteLoader;
class Context;
class AthleteTab;
class AbstractView;
class GGraphicsView;


extern QString gcroot;                  // root directory for gc

class MainWindow : public QMainWindow
{
    Q_OBJECT
    G_OBJECT

    public:

        MainWindow(const QDir &home);
        ~MainWindow(); // temp to zap db - will move to tab //

        void byebye() { close(); } // go bye bye for a restart
        bool init; // if constructor has completed set to true

        // currently selected tab
        EquipmentView *equipView() { return equipmentView; }
        AbstractView *getCurrentView();

        bool isStarting() const;

        const QVector<Context*>& getContexts() {return AthContexts_; }
 
    protected:

        friend class ::AthleteLoader;
        friend class ::GGraphicsView;
        QMap<QString,AthleteTab*> athletetabs;
        QList<AthleteTab*> tabList;

        virtual void resizeEvent(QResizeEvent*);
        virtual void moveEvent(QMoveEvent*);
        virtual void closeEvent(QCloseEvent*);

        QVector<Context*> AthContexts_;

        // working with splash screens
        SplashScreen *splash;

    signals:
        void backClicked();
        void forwardClicked();
        void openingAthlete(QString, Context *);
        void closingAthlete(QString, Context *);
        void newAthlete(QString);
        void closedAthlete(QString);
        void deletedAthlete(QString);
        void currentAthlete(QString);

    public slots:
        bool eventFilter(QObject*,QEvent*);

        // Menu bar
        void resyncWithDB();
        void reCalculateTiles();
        void writeEquipmentFile();
        void settings();

        // GUI
        void toggleFullScreen();
        void aboutDialog();
        void helpWindow();
        void helpView();
        void logBug();
        void support();

        void loadProgress(QString folder, double progress);

        // chart importing
        void importCharts(QStringList);

        // open and closing windows and tabs
        void closeWindow();

        void loadCompleted(QString name, Context *context);
        void allAthletesLoaded();

        void selectEquipment();

        void setSubChartMenu();
        void setChartMenu(QMenu *);
        void addChart(QAction*);
        void importChart();

        void enterWhatsThisMode();

        void configChanged(qint32);
        void onEditMenuAboutToShow();

    protected:

    private:

        int numAthletesToLoad = 0;

        // when loading athlete
        EquipmentView *equipmentView;

#ifndef Q_OS_MACOS
        QTFullScreen *fullScreen;
#endif

        QMenu *editMenu;

        bool pactive; // when programmatically manipulating selector

        // Not on Mac so use other types
        QPushButton *sidelist, *lowbar, *tabtile, *whatsthis;
        QPushButton *back, *forward;

        // the icons
        QIcon backIcon, forwardIcon, sidebarIcon, lowbarIcon, tiledIcon, whatIcon;

        // window and tab menu
        QMenu *openTabMenu;
        QSignalMapper *tabMapper;
        QLabel* space;

        // upload and sync menu
        QMenu *uploadMenu, *syncMenu, *measuresMenu;

        // backup
        QMenu *backupAthleteMenu;
        QSignalMapper *backupMapper;

        // delete
        QMenu *deleteAthleteMenu;
        QSignalMapper *deleteMapper;

        // chart menus
        QMenu *subChartMenu;

        // Toolbar state checkables in View menu / context
        QAction *styleAction;

        QAction *impPerspective;
        QAction *expPerspective;
        QAction *resetCharts;

        QAction *shareAction;
        QAction *checkAction;

        // Miscellany
        std::unique_ptr<QSignalMapper> toolMapper;

};

class ImportChartDialog : public QDialog
{
    Q_OBJECT

    public:
        ImportChartDialog(MainWindow *mainWindow, const QList<QMap<QString,QString>>& list);

    protected:
        QTableWidget *table;
        QPushButton *import, *cancel;

    public slots:
        void importClicked();
        void cancelClicked();

    private:
        MainWindow *mainWindow;
        QList<QMap<QString,QString> >list;

};

#endif // _GC_MainWindow_h
