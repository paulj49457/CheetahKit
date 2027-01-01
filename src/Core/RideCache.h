/*
 * SPDX-FileCopyrightText: 2014 Mark Liversedge (liversedge@gmail.com)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _CK_RideCache_h
#define _CK_RideCache_h 1

#include "CheetahKit.h"
#include "MainWindow.h"
#include "RideItem.h"

#include <QVector>
#include <QThread>
#include <QPointer>

#include <QFuture>
#include <QFutureWatcher>
# include <QtConcurrent>

class Context;
class LTMPlot;
class RideCacheRefreshThread;


class RideCache : public QObject
{
    Q_OBJECT

    public:

        RideCache(Context *context);
        ~RideCache();

        // query the cache
        int count() const { return rides_.count(); }
        RideItem *getRide(QString filename);
        RideItem *getRide(const QString &filename, bool planned);
        RideItem *getRide(QDateTime dateTime);
	    QList<QDateTime> getAllDates();
        QStringList getAllFilenames();

        // is running ?
        bool isRunning() { return refreshThreads.count() != 0; }

        // how is update going?
        QMutex updateMutex;
        int updates; // for watching progress
        int nextRefresh(); // returns -1 when all done
        void threadCompleted(RideCacheRefreshThread*);

        // the ride list
	    QVector<RideItem*>&rides() { return rides_; } 

        // the background refresher !
        void refresh();
        double progress() { return progress_; }

        bool isInDeleteList(RideItem* x) const { return deletelist.contains(x); }
        void addToDeleteList(RideItem* x) { deletelist.append(x); }

    public slots:

        // restore / dump cache to disk (json)
        void load();
        void postLoad();

        // clean up refresh threads
        void cleanupThread(RideCacheRefreshThread *thread);

        // find entry quickly
        int find(RideItem *);

        // user updated options/preferences
        void configChanged(qint32);

        // background refresh progress update
        void progressing(int);

        // cancel background processing because about to exit
        void cancel();

        // clear deleted objects
        void garbageCollect();

        // first run to initialise estimates
        void initEstimates();

    signals:

        void modelProgress(int, int); // let others know when we're refreshing the model estimates
        void loadComplete(); // when loading the cache completes...

        // us telling the world the item changed
        void itemSaved(RideItem *item);

    protected:

        friend class ::Athlete;
        friend class ::MainWindow; // save dialog
        friend class ::Leaf; // get weekly performances
        friend class ::RideCacheRefreshThread;

        Context *context;
        QDir directory, plannedDirectory;

        // rides and reverse are the main lists
        // delete_ is a list of items to garbage collect (delete later)
        // deletelist is a list of items that no longer exist (deleted)
        QVector<RideItem*> rides_, reverse_, delete_, deletelist;
        bool exiting;
	    double progress_; // percent

        QVector<RideCacheRefreshThread*> refreshThreads;

    private:
        bool renameRideFiles(const QString& oldFileName, const QString& newFileName, bool isPlanned, QString &error);

        bool isCancelled = false;
        QThread *saveThread_ = nullptr;
        QObject *saveWorker_ = nullptr;
};

class RideCacheRefreshThread : public QThread
{
    public:
        RideCacheRefreshThread(RideCache *cache);

    protected:

        // refresh metrics
        virtual void run() override;

    private:
        QPointer<RideCache> cache;
};

#endif // _CK_RideCache_h
