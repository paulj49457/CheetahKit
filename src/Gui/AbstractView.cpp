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

#include "AbstractView.h"
#include "Context.h"
#include "Athlete.h"
#include "rideCache.h"
#include "RideItem.h"
#include "BlankState.h"
#include "Perspective.h"
#include "GcWindowRegistry.h"
#include "MainWindow.h"
#include "Settings.h"
#include "Utils.h"

const int SIDEBAR_DEFAULT_WIDTH=200;

// Use for Global views
AbstractView::AbstractView(MainWindow *mainWindow, const QString& viewsInternalName, const QString& heading) :
    QWidget(mainWindow), context(nullptr), mainWindow(mainWindow), _internalViewName(viewsInternalName)
{
    viewCfgPath = QDir(gcroot).canonicalPath();

    initialise(heading);

    connect(GlobalContext::context(),SIGNAL(configChanged(qint32)), this, SLOT(configChanged(qint32)));
}

// Used for Context/Athlete based views
AbstractView::AbstractView(Context *context, const QString& viewsInternalName, const QString& heading) :
    QWidget(context->mainWindow), context(context), mainWindow(context->mainWindow), _internalViewName(viewsInternalName)
{
    viewCfgPath = context->athlete->home->config().canonicalPath();

    initialise(heading);

    connect(context,SIGNAL(configChanged(qint32)), this, SLOT(configChanged(qint32)));
}

void
AbstractView::initialise(const QString&)
{
    _tiled = false;
    _selected = false;
    active = false;
    perspectiveactive = false;
    stack = NULL;
    perspective_ = NULL;
    blank_ = NULL;
    loaded = false;

    defaultAppearance= GSettings::defaultAppearanceSettings();

    // setup the basic widget
    QVBoxLayout *layout = new QVBoxLayout(this);
    setContentsMargins(0,0,0,0);
    layout->setContentsMargins(0,0,0,0);
    layout->setSpacing(0);

    stack = new QStackedWidget(this);
    stack->setContentsMargins(0,0,0,0);
    stack->setFrameStyle(QFrame::Plain | QFrame::NoFrame);
    stack->setMinimumWidth(500*dpiXFactor);
    stack->setMinimumHeight(500*dpiYFactor);

    layout->addWidget(stack);
}

AbstractView::~AbstractView()
{
    saveState(); // writes xxx-perspectives.xml

    foreach(Perspective *p, perspectives_) delete p;
    perspectives_.clear();
}

// generally this gets overriden by the view
void
AbstractView::setRide(RideItem*ride)
{
}

void
AbstractView::resizeEvent(QResizeEvent *)
{
}

void
AbstractView::notifyViewStateRestored()
{
}

void
AbstractView::notifyViewPerspectiveAdded(Perspective* page)
{
    page->styleChanged(0);
}

void
AbstractView::setSidebar(QWidget *)
{
}

QString
AbstractView::ourStyleSheet()
{
    return QString::fromUtf8("QScrollBar { background-color: %1; border: 0px; }"
           "QTabWidget { background: %1; }"
           "QTabWidget::pane { border: 1px solid %2; } "
           "QTextEdit { background: %1; color: %7; }"
           "QTextEdit#metadata { background: %3; }"
           "QTreeView { background: %1; }"
           "QScrollBar:vertical {"
           "    border: 0px solid darkGray; "
           "    background:%1;"
           "    width: %4px;    "
           "    margin: 0px 0px 0px 0px;"
           "}"
           "QScrollBar::handle:vertical:hover {"
           "    background: lightGray; "
           ""
           "}"
           "QScrollBar::handle:vertical:pressed {"
           "    background: %6; "
           ""
           "}"
           "QScrollBar::handle:vertical {"
           "    background: darkGray; "
           "    border-radius: %5px; "
           "    min-height: %4px;"
           ""
           "}"
           "QScrollBar::sub-page:vertical { background: %1; }"
           "QScrollBar::add-page:vertical { background: %1; }"
           "QScrollBar::add-line:vertical {"
           "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
           "    stop: 0  rgb(32, 47, 130), stop: 0.5 rgb(32, 47, 130),  stop:1 rgb(32, 47, 130));"
           "    height: px;"
           "    subcontrol-position: bottom;"
           "    subcontrol-origin: margin;"
           "}"
           "QScrollBar::sub-line:vertical {"
           "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
           "    stop: 0  rgb(32, 47, 130), stop: 0.5 rgb(32, 47, 130),  stop:1 rgb(32, 47, 130));"
           "    height: 0px;"
           "    subcontrol-position: top;"
           "    subcontrol-origin: margin;"
           "}"
           "QScrollBar:horizontal {"
           "    border: 0px solid darkGray; "
           "    background-color:%1;"
           "    height: %4px;    "
           "    margin: 1px 1px 1px 1px;"
           "}"
           "QScrollBar::handle:horizontal {"
           "    background: darkGray; "
           "    min-width: 0px;"
           ""
           "}"
           "QScrollBar::sub-page:horizontal { background: %1; }"
           "QScrollBar::add-page:horizontal { background: %1; }"
           "QScrollBar::add-line:horizontal {"
           "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
           "    stop: 0  rgb(32, 47, 130), stop: 0.5 rgb(32, 47, 130),  stop:1 rgb(32, 47, 130));"
           "    width: 0px;"
           "    subcontrol-position: bottom;"
           "    subcontrol-origin: margin;"
           "}"
           "QScrollBar::sub-line:horizontal {"
           "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
           "    stop: 0  rgb(32, 47, 130), stop: 0.5 rgb(32, 47, 130),  stop:1 rgb(32, 47, 130));"
           "    width: 0px;"
           "    subcontrol-position: top;"
           "    subcontrol-origin: margin;"
           "}"
           "QTableWidget::item:hover { color: black; background: lightGray; }"
           "QTreeView::item:hover { color: black; background: lightGray; }"
           "").arg(GColor(CPLOTBACKGROUND).name())
            .arg(GColor(CPLOTGRID).name())
            .arg(GCColor::alternateColor(GColor(CPLOTBACKGROUND)).name())
            .arg(8 * dpiXFactor) // width
            .arg(4 * dpiXFactor) // border radius
            .arg(GColor(CPLOTMARKER).name())
            .arg(GCColor::invertColor(GColor(CPLOTBACKGROUND)).name())
            ;
}

