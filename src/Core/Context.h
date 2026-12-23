/*
 * Copyright (c) 2013 Mark Liversedge (liversedge@gmail.com)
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

#ifndef _GC_Context_h
#define _GC_Context_h 1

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
        RideMetadata *rideMetadata;

        // metric units
        bool useMetricUnits;

    public slots:
        void readConfig(qint32);
        void userMetricsConfigChanged();

        void notifyStart() { emit start(); }
        void notifyStop() { emit stop(); }

        void notifyAllAthletesLoaded() { emit allAthletesLoaded(); } // MainWindow finished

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

        void allAthletesLoaded();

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

        // mainwindow state
        GcViewType viewType;
        int style;
        bool scopehighlighted;

        // ride item
        RideItem *rideItem() const { return ride; }
        const RideItem *currentRideItem() { return ride; }

        // current selections and widgetry
        MainWindow * const mainWindow;
        Athlete *athlete;
        RideItem *ride;  // the currently selected ride

    public slots:

        // *********************************************
        // APPLICATION EVENTS
        // *********************************************
        void notifyConfigChanged(qint32); // Global and athlete specific changes communicated via this signal

        // athlete load/close
        void notifyLoadProgress(QString folder, double progress) { emit loadProgress(folder,progress); }
        void notifyLoadCompleted(QString folder, Context *context) { emit loadCompleted(folder,context); } // Athlete loaded
        void notifyAthleteClose(QString folder, Context *context) { emit athleteClose(folder,context); }

        // user metrics - cascade
        void notifyUserMetricsChanged() { emit userMetricsChanged(); }

        // view changed
        void setViewType(GcViewType v) { viewType = v; emit viewChanged(v); }

        void notifySetNotification(const QString &msg, int timeout) { emit setNotification(msg, timeout); };
        void notifyClearNotification() { emit clearNotification(); };

        void notifyRideSelected(RideItem*x) { ride=x; rideSelected(x); }
        void notifyRideAdded(RideItem *x) { ride=x; rideAdded(x); }
        void notifyRideDeleted(RideItem *x) { ride=x; rideDeleted(x); }
        void notifyRideChanged(RideItem *x) { rideChanged(x); }
        void notifyRideSaved(RideItem *x) { rideSaved(x); }

        void notifyZoomOut() { emit zoomOut(); }
        void notifyIntervalsUpdate(RideItem *x) { emit intervalsUpdate(x); }
        void notifyIntervalsChanged() { emit intervalsChanged(); }
        void notifyRideClean() { rideClean(ride); }
        void notifyRideDirty() { rideDirty(ride); }
        void notifyMetadataFlush() { metadataFlush(); }

        void notifyAutoDownloadStart() { emit autoDownloadStart(); }
        void notifyAutoDownloadEnd() { emit autoDownloadEnd(); }
        void notifyAutoDownloadProgress(QString s, double x, int i, int n) { emit autoDownloadProgress(s, x, i, n); }

        void notifyRefreshStart() { emit refreshStart(); }
        void notifyRefreshEnd() { emit refreshEnd(); }
        void notifyRefreshUpdate(QDate date) { emit refreshUpdate(date); }

        void notifyEstimatesRefreshed() { emit estimatesRefreshed(); }

    protected:

        // we need to act since the user metric config changed
        // and we need to notify other contexts !
        void userMetricsConfigChanged();

    private:

    signals:

        // loading an athlete
        void loadProgress(QString,double);
        void loadCompleted(QString, Context*);
        void athleteClose(QString, Context*);
        void autoImportCompleted();
        void autoImportMeasuresStarted(QString service);
        void autoImportMeasuresCompleted(QString service);

        // user metrics
        void configChanged(qint32);
        void userMetricsChanged();

        // view changed
        void viewChanged(GcViewType);

        // refreshing stats
        void refreshStart();
        void refreshEnd();
        void refreshUpdate(QDate);
        void estimatesRefreshed();

        // cloud download
        void autoDownloadStart();
        void autoDownloadEnd();
        void autoDownloadProgress(QString, double, int, int);

        void dateRangeSelected(DateRange);
        void rideSelected(RideItem*);

        // we added/deleted/changed an item
        void rideAdded(RideItem *);
        void rideDeleted(RideItem *);
        void rideChanged(RideItem *);
        void rideSaved(RideItem*);

        void intervalsChanged();
        void intervalsUpdate(RideItem*);
        void zoomOut();
        void metadataFlush();
        void rideDirty(RideItem*);
        void rideClean(RideItem*);

        void setNotification(const QString &msg, int timeout);
        void clearNotification();
 
};
#endif // _GC_Context_h
