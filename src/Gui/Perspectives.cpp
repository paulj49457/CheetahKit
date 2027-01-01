/*
 * SPDX-FileCopyrightText: 2025 Paul Johnson (paulj49457@gmail.com)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "Perspectives.h"
#include "MainWindow.h"
#include "Colors.h"
#include "EquipmentView.h"
#include "EquipmentCalculator.h"


EquipmentPerspective::EquipmentPerspective(MainWindow *mainWindow, const QString& title)
    : Perspective(nullptr, mainWindow, title), mainWindow_(mainWindow)
{
    connect(GlobalContext::context(), &GlobalContext::eqRecalculationComplete, this, &EquipmentPerspective::eqRecalculationComplete);
}

QString
EquipmentPerspective::viewsInternalName() const
{
    return EquipmentView::internalName;

}

GcChartWindow* 
EquipmentPerspective::getNewGcWindow(GcWinID) const
{
    return GcWindowRegistry::newGcWindow(GcWinID::EquipmentOverview, mainWindow);
}

ViewParser*
EquipmentPerspective::getViewParser(bool useDefault) const
{
    return new EquipmentViewParser(mainWindow_, useDefault);
}

void
EquipmentPerspective::showControls()
{
    mainWindow_->getCurrentView()->chartsettings->adjustSize();
    mainWindow_->getCurrentView()->chartsettings->show();
}

void
EquipmentPerspective::configChanged(qint32 cfg)
{
    Perspective::configChanged(cfg);

    eqRecalculationComplete();
}

void
EquipmentPerspective::eqRecalculationComplete()
{
    if (charts.count() == 0) return;

    const QVector<AbstractEqItem*>& itemWarnings = EquipmentCalculator::getInstance().itemWarnings();

    for (int idx = 0; idx < charts.count(); ++idx) {

        bool chartWarningActive = false;

        for (const AbstractEqItem* eqItem : itemWarnings) {

            if (charts[idx]->title() == eqItem->xmlChartName_) {
                chartWarningActive = true;
                break; // out of this loop, job done
            }
        }
        chartbar->setWarning(idx, chartWarningActive);
    }
}