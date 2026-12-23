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
#include "HelpWhatsThis.h"

// DIALOGS / DOWNLOADS / UPLOADS
#include "AboutDialog.h"
#include "ConfigDialog.h"

// GUI Widgets
#include "GcToolBar.h"
#include "HelpWindow.h"
#include "Perspective.h"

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
    pactive = init = false;

    // create a splash to keep user informed on first load
    // first one in middle of display, not middle of window
    splash = new SplashScreen();

#if defined(_MSC_VER) && defined(_WIN64)
    // set dbg/stacktrace directory for Windows to the athlete directory
    setCrashFilePath(home.canonicalPath().toStdString());

#endif

    connect(GlobalContext::context(), SIGNAL(allAthletesLoaded()), this, SLOT(allAthletesLoaded()));

    EquipmentCalculator::getInstance().initialise(this);

    QString titleNames(home.absolutePath() + " [ ");
    QStringList athleteFolders = home.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    numAthletesToLoad = athleteFolders.size();

    for (const QString& name : athleteFolders) {

        SKIP_QTWE_CACHE  // skip Folder Names created by QTWebEngine on Windows

        // ignore dot folders
        if (name.startsWith(".")) continue;

        titleNames += name + " ";

        Context* context = new Context(this);
        AthContexts_.push_back(context);
        connect(context, SIGNAL(loadCompleted(QString,Context*)), this, SLOT(loadCompleted(QString, Context*)));

        // open the athlete
        context->athlete = new Athlete(context, home.absolutePath() + "/" + name);
    }

    if (AthContexts_.empty()) {
        // tell user why we aborted !
        QMessageBox::critical(NULL, "Exiting", QString("Cannot find any Athlete directories!"));
        exit(0);
    }

    setWindowIcon(QIcon(":images/gc.png"));
    setWindowTitle(titleNames + " ]");
    setContentsMargins(0,0,0,0);
    setAcceptDrops(true);

    //Library::initialise(QDir(gcroot));

#ifndef Q_OS_MACOS
    fullScreen = new QTFullScreen(this);
#endif

    /*----------------------------------------------------------------------
     *  GUI setup
     *--------------------------------------------------------------------*/
    splash->showMessage(tr("Setting up GUI..."));

    if (appsettings->contains(GC_SETTINGS_MAIN_GEOM)) {
         restoreGeometry(appsettings->value(this, GC_SETTINGS_MAIN_GEOM).toByteArray());
         restoreState(appsettings->value(this, GC_SETTINGS_MAIN_STATE).toByteArray());
    } else {

         AppearanceSettings defaults = GSettings::defaultAppearanceSettings();

         // center on the available screen (minus toolbar/sidebar)
         move(defaults.windowsize.x(), defaults.windowsize.y());
         resize(defaults.windowsize.width(), defaults.windowsize.height());

     }

    /*----------------------------------------------------------------------
     *  Toolbar
     *--------------------------------------------------------------------*/
    splash->showMessage(tr("Setting up GUI: Toolbar..."));

    QStyle *toolStyle = QStyleFactory::create("fusion");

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
     * Equipment Widget
     *--------------------------------------------------------------------*/
    splash->showMessage(tr("Setting up GUI: Central Widget..."));

    QStackedWidget* equipControls = new QStackedWidget(this);
    equipmentView = new EquipmentView(this, equipControls);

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
    QString menuColorString = GColor(CTOOLBAR).name();
    QString spaceStyle = QString("QLabel { border: none; background-color: %1; height: %2; }"
                                ).arg(menuColorString).arg(20*dpiXFactor);
    space->setStyleSheet(spaceStyle);

    tablayout->addWidget(space);
    tablayout->addWidget(equipmentView);

    setCentralWidget(central);

    /*----------------------------------------------------------------------
     * Application Menus
     *--------------------------------------------------------------------*/
    splash->showMessage(tr("Setting up GUI: Menus..."));

#ifdef WIN32
    menuBar()->setStyleSheet(QString("QMenuBar { color: black; background: %1; }"
                             "QMenuBar::item { color: black; background: %1; }").arg(menuColorString));
    menuBar()->setContentsMargins(0,0,0,0);