void
AbstractView::configChanged(qint32)
{
}

void
AbstractView::saveState()
{
    // if its not loaded, don't save a blank file !
    if (!loaded) return;

    // run through each perspective and save its charts

    // we do not save all the other Qt properties since
    // we're not interested in them
    // NOTE: currently we support QString, int, double and bool types - beware custom types!!
    QString filename = viewCfgPath + "/" + _internalViewName + "-perspectives.xml";

    QFile file(filename);
    if (!file.open(QFile::WriteOnly)) {
        QMessageBox msgBox;
        msgBox.setIcon(QMessageBox::Critical);
        msgBox.setText(tr("Problem Saving User GUI configuration"));
        msgBox.setInformativeText(tr("File: %1 cannot be opened for 'Writing'. Please check file properties.").arg(filename));
        msgBox.exec();
        return;
    };
    file.resize(0);
    QTextStream out(&file);

    // is just a collection of layout (aka old HomeWindow name-layout.xml)
    out<<"<layouts>\n";

    // so lets run through the perspectives
    foreach(Perspective *page, perspectives_) {

        // write to output stream
        page->toXml(out);
    }
    out<<"</layouts>\n";
    file.close();
}

void
AbstractView::restoreState(bool useDefault)
{
    // restore window state

    QString content = "";
    QList<Perspective*>restored;

    QFile file(viewCfgPath + "/" + _internalViewName + "-perspectives.xml");
    if (file.open(QIODevice::ReadOnly)) {
        content = file.readAll();
        file.close();
    }

    if (content != "") {

        // whilst this happens don't show user
        setUpdatesEnabled(false);

        // setup the handler
        QXmlInputSource source;
        source.setData(content);
        QXmlSimpleReader xmlReader;
        ViewParser* handler = getViewParser(useDefault);
        xmlReader.setContentHandler(handler);
        xmlReader.setErrorHandler(handler);

        // parse and instantiate the charts
        xmlReader.parse(source);
        restored += handler->perspectives;
        delete handler;

        setUpdatesEnabled(true);
    }

    if (restored.count() == 0) {
        // MUST have at least one perspective
        restored << getViewsPerspective("empty");
    }

    // initialise them
    foreach(Perspective *page, restored) appendPerspective(page);

    // default to first one
    perspective_ = perspectives_[0];

    notifyViewStateRestored();
}

void
AbstractView::appendPerspective(Perspective *page)
{
    perspectives_ << page;
    pstack->addWidget(page);
    cstack->addWidget(page->controls());
    page->configChanged(0); // set colors correctly- will have missed from startup
}

bool
AbstractView::importPerspective(const QString& filename)
{
    ViewParser* viewParser = getViewParser(false);
    Perspective *newone = Perspective::fromFile(viewParser, filename, viewType());
    delete viewParser;

    if (newone) {
        appendPerspective(newone);
        return true;
    }
    return false;
}

void
AbstractView::exportPerspective(Perspective *p, QString filename)
{
    // write to file
    p->toFile(filename);
}

Perspective *
AbstractView::addPerspective(const QString& name)
{
    Perspective *page = getViewsPerspective(name);

    notifyViewPerspectiveAdded(page);

    // append
    appendPerspective(page);
    return page;
}

