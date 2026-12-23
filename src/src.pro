###############################################################################
#                                                                             #
#              ***  SECTION ONE - CORE CONFIGURATION  ***                     #
#                                                                             #
#                                                                             #
###############################################################################

!versionAtLeast(QT_VERSION, 6.8.3):error("Use at least Qt version 6.8.3")

###==========================
### IMPORT USER CONFIGURATION
###==========================

# You must configure your settings by copying from ckconfig.pri.in.
# The file contains instructions on settings to make
include(ckconfig.pri)

# You can also define your own local source to add to build
HEADERS += $${LOCALHEADERS}
SOURCES += $${LOCALSOURCES}

###=====================
### CHEETAHKIT TARGET
###=====================

DEPENDPATH += .
TEMPLATE = app
TARGET = CheetahKit

!isEmpty(APP_NAME) { TARGET = $${APP_NAME} }
CONFIG(debug, debug|release) { QMAKE_CXXFLAGS += -DGC_DEBUG }


###========================================================================
### QT6.5.3 officially supported which mandates c++17 support in toolchain
###========================================================================

# always
QT += xml  svg  widgets  concurrent  positioning  core5compat
CONFIG += c++20

###=======================================================================
### Directory Structure - Split into subdirs to be more manageable
###=======================================================================
INCLUDEPATH += ./Charts ./Metrics ./Gui ./Core
QMAKE_CFLAGS_ISYSTEM =


###=======================================================================
### DISTRIBUTED SOURCE [Snaffled in sources to avoid further dependencies]
###=======================================================================

# json
INCLUDEPATH +=   ../contrib/qtsolutions/json

DEFINES += QXT_STATIC

# to make sure we are toolchain neutral we NEVER refer to a lib
# via file extensions .lib or .a in src.pro unless the section is
# platform specific. Instead we use directives -Ldir and -llib
win32 {
    #QWT is configured to build 2 libs (release/debug) on win32 (see qwtbuild.pri)
    CONFIG(release, debug|release){
    LIBS += -L$${PWD}/../qwt/lib -lqwt
    }
    CONFIG(debug, debug|release) {
    LIBS += -L$${PWD}/../qwt/lib -lqwtd
    }

} else {
    #QWT is configured to build 1 lib for all other OS (see qwtbuild.pri)
    LIBS += -L$${PWD}/../qwt/lib -lqwt
}

# compress and math libs must be defined in ckconfig.pri
# if they're not part of the QT include
INCLUDEPATH += $${LIBZ_INCLUDE}
LIBS += $${LIBZ_LIBS}

# GNU Scientific Library
INCLUDEPATH += $${GSL_INCLUDES}
LIBS += $${GSL_LIBS}

###===============================
### PLATFORM SPECIFIC DEPENDENCIES
###===============================

# Microsoft Visual Studion toolchain dependencies
win32-msvc* {
    # we need windows kit 8.2 or higher with MSVC, offer default location
    isEmpty(WINKIT_INSTALL) WINKIT_INSTALL= "C:/Program Files (x86)/Windows Kits/8.1/Lib/winv6.3/um/x64"
    LIBS += -L$${WINKIT_INSTALL} -lGdi32 -lUser32
    CONFIG += force_debug_info
} else {
    # gnu toolchain wants math libs
    LIBS += -lm

    unix:!macx {
        # Linux gcc 5 grumbles about unused static globals and leads
        # to a gazillion warnings that are harmless so lets remove them
        QMAKE_CXXFLAGS += -Wno-unused-variable

        # Linux Flex compiler grumbles about unsigned comparisons
        QMAKE_CXXFLAGS += -Wno-sign-compare
    }
}

# windows icon and use QT zlib, not sure why different but keep for now
win32 {

    RC_FILE = Resources/win32/windowsico.rc
    INCLUDEPATH += Resources/win32 $${QT_INSTALL_PREFIX}/src/3rdparty/zlib
    LIBS += -lws2_32

} else {

    RC_FILE = Resources/images/gc.icns
}

macx {

    # we have our own plist
    QMAKE_INFO_PLIST = ./Resources/mac/Info.plist.app

    # on mac we use native buttons and video, but have native fullscreen support
    LIBS    += -lobjc -framework IOKit -framework AppKit

} else {

    # not on mac we need our own full screen support and segment control button
    HEADERS += Gui/QTFullScreen.h
    SOURCES += Gui/QTFullScreen.cpp

}


# X11
if (defined(GC_WANT_X11)) {
    LIBS += -lX11
}

###=================
### LANGUAGE SUPPORT
###=================

TRANSLATIONS = Resources/translations/gc_en.ts \
               Resources/translations/gc_fr.ts \
               Resources/translations/gc_ja.ts \
               Resources/translations/gc_it.ts \
               Resources/translations/gc_pt-br.ts \
               Resources/translations/gc_de.ts \
               Resources/translations/gc_cs.ts \
               Resources/translations/gc_es.ts \
               Resources/translations/gc_pt.ts \
               Resources/translations/gc_ru.ts \
               Resources/translations/gc_zh-cn.ts \
               Resources/translations/gc_zh-tw.ts \
               Resources/translations/gc_nl.ts \
               Resources/translations/gc_sv.ts

# need lrelease to generate qm files
isEmpty(QMAKE_LRELEASE) {
    win32:QMAKE_LRELEASE = $$[QT_INSTALL_BINS]\\lrelease.exe
    else:QMAKE_LRELEASE = $$[QT_INSTALL_BINS]/lrelease
}