#endif

    //
    // FILE MENU
    //

    QMenu *fileMenu = menuBar()->addMenu(tr("&File"));

    auto *writeXMLAct = fileMenu->addAction(tr("Write Eq File"));
    connect(writeXMLAct, &QAction::triggered, this, &MainWindow::writeEquipmentFile);

    auto *settingsAct = fileMenu->addAction(tr("Settings..."));
    connect(settingsAct, &QAction::triggered, this, &MainWindow::settings);

    HelpWhatsThis *fileMenuHelp = new HelpWhatsThis(fileMenu);
    fileMenu->setWhatsThis(fileMenuHelp->getWhatsThisText(HelpWhatsThis::MenuBar_Athlete));

    //
    // ACTIVITIES MENU
    //

    QMenu *activitiesMenu = menuBar()->addMenu(tr("&Activities"));

    auto *resyncAct = activitiesMenu->addAction(tr("Resync with DB"));
    connect(resyncAct, &QAction::triggered, this, &MainWindow::resyncWithDB);

    auto *recalcAct = activitiesMenu->addAction(tr("Re Calculate Tiles"));
    connect(recalcAct, &QAction::triggered, this, &MainWindow::reCalculateTiles);

    HelpWhatsThis *activitiesMenuHelp = new HelpWhatsThis(activitiesMenu);
    activitiesMenu->setWhatsThis(activitiesMenuHelp->getWhatsThisText(HelpWhatsThis::MenuBar_Share));

    //
    // CHARTS MENU
    //

    QMenu *chartsMenu = menuBar()->addMenu(tr("&Charts"));

    subChartMenu = chartsMenu->addMenu(tr("Add Chart"));
    chartsMenu->addAction(tr("Import Chart..."), this, SLOT(importChart()));

    connect(subChartMenu, SIGNAL(aboutToShow()), this, SLOT(setSubChartMenu()));
    connect(subChartMenu, SIGNAL(triggered(QAction*)), this, SLOT(addChart(QAction*)));

    HelpWhatsThis *chartsMenuHelp = new HelpWhatsThis(chartsMenu);
    chartsMenu->setWhatsThis(chartsMenuHelp->getWhatsThisText(HelpWhatsThis::MenuBar_View));

    //
    // VIEW MENU
    //

    QMenu *viewMenu = menuBar()->addMenu(tr("&View"));

#ifndef Q_OS_MACOS
    viewMenu->addAction(tr("Toggle Full Screen"), QKeySequence("F11"), this, SLOT(toggleFullScreen()));
#endif

    HelpWhatsThis *viewMenuHelp = new HelpWhatsThis(viewMenu);
    viewMenu->setWhatsThis(viewMenuHelp->getWhatsThisText(HelpWhatsThis::MenuBar_View));

    //
    // HELP MENU
    //

    QMenu *helpMenu = menuBar()->addMenu(tr("&Help"));
    helpMenu->addAction(tr("&Help Overview"), this, SLOT(helpWindow()));
    helpMenu->addAction(tr("&User Guide"), this, SLOT(helpView()));
   // helpMenu->addAction(tr("&Log a bug or feature request"), this, SLOT(logBug()));
   // helpMenu->addAction(tr("&Discussion and Support Forum"), this, SLOT(support()));
    helpMenu->addSeparator();
    helpMenu->addAction(tr("&About Cheetah Kit"), this, SLOT(aboutDialog()));

    HelpWhatsThis *helpMenuHelp = new HelpWhatsThis(helpMenu);
    helpMenu->setWhatsThis(helpMenuHelp->getWhatsThisText(HelpWhatsThis::MenuBar_Help));

    /*----------------------------------------------------------------------
     * Lets finish setup
     *--------------------------------------------------------------------*/

    // switch to the startup view, default is analysis.
    selectEquipment();

    installEventFilter(this);

    // catch global config changes
    connect(GlobalContext::context(), SIGNAL(configChanged(qint32)), this, SLOT(configChanged(qint32)));
    configChanged(CONFIG_APPEARANCE);

    init = true;

    // get rid of splash when currentTab is shown
    delete splash;
    splash = nullptr;

}


/*----------------------------------------------------------------------
 * GUI
 *--------------------------------------------------------------------*/

void
MainWindow::resyncWithDB()
{
    qDebug() << "MainWindow::resyncWithDB";
}

