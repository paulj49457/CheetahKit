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

#ifndef _GC_GcWindowRegistry_h
#define _GC_GcWindowRegistry_h

#include "CheetahKit.h"
#include <QApplication>

class Context;

// all the windows we have defined
namespace GcWindowTypes {
enum gcwinid {
        None = 0,
        EquipmentOverview=99 // While in development, ensure it isn't changed when new charts are added.
};
};
typedef enum GcWindowTypes::gcwinid GcWinID;
Q_DECLARE_METATYPE(GcWinID)

// the GcViewType represents both the view type in GC code and due its unique
// bit values it can be used as for defining a window's view relevance mask.
enum class GcViewType : unsigned int {
    NO_VIEW_SET =    0x00,
    VIEW_TRAIN =     0x01,
    VIEW_ANALYSIS =  0x02,
    VIEW_PLAN =      0x04,
    VIEW_TRENDS =    0x08,
    VIEW_EQUIPMENT = 0x80 // While in development, ensure it isn't changed when new views are added.
};

// support bitwise "|" and "&" operators for the GcViewType class
inline constexpr GcViewType operator|(GcViewType Lhs, GcViewType Rhs) {
    return static_cast<GcViewType>( static_cast<std::underlying_type_t<GcViewType>>(Lhs) | static_cast<std::underlying_type_t<GcViewType>>(Rhs) );
}
inline constexpr bool operator&(GcViewType Lhs, GcViewType Rhs) {
    return static_cast<std::underlying_type_t<GcViewType>>(Lhs) & static_cast<std::underlying_type_t<GcViewType>>(Rhs);
}

class GcChartWindow;
class MainWindow;

class GcWindowRegistry {
    Q_DECLARE_TR_FUNCTIONS(GcWindowRegistry)
    public:

    GcViewType relevance;
    QString name;
    GcWinID id;

    static void initialize(); // initialize global registry
    static GcChartWindow *newGcWindow(GcWinID id, MainWindow *mainWindow);
    static QStringList windowsForType(GcViewType type);
    static QList<GcWinID> idsForType(GcViewType type);
    static QString title(GcWinID id);
    static GcViewType relevanceForId(GcWinID id);
};

extern GcWindowRegistry* GcWindows;
#endif
