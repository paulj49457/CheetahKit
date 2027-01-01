/*
 * SPDX-FileCopyrightText: 2006 Sean C. Rhea (srhea@srhea.net)
 * SPDX-FileCopyrightText: 2015 Joern Rischmueller (joern.rm@gmail.com)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _CK_Settings_h
#define _CK_Settings_h 1
#include "CheetahKit.h"
#include <QDebug>
#include <QRect>


/*
 *  System Properties which are not stored as GSettings are defined here
 */

#define CK_SETTINGS_CO                       "cheetahkit.org"

#ifndef CK_SETTINGS_APP
#define CK_SETTINGS_APP                      "CheetahKit"
#endif

#define CK_UNIT_METRIC                       "Metric"
#define CK_UNIT_IMPERIAL                     "Imperial"


/*
 *  CheetahKit Properties are stored in different locations, depending on the prefix defined in the property name. The following different prefixes are supported
 *  <system>
 *  - Storage: the property value is stored in the system specific QSettings - e.g. Registry on Windows, PList on Mac,...
 *  - Use: such properties relate to CK instance running / e.g. dependent on the hardware/screen-size,...
 *
 *  Settings which get special coded treatment:
 *  - Colors.h/Color.cpp -> stored in <system> since every PC/Mac may look different / similar to Fonts
 *
 */

// - Prefixes to be used for the QSettings in any code - to identify which QSettings are to be used

#define CK_QSETTINGS_SYSTEM              "<system>"

// -----------------------------------------------------------------------------------------------------------------------
//    System specific properties - OS/PC dependent - stored in .ini file in the OS specific directory defined by QSettings
// -----------------------------------------------------------------------------------------------------------------------

#define CK_SETTINGS_MAIN_GEOM           "<system>mainwindow/geometry"
#define CK_SETTINGS_MAIN_STATE          "<system>mainwindow/state"
#define CK_SETTINGS_GC_ROOT             "<system>mainwindow/gcroot"
#define CK_SETTINGS_METADATA_LINK       "<system>mainwindow/metadatalink"

// Fonts
#define CK_FONT_DEFAULT                 "<system>font/default"
#define CK_FONT_CHARTLABELS             "<system>font/chartlabels"
#define CK_FONT_DEFAULT_SIZE            "<system>font/defaultsize"
#define CK_FONT_CHARTLABELS_SIZE        "<system>font/chartlabelssize"
#define CK_FONT_SCALE                   "<system>font/scale"

// Gui
#define CK_LINEWIDTH                    "<system>pages/linewidth"
#define CK_ANTIALIAS                    "<system>pages/antialias"
#define CK_MAC_FORMS                    "<system>pages/macForms"
#define CK_RIDESCROLL                   "<system>pages/rideScroll"
#define CK_RIDEHEAD                     "<system>pages/rideHead"
#define CK_LANG                         "<system>pages/lang"
#define CK_UNIT                         "<system>pages/unit"


// --------------------------------------------------------------------------------
#include <QSettings>
#include <QFileInfo>

// Helper Class for the Athlete QSettings

extern double scalefactors[];


typedef struct {

    // gui sizing
    double xfactor, yfactor; // scaling of widgets
    QRect windowsize; // size of the window in pixels

    // fonts
    QString fontfamily;
    int fontpointsize;
    double fontscale; // scaling of fonts
    int fontscaleindex; // index into the list

    // ui elements, mostly standard defaults
    int theme; // theme number to use
    bool antialias; // antialias fonts- always true
    bool macForms; // simulate MAC-style forms
    bool scrollbar; //scroller on ride list- always false
    bool head; // false for MAC, true for everyone else
    int sidebarwidth; // width of sidebars in pixels
    bool sideanalysis;
    bool sidetrend;
    bool sideplan;
    bool sidetrain;
    double linewidth; // default line width

} AppearanceSettings;

// wrap the standard QSettings

class GSettings
{

public:
    // 2 Variants are supported - still the "old" one where ALL properties are in ONE .INI file and the
    // new one were the properties are distributed as explained above (this is to keep compatibility)
    GSettings(QString org, QString app);
    GSettings(QString file, QSettings::Format format);
    ~GSettings();

    // standard access to global config
    QVariant value(const QObject *me, const QString key, const QVariant def = 0);
    void setValue(QString key, QVariant value);
    void remove(const QString &key);

    // add QSettings methods - which cannot be inherited since not a single, but multiple QSettings make GSettings
    QStringList allKeys() const;
    bool contains(const QString & key) const;

    // QSettings need to be synched for all QSetting objects
    void syncQSettings();

    // reset appearance settings like theme, font, color and geometry
    static AppearanceSettings defaultAppearanceSettings();

private:
    QSettings *systemsettings;

};

extern GSettings *appsettings;
extern int OperatingSystem;

#define WINDOWS 1
#define LINUX   2
#define OSX     3
#define OPENBSD 4

#define OS_STYLE "Fusion"
#endif // _CK_Settings_h
