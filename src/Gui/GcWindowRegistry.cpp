/*
 * Copyright (c) 2010 Mark Liversedge (liversedge@gmail.com)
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

#include "CheetahKit.h"
#include "GcWindowRegistry.h"
#include "Athlete.h"

#ifdef GC_HAVE_OVERVIEW
#include "OverviewWindows.h"
#endif


// GcWindows initialization is done in initialize method to enable translations
GcWindowRegistry* GcWindows;

void
GcWindowRegistry::initialize()
{
  static GcWindowRegistry GcWindowsInit[] = {
    // name                     GcWinID
    { GcViewType::VIEW_EQUIPMENT, tr("Equipment Overview"),GcWindowTypes::EquipmentOverview },
    { GcViewType::NO_VIEW_SET, "", GcWindowTypes::None }};

  // initialize the global registry
  GcWindows = GcWindowsInit;
}

QStringList
GcWindowRegistry::windowsForType(GcViewType type)
{
    QStringList returning;

    for(int i=0; GcWindows[i].relevance != GcViewType::NO_VIEW_SET; i++) {
        if (GcWindows[i].relevance & type)
            returning << GcWindows[i].name;
    }
    return returning;
}

QString
GcWindowRegistry::title(GcWinID id)
{
    for(int i=0; GcWindows[i].relevance != GcViewType::NO_VIEW_SET; i++) {
        if (GcWindows[i].id == id)
            return GcWindows[i].name;
    }
    return QString("unknown");
}

QList<GcWinID>
GcWindowRegistry::idsForType(GcViewType type)
{
    QList<GcWinID> returning;

    for(int i=0; GcWindows[i].relevance != GcViewType::NO_VIEW_SET; i++) {
        if (GcWindows[i].relevance & type) 
            returning << GcWindows[i].id;
    }
    return returning;
}

GcViewType
GcWindowRegistry::relevanceForId(GcWinID id)
{
    for(int i=0; GcWindows[i].relevance != GcViewType::NO_VIEW_SET; i++) {
        if (GcWindows[i].id == id)
            return GcWindows[i].relevance;
    }
    return GcViewType::NO_VIEW_SET;
}

// instantiate a new window
GcChartWindow *
GcWindowRegistry::newGcWindow(GcWinID id, MainWindow *mainWindow)
{
    GcChartWindow *returning = NULL;

    switch(id) {
    case GcWindowTypes::EquipmentOverview: returning = new EquipmentOverviewWindow(mainWindow); break;
    default: return NULL; break;
    }
    if (returning) returning->setProperty("type", QVariant::fromValue<GcWinID>(id));
    return returning;
}
