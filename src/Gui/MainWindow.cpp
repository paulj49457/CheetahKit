/*
 * SPDX-FileCopyrightText: 2006 Sean C. Rhea <srhea@srhea.net>
 * SPDX-FileCopyrightText: 2013 Mark Liversedge <liversedge@gmail.com>
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

// QT
#include <QApplication>
#include <QtGui>
#include <QRegExp>
#include <QMenuBar>
#include <QStyle>
#include <QTabBar>
#include <QStyleFactory>
#include <QRect>
#include <QMessageBox>

// DATA STRUCTURES
#include "MainWindow.h"
#include "Context.h"
#include "Athlete.h"
#include "EquipmentView.h"

#include "Colors.h"
#include "RideCache.h"
#include "RideItem.h"
#include "Settings.h"

#include "AboutDialog.h"
#include "ConfigDialog.h"

#include "GcToolBar.h"
#include "Perspective.h"
#include "Utils.h"

#if !defined(Q_OS_MACOS)
#include "QTFullScreen.h" // not mac!
#endif

#if defined(_MSC_VER) && defined(_WIN64)
#include "WindowsCrashHandler.cpp"
#endif

// Equipment management
#include "EquipmentCalculator.h"
#include "EquipmentCache.h"

extern ConfigDialog *configdialog_ptr;
extern QString gl_version;
extern double gl_major; // 1.x 2.x 3.x - we insist on 2.x or higher to enable OpenGL

// constants for gui
static int gl_toolheight=28;

MainWindow::MainWindow(const QDir &home)
{
    setAttribute(Qt::WA_DeleteOnClose);

    // create a splash to keep user informed on first load
    // first one in middle of display, not middle of window
    splash = new SplashScreen();

#ifndef Q_OS_MACOS
    fullScreen = new QTFullScreen(this);
#endif

    /*----------------------------------------------------------------------
     *  GUI setup
     *--------------------------------------------------------------------*/

    splash->showMessage(tr("Setting up GUI..."));

    if (appsettings->contains(CK_SETTINGS_MAIN_GEOM)) {
         restoreGeometry(appsettings->value(this, CK_SETTINGS_MAIN_GEOM).toByteArray());
         restoreState(appsettings->value(this, CK_SETTINGS_MAIN_STATE).toByteArray());
    } else {

         AppearanceSettings defaults = GSettings::defaultAppearanceSettings();

         // center on the available screen (minus toolbar/sidebar)
         move(defaults.windowsize.x(), defaults.windowsize.y());
         resize(defaults.windowsize.width(), defaults.windowsize.height());
     }

    /*----------------------------------------------------------------------
     *  Toolbar
     *--------------------------------------------------------------------*/

#ifdef Q_OS_LINUX
    // check opengl is available with version 2 or higher
    // only do this on Linux since Windows and MacOS have opengl "issues"
    QOffscreenSurface surf;
    surf.create();

    QOpenGLContext ctx;
    ctx.create();
    ctx.makeCurrent(&surf);

    // OpenGL version number
    gl_version = QString::fromUtf8((char *)(ctx.functions()->glGetString(GL_VERSION)));
    gl_major = Utils::number(gl_version);
#endif

    /*----------------------------------------------------------------------
     * Central Widget
     *--------------------------------------------------------------------*/

    QWidget *central = new QWidget(this);
    setContentsMargins(0,0,0,0);
    central->setContentsMargins(0,0,0,0);

    QVBoxLayout *mainLayout = new QVBoxLayout(central);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(0,0,0,0);

    QVBoxLayout *tablayout = new QVBoxLayout();
    tablayout->setSpacing(0);
    tablayout->setContentsMargins(0,0,0,0);
    mainLayout->addLayout(tablayout);

    space = new QLabel(this);
    QString menuColorString = CKolor(CTOOLBAR).name();
    QString spaceStyle = QString("QLabel { border: none; background-color: %1; height: %2; }"
                                ).arg(menuColorString).arg(20*dpiXFactor);
    space->setStyleSheet(spaceStyle);

    /*----------------------------------------------------------------------
     * Equipment Widget
     *--------------------------------------------------------------------*/

    QStackedWidget* equipControls = new QStackedWidget(this);
    equipmentView = new EquipmentView(this, equipControls);

    tablayout->addWidget(space);
    tablayout->addWidget(equipmentView);

    setCentralWidget(central);

    /*----------------------------------------------------------------------
     * Application Menus
     *--------------------------------------------------------------------*/

#ifdef WIN32
    menuBar()->setStyleSheet(QString("QMenuBar { color: black; background: %1; }"
                             "QMenuBar::item { color: black; background: %1; }").arg(menuColorString));
    menuBar()->setContentsMargins(0,0,0,0);
