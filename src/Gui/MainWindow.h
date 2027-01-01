/*
 * SPDX-FileCopyrightText: 2006 Sean C. Rhea (srhea@srhea.net)
 * SPDX-FileCopyrightText: 2012 Mark Liversedge (liversedge@gmail.com)
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _CK_MainWindow_h
#define _CK_MainWindow_h 1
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
class QtSegmentControl;
class EquipmentView;

class MainWindow;
class Athlete;
class Context;
class AbstractView;
class GGraphicsView;


extern QString gcroot; // root directory for gc

class MainWindow : public QMainWindow
{
    Q_OBJECT
    G_OBJECT

    public:

        MainWindow(const QDir &home);
        ~MainWindow();

        void byebye() { close(); } // go bye bye for a restart
        bool init = false; // if constructor has completed set to true

        AbstractView *getCurrentView();

        bool isStarting() const;

        void addChart();
        void setChartMenu(QMenu *);

        const QVector<Context*>& getContexts() {return AthContexts_; }
 
    protected slots:
        bool eventFilter(QObject*,QEvent*);

        // Menu bar
        void resyncWithDB();
        void writeEquipmentFile();
        void settings();
        void importChart();
        void toggleFullScreen();
        void userGuide();
        void logBug();
        void aboutDialog();

        // chart importing
        void importCharts(QStringList);

        // open and closing windows and tabs
        void closeWindow();

        void allAthletesLoaded();
        void loadProgress(QString folder, double progress);

        void configChanged(qint32);

    protected:

        void showEvent(QShowEvent *event) override;
        void resizeEvent(QResizeEvent*) override;
        void moveEvent(QMoveEvent*) override;
        void closeEvent(QCloseEvent*) override;

    private:

        QString reloadAllActivities(const QDir &home);

        QVector<Context*> AthContexts_;

        // working with splash screens
        SplashScreen *splash;

        QLabel* space;
        EquipmentView *equipmentView;

#ifndef Q_OS_MACOS
        QTFullScreen *fullScreen;
#endif
};

class ImportChartDialog : public QDialog
{
    Q_OBJECT

    public:
        ImportChartDialog(MainWindow *mainWindow, const QList<QMap<QString,QString>>& list);

    public slots:
        void importClicked();
        void cancelClicked();

    protected:
        QTableWidget *table;
        QPushButton *import, *cancel;

    private:
        MainWindow *mainWindow;
        QList<QMap<QString,QString> >list;

};

#endif // _CK_MainWindow_h