void
AbstractView::removePerspective(Perspective *p)
{
    if (perspectives_.count() == 1) return; // not allowed to have zero perspectives mate

    int index = perspectives_.indexOf(p);

    if (index < 0) return; // doesn't even exist

    if (p == perspective_) { // need to switch before we zap it!
        Perspective *original = perspective_;

        // switch one after this one (if it exists)
        if (index < (perspectives_.count()-1)) perspective_ = perspectives_[index + 1];
        else if (index > 0) perspective_ = perspectives_[index -1];
        else return; // no no no ???

        // switch to another
        if (original != perspective_)  perspectiveSelected(perspectives_.indexOf(perspective_));

    }

    // we can now remove from view
    pstack->removeWidget(p);
    cstack->removeWidget(p->controls());

    // and model
    perspectives_.removeAt(index);
    delete p;
}

void
AbstractView::swapPerspective(int from, int to) // is actually swapping as only move 1 position at a time
{
    if (from == to) return; // nowt to do in this case.

    // make from always < to
    if (from > to) {
        int hold=from;
        from = to;
        to = hold;
    }

    // is from selected?
    if (perspectives_[from] == perspective_) {
        // remove and re-add to
        QWidget *w = cstack->widget(to);
        cstack->removeWidget(w);
        cstack->insertWidget(from, w);
        w = pstack->widget(to);
        pstack->removeWidget(w);
        pstack->insertWidget(from, w);
    } else {
        // remove and re-add from
        QWidget *w = cstack->widget(from);
        cstack->removeWidget(w);
        cstack->insertWidget(to, w);
        w = pstack->widget(from);
        pstack->removeWidget(w);
        pstack->insertWidget(to, w);
    }
    Perspective *hold = perspectives_[from];
    perspectives_[from] = perspectives_[to];
    perspectives_[to] = hold;
}

void
AbstractView::setPages(QStackedWidget *pages)
{
    pstack = pages;

}

void 
AbstractView::dragEvent(bool x)
{
}

void
AbstractView::setBlank(BlankStatePage *blank)
{
    blank_ = blank;
    blank->hide();
    stack->insertWidget(1, blank); // blank state always at index 1

    // and when stuff happens lets check
    connect(blank, SIGNAL(closeClicked()), this, SLOT(checkBlank()));
    if (context != nullptr) {
        connect(context, SIGNAL(rideAdded(RideItem*)), this, SLOT(checkBlank()));
        connect(context, SIGNAL(rideDeleted(RideItem*)), this, SLOT(checkBlank()));
        connect(context, SIGNAL(configChanged(qint32)), this, SLOT(checkBlank()));
    }
}


void
AbstractView::sidebarChanged()
{
 
}

void
AbstractView::setPerspectives(QComboBox *perspectiveSelector, bool selectChart)
{
    perspectiveactive=true;

    // lazy load of charts- only do it when this view is selected
    if (!loaded)  restoreState(false);

    perspectiveSelector->clear();
    foreach(Perspective *page, perspectives_) {
        perspectiveSelector->addItem(page->title_);
    }
    perspectiveSelector->addItem(tr("Add New Perspective..."));
    perspectiveSelector->addItem(tr("Manage Perspectives..."));
    perspectiveSelector->insertSeparator(perspectives_.count());
    perspectiveactive=false;

    // if we only just loaded the charts and views, we need to select
    // one to get the ride item and date range selected
    if (!loaded || selectChart) {
        loaded = true;

        // generally we just go to the first perspective, but we allow
        // the views to override the default perspective (if required)
        perspectiveSelected(getViewSpecificPerspective());

        // due to visibility optimisation we need to force the first tab to be selected in tab mode
        if (perspective_->currentStyle == 0 && perspective_->charts.count()) perspective_->tabSelected(0);
    }
}


void
AbstractView::perspectiveSelected(int index)
{
    if (perspectiveactive || index <0) return;

    // switch the stack to show the one selected
    // and set the date / ride property to help
    // it catch up with what it missed whilst we
    // were looking at another perspective
    if (index < perspectives_.count()) {

        setUpdatesEnabled(false);

        perspective_ = perspectives_[index];

        // switch to this perspective's charts and controls
        pstack->setCurrentIndex(index);
        cstack->setCurrentIndex(index);
        pstack->show();
        cstack->show();

        // set tiled status for this view so MainWindow::toggleStyle works appropriately
        _tiled = perspective_->currentStyle == 2 ? true : false;

        setUpdatesEnabled(true);
    }
}


void
AbstractView::tileModeChanged()
{

}

void
AbstractView::selectionChanged()
{
    // we got selected..
    if (isSelected()) {

        // or do we need to show blankness?
        if (isBlank() && blank_ && perspective_ && blank_->canShow()) {

            blank()->show();

            stack->setCurrentIndex(1);

        } else if (blank_ && perspective_) {

            blank()->hide();

            emit onSelectionChanged(); // give view a chance to prepare
            page()->selected(); // select the view

            stack->setCurrentIndex(0);
        }
    } else {

        emit onSelectionChanged(); // give view a chance to clear

    }
}