#endif

    //
    // APP MENU
    //

    QMenu *appMenu = menuBar()->addMenu(tr("&App"));

    auto *settingsAct = appMenu->addAction(tr("Settings..."));
    connect(settingsAct, &QAction::triggered, this, &MainWindow::settings);

    QAction *quitAct = new QAction(tr("&Quit"), appMenu);
    quitAct->setShortcuts(QKeySequence::Quit);
    quitAct->setShortcutContext(Qt::ApplicationShortcut);
    connect(quitAct, SIGNAL(triggered()), this, SLOT(closeWindow()));
    appMenu->addAction(quitAct);


    //
    // CHARTS MENU
    //

    QMenu *chartsMenu = menuBar()->addMenu(tr("&Charts"));

    chartsMenu->addAction(tr("New Chart..."), this, &MainWindow::addChart);

    chartsMenu->addAction(tr("Import Chart..."), this, &MainWindow::importChart);


    //
    // VIEW MENU
    //

    QMenu *viewMenu = menuBar()->addMenu(tr("&View"));

#ifndef Q_OS_MACOS
    viewMenu->addAction(tr("Toggle Full Screen"), QKeySequence("F11"), this, SLOT(toggleFullScreen()));
#endif


    //
    // DATA MENU
    //

    QMenu *dataMenu = menuBar()->addMenu(tr("&Data"));

    auto *resyncAct = dataMenu->addAction(tr("Resync with DB"));
    connect(resyncAct, &QAction::triggered, this, &MainWindow::resyncWithDB);

    dataMenu->addAction(tr("Write Eq File"), this, &MainWindow::writeEquipmentFile);


    //
    // HELP MENU
    //

    QMenu *helpMenu = menuBar()->addMenu(tr("&Help"));
    helpMenu->addAction(tr("&User Guide"), this, SLOT(userGuide()));
    helpMenu->addAction(tr("&Log a bug or feature request"), this, SLOT(logBug()));
    helpMenu->addSeparator();
    helpMenu->addAction(tr("&About Cheetah Kit"), this, SLOT(aboutDialog()));


    /*----------------------------------------------------------------------
     * Lets finish setup
     *--------------------------------------------------------------------*/

    // switch to the startup view, default is analysis.
    equipmentView->setSelected(true); // Ensure selected tab is visible.

    installEventFilter(this);

    // catch global config changes
    connect(GlobalContext::context(), SIGNAL(configChanged(qint32)), this, SLOT(configChanged(qint32)));
    configChanged(CONFIG_APPEARANCE);


#if defined(_MSC_VER) && defined(_WIN64)
    // set dbg/stacktrace directory for Windows to the athlete directory
    setCrashFilePath(home.canonicalPath().toStdString());

#endif

    /*----------------------------------------------------------------------
     * Lets load the athlete's activities
     *--------------------------------------------------------------------*/

    EquipmentCalculator::getInstance().initialise(this);
    QString titleNames = reloadAllActivities(home);

    setWindowIcon(QIcon(":images/gc.png"));
    setWindowTitle(titleNames);
    setContentsMargins(0,0,0,0);
    setAcceptDrops(true);

    init = true;

    // get rid of splash when currentTab is shown
    delete splash;
    splash = nullptr;

}

void
MainWindow::showEvent(QShowEvent *event) {

    static bool firstShown = false;
    QMainWindow::showEvent(event);
    if (!firstShown) {
        firstShown = true;
        QTimer::singleShot(0, this, &MainWindow::allAthletesLoaded);
    }
}

void
MainWindow::allAthletesLoaded()
{
    // recalculate the equipment values.
    GlobalContext::context()->requestEqRecalculation("startup complete");
}

QString
MainWindow::reloadAllActivities(const QDir &home)
{
    // delete the athletes and their activities
    for (Context* athCon : AthContexts_) delete athCon->athlete;
    qDeleteAll(AthContexts_);
    AthContexts_.clear();

    // reset the values in all the tiles
    GlobalContext::context()->requestEqRecalculation("reset values");

    QString title(home.absolutePath() + " [ ");
    QStringList athleteFolders = home.entryList(QDir::Dirs | QDir::NoDotAndDotDot);

    for (const QString& name : athleteFolders) {

        SKIP_QTWE_CACHE  // skip Folder Names created by QTWebEngine on Windows

        // ignore dot folders
        if (name.startsWith(".")) continue;

        title += name + " ";

        Context* context = new Context(this);
        AthContexts_.push_back(context);

        // open the athlete
        context->athlete = new Athlete(context, home.absolutePath() + "/" + name);
    }

    if (AthContexts_.empty()) {
        // tell user why we aborted !
        QMessageBox::critical(NULL, "Exiting", QString("Cannot find any Athlete directories!"));
        exit(0);
    }

    return title + "]";
}


