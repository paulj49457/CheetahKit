/*
 * SPDX-FileCopyrightText: 2013 Mark Liversedge (liversedge@gmail.com)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _CK_Context_h
#define _CK_Context_h 1

#include "TimeUtils.h" // for class DateRange

// when config changes we need to notify widgets what changed
// but there is so much config these days we need to be a little
// more specific, not too specific since we would have a million
// variations, but enough to let widgets ignore stuff and if they
// need to react to very specific changes they should manage that
// themselves.
//
// Context::notifyConfigChanged(x) and its signal configChanged(qint32)
// are used to pass a state value around that contains the different
// values or-ed together -- since it is possible to make changes
// to different config and save it all at once.

#define CONFIG_ATHLETE           0x1        // includes default weight, height etc
#define CONFIG_ZONES             0x2        // CP, FTP, useCPforFTP, zone config etc
#define CONFIG_GENERAL           0x4        // includes default weight, w'bal formula, directories
#define CONFIG_USERMETRICS       0x8        // user defined metrics
#define CONFIG_APPEARANCE        0x10
#define CONFIG_FIELDS            0x20       // metadata fields
#define CONFIG_NOTECOLOR         0x40       // ride coloring from "notes" fields
#define CONFIG_METRICS           0x100      // metrics to show for intervals, bests and summary
#define CONFIG_DEVICES           0x200
#define CONFIG_SEASONS           0x400      // includes seasons, events and LTS/STS seeded values
#define CONFIG_UNITS             0x800      // metric / imperial
#define CONFIG_PMC               0x1000     // PMC constants
#define CONFIG_WBAL              0x2000     // which w'bal formula to use ?
#define CONFIG_WORKOUTS          0x4000     // workout location / files
#define CONFIG_DISCOVERY         0x8000     // interval discovery
#define CONFIG_WORKOUTTAGMANAGER 0x10000    // workout tags

class RideItem;
class Context;
class Athlete;
class MainWindow;
class RideMetadata;
class ModelFilter;
enum class GcViewType : unsigned int;

class GlobalContext : public QObject
{
    Q_OBJECT

    public:

        static GlobalContext *context();

        void notifyNamedSearchesChanged() { namedSearchesChanged(); }
        void notifyConfigChanged(qint32);

        // equipment management
        void notifyEqRecalculationComplete() { emit eqRecalculationComplete(); }  // equipment recalculation complete
        void requestEqRecalculation(const QString& reason) { emit eqRecalculation(reason); }  // request equipment cache recalculation
        void requestEqItemRecalculation(const QUuid& equipmentRef, const QString& reason) { emit eqItemRecalculation(equipmentRef, reason); }  // request equipment item recalculated

        // metadata etc
        RideMetadata *rideMetadata = nullptr;

        // metric units
        bool useMetricUnits = false;

    public slots:
        void readConfig(qint32);

        void notifyStart() { emit start(); }
        void notifyStop() { emit stop(); }

    signals:
        void configChanged(qint32); // for global widgets that aren't athlete specific

        // realtime signals global widgets that aren't athlete specific
        void start();
        void stop();

        void namedSearchesChanged();

        // equipment management
        void eqRecalculationComplete(); // equipment realculation complete
        void eqRecalculation(const QString& reason); // request equipment cache recalculation
        void eqItemRecalculation(const QUuid& equipmentRef, const QString& reason); // request equipment item recalculated

        void exportChartToCloudDB();

    private:
        // singleton pattern
        GlobalContext();
        GlobalContext(const GlobalContext&) = delete;
        GlobalContext& operator=(const GlobalContext&) = delete;
};

class RideNavigator;
class Context : public QObject
{
    Q_OBJECT;

    public:
        Context(MainWindow *mainWindow);
        ~Context();

        // check if valid (might be deleted)
        static bool isValid(Context *);

        // current selections and widgetry
        MainWindow * const mainWindow = nullptr;
        Athlete *athlete = nullptr;

    public slots:

        // *********************************************
        // APPLICATION EVENTS
        // *********************************************
        void notifyConfigChanged(qint32); // Global and athlete specific changes communicated via this signal

        // athlete load/close
        void notifyLoadProgress(QString folder, double progress) { emit loadProgress(folder,progress); }
        void notifyLoadCompleted(QString folder, Context *context) { emit loadCompleted(folder,context); } // Athlete loaded

        void notifyMetadataFlush() { metadataFlush(); }

        void notifyRefreshStart() { emit refreshStart(); }
        void notifyRefreshEnd() { emit refreshEnd(); }
        void notifyRefreshUpdate(QDate date) { emit refreshUpdate(date); }

    protected:

    private:


    signals:

        // loading an athlete
        void loadProgress(QString,double);
        void loadCompleted(QString, Context*);

        // user metrics
        void configChanged(qint32);

        // refreshing stats
        void refreshStart();
        void refreshEnd();
        void refreshUpdate(QDate);

        void metadataFlush();
 
};
#endif // _CK_Context_h
