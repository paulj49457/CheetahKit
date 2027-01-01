/*
 * SPDX-FileCopyrightText: 2017 Mark Liversedge (liversedge@gmail.com)
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "Overview.h"
#include "ChartSpace.h"
#include "OverviewItems.h"
#include "AddTileWizard.h"
#include "Utils.h"
#include "AbstractView.h"
#include "MainWindow.h"

OverviewWindow::OverviewWindow(Context *context, MainWindow *mainWindow, OverviewScope scope, bool blank) :
    GcChartWindow(mainWindow), context(context), configured(false), blank(blank)
{
    setContentsMargins(0,0,0,0);
    setProperty("color", CKolor(COVERVIEWBACKGROUND));
    setShowTitle(false);

    // actions...
    QAction *addTile= new QAction(tr("Add Tile..."));
    addAction(addTile);

    QAction *settings= new QAction(tr("Settings..."));
    addAction(settings);

    // settings
    QWidget *controls=new QWidget(this);
    formlayout = new QFormLayout(controls);
    mincolsEdit= new QSpinBox(this);
    mincolsEdit->setMinimum(1);
    mincolsEdit->setMaximum(10);
    mincolsEdit->setValue(5);
    mincolsEdit->setButtonSymbols(QAbstractSpinBox::NoButtons);
    formlayout->addRow(new QLabel(tr("Minimum Columns")), mincolsEdit);

    setControls(controls);

    QHBoxLayout *main = new QHBoxLayout;
    main->setSpacing(0);
    main->setContentsMargins(0,0,0,0);

    space = new ChartSpace(context, mainWindow, scope, this);
    space->setMinimumColumns(minimumColumns());
    main->addWidget(space);

    // all the widgets
    setChartLayout(main);

    connect(this, SIGNAL(perspectiveChanged(Perspective*)), space, SLOT(refresh()));
    if (context != nullptr) connect(context, SIGNAL(refreshEnd()), space, SLOT(refresh()));

    // menu items
    connect(addTile, SIGNAL(triggered(bool)), this, SLOT(addTile()));
    connect(settings, SIGNAL(triggered(bool)), this, SLOT(settings()));
    connect(mincolsEdit, SIGNAL(valueChanged(int)), this, SLOT(setMinimumColumns(int)));
    connect(space, SIGNAL(itemConfigRequested(ChartSpaceItem*, QPoint)), this, SLOT(configItem(ChartSpaceItem*, QPoint)));
}

ChartSpaceItem*
OverviewWindow::addTile()
{
    ChartSpaceItem *added = NULL; // tell us what you added...

    AddTileWizard* p = getTileWizard(added);
    p->exec(); // no mem leak delete on close dialog

    // set ride / date range if we added one.....
    if (added) {

        // update after config changed
        tileAddedNotication(added);

        // update geometry
        space->updateGeometry();
        space->updateView();

    }
    return added;
}

void
OverviewWindow::settings()
{
    emit showControls();
}

QString
OverviewWindow::getConfiguration() const
{
    // return a JSON snippet to represent the entire config
    QString config;

    // setup
    config = "{\n  \"version\":\"2.0\",\n";
    config += "  \"widths\":[";

    // column widths
    bool first=true;
    foreach(int n, space->columnWidths()) {

        // last one doesn't have a comma
        if (!first) config += ",";
        else first=false;

        config += QString(" %1").arg(n);
    }
    config += " ],\n";

    config += "  \"CHARTS\":[\n";

    // do cards
    foreach(ChartSpaceItem *item, space->allItems()) {

        // basic stuff first - name, type etc
        config += "    { ";
        config += "\"type\":" + QString("%1").arg(static_cast<int>(item->type)) + ",";
        config += "\"span\":" + QString("%1").arg(item->span) + ",";
        config += "\"deep\":" + QString("%1").arg(item->deep) + ",";
        config += "\"column\":" + QString("%1").arg(item->column) + ",";
        config += "\"order\":" + QString("%1").arg(item->order) + ",";
        config += "\"color\":\"" + item->bgcolor + "\",";

        // now the actual card settings
        getTileConfig(item, config);

        config += "\"datafilter\":\"" + Utils::jsonprotect(item->datafilter) + "\",";
        config += "\"name\":\"" + item->name + "\"";

        config += " }";

        if (space->allItems().last() != item) config += ",";

        config += "\n";
    }

    config += "  ]\n}\n";

    return config;
}

void
OverviewWindow::getTileConfig(ChartSpaceItem*, QString&) const
{
}

void
OverviewWindow::setConfiguration(QString config)
{
    // XXX hack because we're not in the default layout and don't want to
    // XXX this is just to handle setup for the very first time its run !
    if (blank == true || configured == true) return;
    configured = true;

    // DEFAULT CONFIG (FOR NOW WHEN NOT IN THE DEFAULT LAYOUT)
    //
    // default column widths - max 10 columns;
    // note the sizing is such that each card is the equivalent of a full screen
    // so we can embed charts etc without compromising what they can display
    //
    // we drop back here is the config is an old and unsupported format from pre v3.5

defaultsetup:

    if (config == "") {

        // to make life simpler we place a .gchart export into the resources
        // this is so we can design them and export rather than doing anything
        // special with the contents.
        //
        // so we open the json doc and extract the config element
        //
        QString source = getChartSource();

        QFile file(source);
        if (file.open(QIODevice::ReadOnly)) {
            config = file.readAll();
            file.close();
        }

        QJsonDocument chart = QJsonDocument::fromJson(config.toUtf8());
        if (chart.isEmpty() || chart.isNull()) {

badconfig:
            fprintf(stderr, "bad config: %s\n", source.toStdString().c_str());
            return;
        }

        // root is "CHART"
        QJsonObject gchartroot = chart.object();
        if (!gchartroot.contains("CHART")) goto badconfig;
        QJsonObject ochart = gchartroot["CHART"].toObject();

        // CHART PROPERTIES
        if (!ochart.contains("PROPERTIES")) goto badconfig;
        QJsonObject properties = ochart["PROPERTIES"].toObject();

        // set from the config property
        if (!properties.contains("config")) goto badconfig;
        config = properties["config"].toString();
    }

    //
    // But by default we parse and apply (dropping back to default setup on error)
    //
    // parse
    QJsonDocument doc = QJsonDocument::fromJson(config.toUtf8());
    if (doc.isEmpty() || doc.isNull()) {
        config="";
        return;
    }

    // parsed so lets work through it and setup the overview
    QJsonObject root = doc.object();

    // check version
    QString version = root["version"].toString();
    if (version != "2.0") {
        config="";
        goto defaultsetup;
    }

    // does it contain widths (we added this later)
    if (root.contains("widths")) {

        QVector<int> widths;
        QJsonArray w = root["widths"].toArray();
        for(const QJsonValue &width : w) widths << width.toInt();
        space->setColumnWidths(widths);
    }

    // cards
    QJsonArray CHARTS = root["CHARTS"].toArray();
    for(const QJsonValue &val : CHARTS) {

        // convert so we can inspect
        QJsonObject obj = val.toObject();

        // get the basics
        QString name = obj["name"].toString();
        QString datafilter = Utils::jsonunprotect(obj["datafilter"].toString());
        int column = obj["column"].toInt();
        int order = obj["order"].toInt();
        int span = obj.contains("span") ? obj["span"].toInt() : 1;
        int deep = obj["deep"].toInt();
        int type = obj["type"].toInt();

        // lets create the cards
        ChartSpaceItem *add = setTileConfig(obj, type, name, datafilter, order, column, span, deep);

        // color is common- if we actuall added one...
        if (add) {
            if (obj.contains("color"))  add->bgcolor = obj["color"].toString();
            else add->bgcolor = StandardColor(CCARDBACKGROUND).name();
        }
    }

    // put in place
    space->updateGeometry();
}

ChartSpaceItem*
OverviewWindow::setTileConfig(const QJsonObject&, int, const QString&,
                               const QString&, int, int, int, int) const
{
    return nullptr;
}

//
// Config dialog that pops up when you click on the config button
//
OverviewConfigDialog::OverviewConfigDialog(ChartSpaceItem*item, QPoint pos) : QDialog(NULL), pos(pos), item(item)
{
    setWindowTitle(tr("Tile Settings"));

    setAttribute(Qt::WA_DeleteOnClose);
    setWindowFlags(windowFlags() | Qt::WindowCloseButtonHint);
    setModal(true);

    // get the factory and set what's this string according to type
    ChartSpaceItemRegistry &registry = ChartSpaceItemRegistry::instance();
    itemDetail = registry.detailForType(item->type);
    itemDetail.quick.replace(" ", "-"); // Blanks are replaced by - in Wiki URLs

    main = new QVBoxLayout(this);
    main->addWidget(item->config());
    item->config()->show();

    // buttons
    QHBoxLayout *buttons = new QHBoxLayout();
    remove = new QPushButton(tr("Remove"), this);
    ok = new QPushButton(tr("Close"), this);
    ok->setDefault(true);

    buttons->addWidget(remove);
    buttons->addStretch();
    buttons->addWidget(ok);

    main->addLayout(buttons);

    connect(ok, SIGNAL(clicked()), this, SLOT(close()));
    connect(remove, SIGNAL(clicked()), this, SLOT(removeItem()));

}

void
OverviewConfigDialog::showEvent(QShowEvent*)
{
    QSize gcWindowSize = item->parent->mainWindow->size();
    QPoint gcWindowPosn = item->parent->mainWindow->pos();

    int xLimit = gcWindowPosn.x() + gcWindowSize.width() - geometry().width() -10;
    int yLimit = gcWindowPosn.y() + gcWindowSize.height() - geometry().height() -10;

    int xDialog = (pos.x() > xLimit) ? xLimit : pos.x();
    int yDialog = (pos.y() > yLimit) ? yLimit : pos.y();

    move(xDialog, yDialog);
}

OverviewConfigDialog::~OverviewConfigDialog()
{
    if (item) {

        main->removeWidget(item->config());
        item->config()->setParent(NULL);
        item->config()->hide();
    }
}

void
OverviewConfigDialog::close()
{
    // remove item from the dialog layout - unless we just deleted it !
    if (item) {

        main->removeWidget(item->config());
        item->config()->setParent(NULL);
        item->config()->hide();

        // tell item its config changed
        item->configChanged(0);

        // update geometry to show hide elements
        item->itemGeometryChanged();

        // update after config changed
        updateItemNotification();

        item=NULL;
    }

    accept();
}

void
OverviewConfigDialog::removeItem()
{
    hide(); // don't show the ugliness

    // remove config from our layout as about to be deleted
    main->takeAt(0);

    // remove from the space
    ChartSpace *space = item->parent;
    space->removeItem(item);

    // update geometry
    space->updateGeometry();
    space->updateView();

    item=NULL;

    // and we're done
    close();
}

void
OverviewConfigDialog::exportUserChart()
{

}