/*----------------------------------------------------------------------
 * GUI
 *--------------------------------------------------------------------*/

void
MainWindow::resyncWithDB()
{
    qDebug() << "MainWindow::resyncWithDB";

    // Create a splash to inform user of work in progress
    if (!splash) splash = new SplashScreen();

    reloadAllActivities(QDir(gcroot));    

    // recalculate the equipment values.
    GlobalContext::context()->requestEqRecalculation("DB resync complete");

    // get rid of splash when currentTab is shown
    delete splash;
    splash = nullptr;
}

void
MainWindow::writeEquipmentFile()
{
    qDebug() << "MainWindow::writeEquipmentFile";

    // write the equipment xml file
    EquipmentCache::getInstance().writeXml();

    // write the equipment view's perspective file
    equipmentView->saveState();
}

void
MainWindow::settings()
{
    qDebug() << "MainWindow::settings";

    // Create a new config dialog only if it doesn't exist, use the first athlete as a default
    ConfigDialog *cd = configdialog_ptr ? configdialog_ptr
                                        : new ConfigDialog(gcroot, AthContexts_.first());

    // move to the centre of the screen
    cd->move(geometry().center()-QPoint(cd->geometry().width()/2, cd->geometry().height()/2));
    cd->show();
    cd->raise();
}

void
MainWindow::setChartMenu(QMenu *menu)
{
    // called when chart menu about to be shown
    // setup to only show charts that are relevant
    // to this view
    menu->clear();

    for(int i=0; GcWindows[i].relevance != GcViewType::NO_VIEW_SET; i++) {
        if (GcWindows[i].relevance & GcViewType::VIEW_EQUIPMENT)
            menu->addAction(GcWindows[i].name);
    }
}

void
MainWindow::addChart()
{
    equipmentView->addChart(GcWindowTypes::EquipmentOverview);
}

void
MainWindow::importChart()
{
    QString fileName = QFileDialog::getOpenFileName(this, tr("Select equipment chart file to import"), "", tr("CheetahKit chart files (*.gchart)"));

    if (!fileName.isEmpty()) {
        importCharts(QStringList()<<fileName);
    }
}

void
MainWindow::importCharts(QStringList list)
{
    QList<QMap<QString,QString> > charts;

    // parse charts into property pairs
    foreach(QString filename, list) {
        charts << GcChartWindow::chartPropertiesFromFile(filename);
    }

    // And import them with a dialog to select location
    ImportChartDialog importer(this, charts);
    importer.exec();
}

void
MainWindow::toggleFullScreen()
{
#ifndef Q_OS_MACOS
    if (fullScreen) fullScreen->toggle();
    else qDebug()<<"no fullscreen support compiled in.";
#endif
}

bool
MainWindow::eventFilter(QObject *o, QEvent *e)
{
    if (o == this) {
        if (e->type() == QEvent::WindowStateChange) {

            resizeEvent(NULL); // see below
        }
    }
    return false;
}

void
MainWindow::resizeEvent(QResizeEvent*)
{
    appsettings->setValue(CK_SETTINGS_MAIN_GEOM, saveGeometry());
    appsettings->setValue(CK_SETTINGS_MAIN_STATE, saveState());

}

void
MainWindow::moveEvent(QMoveEvent*)
{
    appsettings->setValue(CK_SETTINGS_MAIN_GEOM, saveGeometry());
}

void
MainWindow::closeEvent(QCloseEvent*)
{
    QGuiApplication::setOverrideCursor(Qt::WaitCursor);

    // main window is shutting down so prevent unnecessary equipment calculations
    EquipmentCalculator::getInstance().disableCalculations(true);

    appsettings->setValue(CK_SETTINGS_MAIN_GEOM, saveGeometry());
    appsettings->setValue(CK_SETTINGS_MAIN_STATE, saveState());
    QGuiApplication::restoreOverrideCursor();
}

MainWindow::~MainWindow()
{
    // this is last place to write the equipment cache xml data before the closure
    // of the QT windows causes tiles within the charts to be deleted, resulting in
    // their associated equipment cache items also being deleted.
    EquipmentCache::getInstance().writeXml();

    // aside from the tabs, we may need to clean
    // up any dangling widgets created in MainWindow::MainWindow (?)
    if (configdialog_ptr) configdialog_ptr->close();

    // delete the athletes and their activities
    for (Context* athCon : AthContexts_) delete athCon->athlete;
    qDeleteAll(AthContexts_);
    AthContexts_.clear();
}

