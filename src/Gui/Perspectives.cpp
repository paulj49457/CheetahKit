/*
 * Copyright (c) 2025 Paul Johnson (paulj49457@gmail.com)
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
    mainWindow_->equipView()->chartsettings->adjustSize();
    mainWindow_->equipView()->chartsettings->show();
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