void
AbstractView::resetLayout( QComboBox *perspectiveSelector)
{
}

void
AbstractView::addChart(GcWinID id)
{
    if (perspective_) perspective_->appendChart(id);
}

void
AbstractView::checkBlank()
{
    if (loaded) selectionChanged(); // run through the code again
}

void
AbstractView::onIdle()
{
}

void
AbstractView::onActive()
{
}

//
// view layout parser - reads in athletehome/xxx-layout.xml
//
bool ViewParser::startDocument()
{
    page = NULL;
    chart = NULL;
    return true;
}

bool ViewParser::endElement( const QString&, const QString&, const QString &qName )
{
    if (qName == "chart" && chart && page) { // add chart to homewindow
        page->addChart(chart);
    }

    if (qName == "layout" && page) {

        // one we just did needs resolving translate the charts and add to the perspective

        // are we english language?
        QVariant lang = appsettings->value(NULL, GC_LANG, QLocale::system().name());
        bool english = lang.toString().startsWith("en") ? true : false;

        // translate the metrics, but only if the built-in "default.XML"s are read (and only for LTM charts)
        // and only if the language is not English (i.e. translation is required).

        if (useDefault && !english) {

            // translate the titles
            Perspective::translateChartTitles(page->charts);
        }

        page->styleChanged(style);
    }
    return true;
}

bool ViewParser::startElement( const QString&, const QString&, const QString &name, const QXmlAttributes &attrs )
{
    if (name == "layout") {

        QString name="General";
        GcViewType typetouse=GcViewType::NO_VIEW_SET;
        int trainswitch=0;
        QString expression;
        for(int i=0; i<attrs.count(); i++) {
            if (attrs.qName(i) == "style") {
                style = Utils::unprotect(attrs.value(i)).toInt();
            }
            if (attrs.qName(i) == "name") {
                name =  Utils::unprotect(attrs.value(i));
            }
            if (attrs.qName(i) == "expression") {
                expression = Utils::unprotect(attrs.value(i));
            }
            if (attrs.qName(i) == "type") {
                typetouse = static_cast<GcViewType>(Utils::unprotect(attrs.value(i)).toInt());
            }
            if (attrs.qName(i) == "trainswitch") {
                trainswitch = attrs.value(i).toInt();
            }
        }

        // we need a new perspective for this view type
        page = getViewParsersPerspective(name);
        page->setExpression(expression);
        page->setTrainSwitch(trainswitch);
        perspectives.append(page);
    }
    else if (name == "chart") {

        QString name="", title="", typeStr="";
        GcWinID type;

        // get attributes
        for(int i=0; i<attrs.count(); i++) {
            if (attrs.qName(i) == "name") name = Utils::unprotect(attrs.value(i));
            if (attrs.qName(i) == "title") title = Utils::unprotect(attrs.value(i));
            if (attrs.qName(i) == "id")  typeStr = Utils::unprotect(attrs.value(i));
        }

        // new chart
        type = static_cast<GcWinID>(typeStr.toInt());
        chart = GcWindowRegistry::newGcWindow(type, mainWindow);
        if (chart != NULL) {
            chart->setProperty("title", QVariant(title));
        }
    }
    else if (name == "property") {

        QString name, type, value;

        // get attributes
        for(int i=0; i<attrs.count(); i++) {
            if (attrs.qName(i) == "name") name = Utils::unprotect(attrs.value(i));
            if (attrs.qName(i) == "value") value = Utils::unprotect(attrs.value(i));
            if (attrs.qName(i) == "type")  type = Utils::unprotect(attrs.value(i));
        }

        // set the chart property
        if (type == "int" && chart) chart->setProperty(name.toLatin1(), QVariant(value.toInt()));
        if (type == "double" && chart) chart->setProperty(name.toLatin1(), QVariant(value.toDouble()));

        // deprecate dateRange asa chart property THAT IS DSAVED IN STATE
        if (type == "QString" && name != "dateRange" && chart) chart->setProperty(name.toLatin1(), QVariant(QString(value)));
        if (type == "QDate" && chart) chart->setProperty(name.toLatin1(), QVariant(QDate::fromString(value)));
        if (type == "QTime" && chart) chart->setProperty(name.toLatin1(), QVariant(QTime::fromString(value, "hh:mm:ss")));
        if (type == "bool" && chart) chart->setProperty(name.toLatin1(), QVariant(value.toInt() ? true : false));
    }

    return true;
}

bool ViewParser::characters( const QString&)
{
    return true;
}


bool ViewParser::endDocument()
{
    return true;
}