void
MainWindow::userGuide()
{
    QDesktopServices::openUrl(QUrl("https://github.com/paulj49457/CheetahKit/wiki/CheetahKit"));
}

void
MainWindow::logBug()
{
    QDesktopServices::openUrl(QUrl("https://github.com/paulj49457/CheetahKit/issues"));
}

void
MainWindow::aboutDialog()
{
    AboutDialog *ad = new AboutDialog(AthContexts_.first());
    ad->exec();
}

AbstractView*
MainWindow::getCurrentView()
{
    return equipmentView;
}

bool
MainWindow::isStarting
() const
{
    return splash != nullptr;
}

void
MainWindow::closeWindow()
{
    QGuiApplication::setOverrideCursor(Qt::WaitCursor);
    // just call close, we might do more later
    appsettings->syncQSettings();
    QGuiApplication::restoreOverrideCursor();
    close();
}


/*----------------------------------------------------------------------
 * Notifiers - application level events
 *--------------------------------------------------------------------*/

void
MainWindow::configChanged(qint32)
{
    // Windows and Linux menu bar should match chrome
    QColor textCol(Qt::black);
    if (CKColor::luminance(CKolor(CTOOLBAR)) < 127)  textCol = QColor(Qt::white);
    QString menuColorString = CKolor(CTOOLBAR).name();
    menuBar()->setStyleSheet(QString("QMenuBar { color: %1; background: %2; }"
                             "QMenuBar::item { color: %1; background: %2; }")
                             .arg(textCol.name()).arg(menuColorString));

    space->setStyleSheet(QString("QLabel { border: none; background-color: %1; height: %2; }")
                            .arg(menuColorString).arg(20*dpiXFactor));

    // perspective selector mimics sidebar colors
    QColor selected;
    if (CKColor::invertColor(CKolor(CTOOLBAR)) == Qt::white) selected = QColor(Qt::lightGray);
    else selected = QColor(Qt::darkGray);

    QString buttonstyle = QString("QPushButton { border: none; border-radius: %2px; background-color: %1; "
                                                "padding-left: 0px; padding-right: 0px; "
                                                "padding-top:  0px; padding-bottom: 0px; }"
                                  "QPushButton:hover { background-color: %3; }"
                                  "QPushButton:hover:pressed { background-color: %3; }"
                                ).arg(CKolor(CTOOLBAR).name()).arg(3 * dpiXFactor).arg(CKolor(CHOVER).name());

    // on select
    QColor bg_select = CKColor::selectedColor(CKolor(CTOOLBAR));
    QColor fg_select = CKColor::invertColor(bg_select);

    QPalette pal = QApplication::palette();
    pal.setColor(QPalette::ToolTipBase, CKolor(CPLOTBACKGROUND));
    pal.setColor(QPalette::ToolTipText, CKColor::invertColor(CKolor(CPLOTBACKGROUND)));
    QApplication::setPalette(pal);

    //head->updateGeometry();
    repaint();
}

void
MainWindow::loadProgress
(QString folder, double progress)
{
    QString fileName = QFileInfo(folder).fileName();
    if (splash) {
        splash->showMessage(QString(tr("Loading %1's Activities: %2%")).arg(fileName).arg(static_cast<int>(progress)));
    }
}

/*--------------------------------------------------------------------------------
 *  Import Chart Dialog - select/deselect charts before importing them
 * -----------------------------------------------------------------------------*/