void
MainWindow::reCalculateTiles()
{
    qDebug() << "MainWindow::reCalculateTiles";

    // force equipment recalculation as no suitable signal available.
    GlobalContext::context()->requestEqRecalculation("startup complete");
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
MainWindow::enterWhatsThisMode()
{
    QWhatsThis::enterWhatsThisMode();
}

void
MainWindow::setSubChartMenu()
{
    setChartMenu(subChartMenu);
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
MainWindow::addChart(QAction*action)
{
    // & removed to avoid issues with kde AutoCheckAccelerators
    QString actionText = QString(action->text()).replace("&", "");
    GcWinID id = GcWindowTypes::None;
    for (int i=0; GcWindows[i].relevance != GcViewType::NO_VIEW_SET; i++) {
        if (GcWindows[i].name == actionText) {
            id = GcWindows[i].id;
            break;
        }
    }
    if (id != GcWindowTypes::None) equipmentView->addChart(id);
}

void
MainWindow::importChart()
{
    QString fileName = QFileDialog::getOpenFileName(this, tr("Select equipment chart file to import"), "", tr("GoldenCheetah Chart Files (*.gchart)"));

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
    //appsettings->setValue(GC_SETTINGS_MAIN_GEOM, saveGeometry());
    //appsettings->setValue(GC_SETTINGS_MAIN_STATE, saveState());

}

void
MainWindow::moveEvent(QMoveEvent*)
{
    appsettings->setValue(GC_SETTINGS_MAIN_GEOM, saveGeometry());
}

void
MainWindow::closeEvent(QCloseEvent* event)
{
    QGuiApplication::setOverrideCursor(Qt::WaitCursor);

    // main window is shutting down so prevent unnecessary equipment calculations
    EquipmentCalculator::getInstance().disableCalculations(true);

    appsettings->setValue(GC_SETTINGS_MAIN_GEOM, saveGeometry());
    appsettings->setValue(GC_SETTINGS_MAIN_STATE, saveState());
    QGuiApplication::restoreOverrideCursor();
}

MainWindow::~MainWindow()
{
    // aside from the tabs, we may need to clean
    // up any dangling widgets created in MainWindow::MainWindow (?)
    if (configdialog_ptr) configdialog_ptr->close();

    // this is last place to write the equipment cache xml data before the closure
    // of the QT windows causes tiles within the charts to be deleted, resulting in
    // their associated equipment cache items also being deleted.
    EquipmentCache::getInstance().writeXml();
}

void
MainWindow::helpWindow()
{
    HelpWindow* help = new HelpWindow(AthContexts_.first());
    help->show();
}

void
MainWindow::helpView()
{
    QDesktopServices::openUrl(QUrl("https://github.com/paulj49457/GoldenCheetah/wiki/Equipment-Management-Feature"));
}

void
MainWindow::logBug()
{
    QDesktopServices::openUrl(QUrl("https://github.com/GoldenCheetah/GoldenCheetah/issues"));
}

void
MainWindow::support()
{
    QDesktopServices::openUrl(QUrl("https://groups.google.com/forum/#!forum/golden-cheetah-users"));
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

void
MainWindow::selectEquipment()
{
    equipmentView->setSelected(true); // Ensure selected tab is visible.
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

void
MainWindow::loadCompleted(QString name, Context *context)
{
    static int athletesloaded = 0;
    athletesloaded++;

    qDebug() << "MainWindow::loadCompleted" << name << athletesloaded << numAthletesToLoad;

    if (athletesloaded == numAthletesToLoad) {
        // tell everyone
        GlobalContext::context()->notifyAllAthletesLoaded();
    }
}

void
MainWindow::allAthletesLoaded()
{
    // All athletes are loaded!
qDebug() << "MainWindow::allAthletesLoaded" << numAthletesToLoad;

    // force equipment recalculation as no suitable signal available.
    GlobalContext::context()->requestEqRecalculation("startup complete");
}

/*----------------------------------------------------------------------
 * Notifiers - application level events
 *--------------------------------------------------------------------*/

void
MainWindow::configChanged(qint32)
{
    // Windows and Linux menu bar should match chrome
    QColor textCol(Qt::black);
    if (GCColor::luminance(GColor(CTOOLBAR)) < 127)  textCol = QColor(Qt::white);
    QString menuColorString = GColor(CTOOLBAR).name();
    menuBar()->setStyleSheet(QString("QMenuBar { color: %1; background: %2; }"
                             "QMenuBar::item { color: %1; background: %2; }")
                             .arg(textCol.name()).arg(menuColorString));

    space->setStyleSheet(QString("QLabel { border: none; background-color: %1; height: %2; }")
                            .arg(menuColorString).arg(20*dpiXFactor));

    // perspective selector mimics sidebar colors
    QColor selected;
    if (GCColor::invertColor(GColor(CTOOLBAR)) == Qt::white) selected = QColor(Qt::lightGray);
    else selected = QColor(Qt::darkGray);

    QString buttonstyle = QString("QPushButton { border: none; border-radius: %2px; background-color: %1; "
                                                "padding-left: 0px; padding-right: 0px; "
                                                "padding-top:  0px; padding-bottom: 0px; }"
                                  "QPushButton:hover { background-color: %3; }"
                                  "QPushButton:hover:pressed { background-color: %3; }"
                                ).arg(GColor(CTOOLBAR).name()).arg(3 * dpiXFactor).arg(GColor(CHOVER).name());

    // on select
    QColor bg_select = GCColor::selectedColor(GColor(CTOOLBAR));
    QColor fg_select = GCColor::invertColor(bg_select);

    QPalette pal = QApplication::palette();
    pal.setColor(QPalette::ToolTipBase, GColor(CPLOTBACKGROUND));
    pal.setColor(QPalette::ToolTipText, GCColor::invertColor(GColor(CPLOTBACKGROUND)));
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

void MainWindow::onEditMenuAboutToShow()
{
    // On MacOS the clear here is dangerous because it's a system menu so we can't do this via aboutToShow.
    editMenu->clear();
    if (toolMapper != nullptr) {
      toolMapper.reset();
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
     
                case GcViewType::VIEW_EQUIPMENT: mainWindow->selectEquipment(); break;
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
