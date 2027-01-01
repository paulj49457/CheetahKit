/*
 * SPDX-FileCopyrightText: 2013 Mark Liversedge (liversedge@gmail.com)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "Context.h"
#include "Settings.h"
#include "Athlete.h"
#include "RideMetadata.h"

#include "RideMetric.h"

#include "SpecialFields.h"
#include "MainWindow.h" // for gcroot

#include <QXmlInputSource>
#include <QXmlSimpleReader>
#include <QMutex>


static QList<Context*> _contexts;

GlobalContext::GlobalContext()
{
    readConfig(0); // don't reread user metrics just yet
}

GlobalContext*
GlobalContext::context()
{
    // Meyer's singleton pattern
    static GlobalContext globalContext; // Guaranteed thread-safe initialization
    return &globalContext;
}

void
GlobalContext::notifyConfigChanged(qint32 state)
{
    QApplication::setOverrideCursor(Qt::WaitCursor);

    // read it in - global only
    readConfig(state);

    // tell global widgets, like the sidebar
    emit configChanged(state);

    // tell every valid context, for athlete specific widgets/charts
    foreach(Context *p, _contexts)
        if (Context::isValid(p))
            p->notifyConfigChanged(state);

    QApplication::restoreOverrideCursor();
}

void
GlobalContext::readConfig(qint32)
{
    if (rideMetadata) {
        delete rideMetadata;
    }

    // metric / non-metric
    QVariant unit = appsettings->value(NULL, CK_UNIT, CK_UNIT_METRIC);
    if (unit == 0) {
        // Default to system locale
        unit = QLocale::system().measurementSystem() == QLocale::MetricSystem ? CK_UNIT_METRIC : CK_UNIT_IMPERIAL;
        appsettings->setValue(CK_UNIT, unit);
    }
    useMetricUnits = (unit.toString() == CK_UNIT_METRIC);

    // redo
    rideMetadata = new RideMetadata(NULL);
    SpecialFields::getInstance().reloadFields();

    // watch config changes- we do it for ridemetadata since it cannot connect
    // whilst we are being instantiated- and it gets deleted on each
    // change to configuration- so needs to be redone every time we reset
    connect(this, SIGNAL(configChanged(qint32)), rideMetadata, SLOT(configChanged(qint32)));
}

bool Context::isValid(Context *p) { return p != NULL &&_contexts.contains(p); }

Context::Context(MainWindow *mainWindow): mainWindow(mainWindow)
{
    connect(this, SIGNAL(loadProgress(QString, double)), mainWindow, SLOT(loadProgress(QString, double)));

    _contexts.append(this);
}

Context::~Context()
{
    int i=_contexts.indexOf(this);
    if (i >= 0) _contexts.removeAt(i);
}


void
Context::notifyConfigChanged(qint32 state)
{
    QApplication::setOverrideCursor(Qt::WaitCursor);
    emit configChanged(state);
    QApplication::restoreOverrideCursor();
}