# how to run lrelease
isEmpty(TS_DIR):TS_DIR = $${PWD}/Resources/translations
TSQM.name = lrelease ${QMAKE_FILE_IN}
TSQM.input = TRANSLATIONS
TSQM.output = $$TS_DIR/${QMAKE_FILE_BASE}.qm
TSQM.commands = $$QMAKE_LRELEASE ${QMAKE_FILE_IN} -qm $$TS_DIR/${QMAKE_FILE_BASE}.qm
TSQM.CONFIG = no_link target_predeps
QMAKE_EXTRA_COMPILERS += TSQM

###==========
### RESOURCES
###==========

RESOURCES = $${PWD}/Resources/application.qrc



###############################################################################
#                                                                             #
#         ***  SECTION TWO - OPTIONAL LIBRARIES AND FEATURES  ***             #
#                                                                             #
#                                                                             #
###############################################################################

# There are none!


###############################################################################
#                                                                             #
#         ***  SECTION THREE - SOURCE FILES  ***                              #
#                                                                             #
#                                                                             #
###############################################################################

QT += charts opengl

# Dashboard uses qt charts, so needs at least Qt 5.7
DEFINES += GC_HAVE_OVERVIEW
HEADERS += Gui/ChartSpace.h Charts/OverviewItems.h Charts/Overview.h Charts/OverviewWindows.h
SOURCES += Gui/ChartSpace.cpp Charts/OverviewItems.cpp Charts/Overview.cpp Charts/OverviewWindows.cpp


###=====================
### LEX AND YACC SOURCES
###=====================

YACCSOURCES += Core/RideDB.y

LEXSOURCES  += Core/RideDB.l

# Fix parallel build races (YACC headers must exist before LEX runs)
compiler_lex_make_all.depends += compiler_yacc_decl_make_all


###=========================================
### HEADER FILES [scanned by qmake, for moc]
###=========================================

# equipment management
HEADERS += Core/EquipmentCache.h Core/EquipmentItems.h Core/EquipmentCalculator.h \
           Charts/EquipmentOverviewItems.h Gui/EquipmentView.h

# Charts and associated widgets
HEADERS += Charts/ChartSettings.h Charts/ChartBar.h \
           Charts/CheetahKit.h


# core data
HEADERS += Core/Athlete.h Core/Context.h \
           Core/RideCache.h Core/RideDB.h \
           Core/RideItem.h  Core/Settings.h \
           Core/TimeUtils.h Core/Units.h Core/Utils.h

# GUI components
HEADERS += Gui/AboutDialog.h Gui/AbstractView.h Gui/ColorButton.h \
           Gui/Colors.h Gui/ConfigDialog.h Gui/GcToolBar.h Gui/GcWindowLayout.h \
           Gui/GcWindowRegistry.h Gui/HelpWhatsThis.h Gui/HelpWindow.h \
           Gui/MainWindow.h Gui/Pages.h \
           Gui/AddTileWizard.h Gui/Perspective.h Gui/Perspectives.h \
           Gui/SplashScreen.h Gui/StyledItemDelegates.h Gui/ActionButtonBox.h

# metrics and models
HEADERS += Metrics/RideMetadata.h Metrics/RideMetric.h Metrics/SpecialFields.h

# contrib
HEADERS +=  ../contrib/qtsolutions/json/mvjson.h


###=============
### SOURCE FILES
###=============

# equipment management
SOURCES += Core/EquipmentCache.cpp Core/EquipmentItems.cpp Core/EquipmentCalculator.cpp \
           Charts/EquipmentOverviewItems.cpp Gui/EquipmentView.cpp

## Charts and related
SOURCES += Charts/ChartSettings.cpp Charts/ChartBar.cpp \
           Charts/CheetahKit.cpp 

## Core Data Structures
SOURCES += Core/Athlete.cpp Core/Context.cpp \
           Core/main.cpp Core/RideCache.cpp Core/RideItem.cpp \
            Core/Settings.cpp \
           Core/TimeUtils.cpp Core/Units.cpp Core/Utils.cpp

## GUI Elements and Dialogs
SOURCES += Gui/AboutDialog.cpp Gui/AbstractView.cpp Gui/ColorButton.cpp \
           Gui/Colors.cpp Gui/ConfigDialog.cpp Gui/GcToolBar.cpp Gui/GcWindowLayout.cpp \
           Gui/GcWindowRegistry.cpp Gui/HelpWhatsThis.cpp Gui/HelpWindow.cpp \
           Gui/MainWindow.cpp Gui/Pages.cpp \
           Gui/AddTileWizard.cpp Gui/Perspective.cpp Gui/Perspectives.cpp \
           Gui/SplashScreen.cpp Gui/StyledItemDelegates.cpp Gui/ActionButtonBox.cpp

## Models and Metrics
SOURCES += Metrics/RideMetadata.cpp Metrics/RideMetric.cpp Metrics/SpecialFields.cpp

## Contributed solutions
SOURCES +=  ../contrib/qtsolutions/json/mvjson.cpp

## Crash Handling
win32-msvc* {
  SOURCES += Core/WindowsCrashHandler.cpp
}

###====================
### MISCELLANEOUS FILES
###====================

# There are none!


###==========================
### PRECOMPILED HEADER
###==========================
macx {
    message("Disabling Precompiled Headers on macOS to avoid multi-arch Clang errors.")
} else {
    message("Enabling precompile_header")
    PRECOMPILED_HEADER = stable.h
    CONFIG += precompile_header
}

###============================================================================
### Disable Precompiled Header for C files
### The PCH contains C++ specific headers (Qt, STL) which causes compilation errors
### when the PCH is forced upon C files by gcc.
###============================================================================

for(src, SOURCES) {
    contains(src, .*\.c$) {
        eval($${src}.CONFIG -= precompile_header)
    }
}
