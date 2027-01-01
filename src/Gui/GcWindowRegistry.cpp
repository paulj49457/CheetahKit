/*
 * SPDX-FileCopyrightText: 2010 Mark Liversedge (liversedge@gmail.com)
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "CheetahKit.h"
#include "GcWindowRegistry.h"
#include "Athlete.h"

#ifdef CK_HAVE_OVERVIEW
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
