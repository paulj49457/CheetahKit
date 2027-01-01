/*
 * SPDX-FileCopyrightText: 2010 Mark Liversedge (liversedge@gmail.com)
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _CK_GcWindowRegistry_h
#define _CK_GcWindowRegistry_h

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

// the GcViewType represents both the view type in CK code and due its unique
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