ImportChartDialog::ImportChartDialog(MainWindow *mainWindow, const QList<QMap<QString,QString>>& list) :
    QDialog(mainWindow), mainWindow(mainWindow), list(list)
{
    setWindowFlags(windowFlags());
    setWindowTitle(tr("Import Charts"));
    setWindowModality(Qt::ApplicationModal);
    setMinimumWidth(450 * dpiXFactor);
    QVBoxLayout *layout = new QVBoxLayout(this);

    table = new QTableWidget(this);
    cancel = new QPushButton(tr("Cancel"), this);
    import = new QPushButton(tr("Import"), this);

    // set table
#ifdef Q_OS_MAC
    table->setAttribute(Qt::WA_MacShowFocusRect, 0);
#endif
    table->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    table->setRowCount(list.count());
    table->setColumnCount(3);
    QStringList headings;
    headings<<"";
    headings<<tr("View");
    headings<<tr("Title");
    table->setHorizontalHeaderLabels(headings);
    table->setSortingEnabled(false);
    table->verticalHeader()->hide();
    table->setShowGrid(false);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);

    // Populate the list of named searches
    for(int i=0; i<list.count(); i++) {

        // select XXX fix widget...
        QCheckBox *c = new QCheckBox(this);
        c->setChecked(true);
        table->setCellWidget(i, 0, c);

        QComboBox *com = new QComboBox(this);
        com->setSizeAdjustPolicy(QComboBox::AdjustToContents); 

        // we should be able to import the chart to any relevant view
        int winId = list[i].value("TYPE").toInt();
        GcViewType chartRelevance = GcWindowRegistry::relevanceForId(GcWinID(winId));

        // add entries to combox for all relevant views
        if (chartRelevance & GcViewType::VIEW_ANALYSIS) com->addItem(tr("Activities"), static_cast<int>(GcViewType::VIEW_ANALYSIS));
        if (chartRelevance & GcViewType::VIEW_PLAN) com->addItem(tr("Plan"), static_cast<int>(GcViewType::VIEW_PLAN));
        if (chartRelevance & GcViewType::VIEW_TRENDS) com->addItem(tr("Trends"), static_cast<int>(GcViewType::VIEW_TRENDS));
        if (chartRelevance & GcViewType::VIEW_TRAIN) com->addItem(tr("Train"), static_cast<int>(GcViewType::VIEW_TRAIN));
        if (chartRelevance & GcViewType::VIEW_EQUIPMENT) com->addItem(tr("Equipment"), static_cast<int>(GcViewType::VIEW_EQUIPMENT));

        // ensure at least one relevance match
        if (com->count() > 0) {

            // get the default chart view stored in the file
            GcViewType chartDefaultView = GcViewType::NO_VIEW_SET;
            QString view = list[i].value("VIEW");

            if (view == "plan") { chartDefaultView = GcViewType::VIEW_PLAN; }
            else if (view == "analysis") { chartDefaultView = GcViewType::VIEW_ANALYSIS; }
            else if (view == "train") { chartDefaultView = GcViewType::VIEW_TRAIN; }
            else if (view == "home") { chartDefaultView = GcViewType::VIEW_TRENDS; }
            else if (view == "equipment") { chartDefaultView = GcViewType::VIEW_EQUIPMENT; }
            else { qDebug() << "The chart's default view" << view
                            << "is not recognised, defaulting to the first relevant view"; }

            // select the combo box index for the chart's default view,
            // default to first entry if the chart's default view cannot be found
            int index = com->findData(static_cast<int>(chartDefaultView));
            com->setCurrentIndex( (index != -1) ? index : 0);

        } else {
            chartRelevance = GcViewType::NO_VIEW_SET;
            com->addItem(tr("Unknown"), static_cast<int>(chartRelevance));
            qDebug() << "Chart type" << winId << "is not relevant for any View!";
        }

        table->setCellWidget(i,1,com);

        // title
        QTableWidgetItem* t = new QTableWidgetItem;
        t->setText(list[i].value("title"));
        t->setFlags(t->flags() & (~Qt::ItemIsEditable));
        table->setItem(i, 2, t);

        // ensure the chart cannot be imported if it is not relevant for any views
        if (chartRelevance == GcViewType::NO_VIEW_SET) {
            c->setChecked(false);
            c->setEnabled(false);
            com->setEnabled(false);
        }
    }

    layout->addWidget(table);

    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(import);
    buttons->addWidget(cancel);
    layout->addLayout(buttons);

    connect(import, SIGNAL(clicked(bool)), this, SLOT(importClicked()));
    connect(cancel, SIGNAL(clicked(bool)), this, SLOT(cancelClicked()));
}

void
ImportChartDialog::importClicked()
{
    // do stuff
    for(int i=0; i<list.count(); i++) {

        // is it checked?
        if (static_cast<QCheckBox*>(table->cellWidget(i,0))->isChecked()) {

            // Retrieve the selected view from the combox
            GcViewType viewType = static_cast<GcViewType>(static_cast<QComboBox*>(table->cellWidget(i,1))->currentData().toInt());

            switch (viewType) {
     
                case GcViewType::VIEW_EQUIPMENT: mainWindow->getCurrentView()->setSelected(true); break;
                default: qDebug() << "Unhandled view type in ImportChartDialog:" << static_cast<int>(viewType); return; break;
            }

            // the required view is now the current view after the switching above, so
            // add to the currently selected tab and select if only adding one chart
            mainWindow->getCurrentView()->importChart(list[i], (list.count()==1));
        }
    }
    accept();
}

void
ImportChartDialog::cancelClicked()
{
    accept();
}
