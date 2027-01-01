/*
 * SPDX-FileCopyrightText: 2014 Mark Liversedge (liversedge@gmail.com)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "RideCache.h"

#include "Context.h"
#include "Athlete.h"
#include "RideMetadata.h"
#include "Utils.h"

#ifdef SLOW_REFRESH
#include "unistd.h"
#endif

// we initialise the global user metrics
#include "RideMetric.h"

#include "SpecialFields.h"
#include <QXmlInputSource>
#include <QXmlSimpleReader>

// for sorting
bool rideCacheGreaterThan(const RideItem *a, const RideItem *b) { return a->dateTime > b->dateTime; }
bool rideCacheLessThan(const RideItem *a, const RideItem *b) { return a->dateTime < b->dateTime; }

class RideCacheLoader : public QThread
{
public:

    RideCacheLoader(RideCache *cache) : cache(cache) {}
    void run() { cache->load(); }

private:

        RideCache *cache;
};

RideCache::RideCache(Context *context) : context(context)
{
    qDebug() << "RideCache::RideCache ";

    directory = context->athlete->home->activities();

    progress_ = 100;
    exiting = false;

    // populate ride list
    RideItem *last = NULL;

    QStringList filters("*.json");
    QFlags<QDir::Filter> spec = QDir::Files;
#ifdef Q_OS_WIN32
    spec |= QDir::Hidden;
#endif

    QStringListIterator i(directory.entryList(filters, spec, QDir::Name));
    while (i.hasNext()) {
        QString name = i.next();
        QDateTime dt;
        if (Utils::parseRideFileName(name, &dt)) {
            last = new RideItem(directory.canonicalPath(), name, dt, context, false);
            rides_ << last;
        }
    }

    // now sort it - we need to use find on it
    std::sort(rides_.begin(), rides_.end(), rideCacheLessThan);

    // load the store - will unstale once cache restored
    RideCacheLoader *rideCacheLoader = new RideCacheLoader(this);
    connect(rideCacheLoader, SIGNAL(finished()), this, SLOT(postLoad()));
    connect(rideCacheLoader, SIGNAL(finished()), this, SIGNAL(loadComplete()));
    rideCacheLoader->start();

    saveThread_ = new QThread(this);
    saveWorker_ = new QObject();
    saveWorker_->moveToThread(saveThread_);
    saveThread_->start();
}

void
RideCache::postLoad()
{
    qDebug() << "RideCache::postLoad";
}

struct comparerideitem { bool operator()(const RideItem *p1, const RideItem *p2) { return p1->dateTime < p2->dateTime; } };

int
RideCache::find(RideItem *dt)
{
    // use lower_bound to binary search
    QVector<RideItem*>::const_iterator i = std::lower_bound(rides_.begin(), rides_.end(), dt, comparerideitem());
    int index = i - rides_.begin();

    // did it find the right value?
    if (index < 0 || index >= rides_.count() || rides_.at(index)->dateTime != dt->dateTime) return -1;
    return index;
}

RideCache::~RideCache()
{
    exiting = true;

    // cancel any refresh that may be running
    cancel();

    saveThread_->quit();
    saveThread_->wait();
    delete saveWorker_;

    // delete the rideItems 
    qDeleteAll(rides_);
}

void
RideCache::garbageCollect()
{
    foreach(RideItem *item, delete_) {
        if (item) item->deleteLater();
    }
    delete_.clear();
}

void
RideCache::initEstimates()
{
}

void
RideCache::configChanged(qint32 what)
{

    // if metadata changed then recompute diary text
    if (what & CONFIG_FIELDS) {
        foreach(RideItem *item, rides()) {
            item->metadata_.insert("Calendar Text", GlobalContext::context()->rideMetadata->calendarText(item));
        }
    }

    // if zones or weight has changed refresh metrics
    // will add more as they come
    qint32 want = CONFIG_ATHLETE | CONFIG_ZONES | CONFIG_NOTECOLOR | CONFIG_DISCOVERY | CONFIG_GENERAL | CONFIG_USERMETRICS;
    if (what & want) {

        // restart !
        cancel();
        refresh();
    }
}

int
RideCache::nextRefresh()
{
    int returning=-1;
    updateMutex.lock();

    if (updates < 0) {
        returning = -1; // force termination by returning -1
    } else if (updates < reverse_.count()) {
        returning = updates;
        updates++;
        progressing(returning);
    }
    updateMutex.unlock();
    return(returning);
}


RideCacheRefreshThread::RideCacheRefreshThread(RideCache *cache)
: cache(cache)
{
    QPointer<RideCacheRefreshThread> weakSelf(this);
    connect(this, &QThread::finished, cache, [weakSelf, c = QPointer<RideCache>(cache)]() {
        if (weakSelf && c) {
            c->cleanupThread(weakSelf.data());
        }
    }, Qt::QueuedConnection);
}

void
RideCache::cleanupThread(RideCacheRefreshThread *thread)
{
    thread->wait();
    delete thread;
}

void
RideCache::threadCompleted(RideCacheRefreshThread*thread)
{
    updateMutex.lock();
    refreshThreads.removeOne(thread);
    bool isLast = refreshThreads.isEmpty();
    bool cancelled = isCancelled;
    updateMutex.unlock();

    if (isLast && ! cancelled) {
        //fprintf(stderr,"refresh ended\n"); fflush(stderr);
        context->notifyRefreshEnd();
        garbageCollect();
        QMetaObject::invokeMethod(saveWorker_, [this]() {
            
        }, Qt::QueuedConnection);
    }
}

void
RideCache::progressing(int value)
{
    // we're working away, notfy everyone where we got
    progress_ = 100.0f * (double(value) / double(reverse_.count()));

    // Avoid GUI event queue overflow- update every for every decile
    if (reverse_.count() && (reverse_.count()/10) && (value == reverse_.count() || value % (reverse_.count()/10) == 1)) {
        QDate here = reverse_.at(value-1)->dateTime.date();
        context->notifyRefreshUpdate(here);
    }
}

// cancel the refresh map, we're about to exit !
void
RideCache::cancel()
{
    updateMutex.lock();
    QVector<RideCacheRefreshThread*> current = refreshThreads;
    updates = -1;
    isCancelled = true;
    updateMutex.unlock();

    // wait till threads are empty, but use our copy as the master
    // is going to be changing as threads terminate and we need to be
    // sure all our threads have stopped before returning.
    for (RideCacheRefreshThread *thread : current) {
        thread->requestInterruption();
        disconnect(thread, &QThread::finished, nullptr, nullptr);
        thread->wait();
        delete thread;
    }

    updateMutex.lock();
    isCancelled = false;
    updateMutex.unlock();
}

// check if we need to refresh the metrics then start the thread if needed
void
RideCache::refresh()
{
    // already on it !
    if (refreshThreads.count()) return;

    // wait five seconds, so mainwindow can get up and running...
    QTimer::singleShot(5000, context, SLOT(notifyRefreshEnd()));
}

QList<QDateTime>
RideCache::getAllDates()
{
    QList<QDateTime> returning;
    foreach(RideItem *item, rides()) {
        returning << item->dateTime;
    }
    return returning;
}

QStringList
RideCache::getAllFilenames()
{
    QStringList returning;
    foreach(RideItem *item, rides()) {
        returning << item->fileName;
    }
    return returning;
}

RideItem *
RideCache::getRide(QString filename)
{
    foreach(RideItem *item, rides())
        if (item->fileName == filename)
            return item;
    return NULL;
}


RideItem*
RideCache::getRide
(const QString &filename, bool planned)
{
    for (RideItem *rideItem : rides()) {
        if (rideItem != nullptr && rideItem->planned == planned && rideItem->fileName == filename) {
            return rideItem;
        }
    }
    return nullptr;
}


RideItem *
RideCache::getRide(QDateTime dateTime)
{
    foreach(RideItem *item, rides())
        if (item->dateTime == dateTime)
            return item;
    return NULL;
}

// refresh metrics
void RideCacheRefreshThread::run()
{
    while (! isInterruptionRequested()) {
        int n = cache->nextRefresh();
        //fprintf(stderr, "refreshing %d of %d\n", n+1, cache->reverse_.count()); fflush(stderr);
        if (n < 0) {
            //fprintf(stderr, "worker thread exits!\n"); fflush(stderr);
            goto exitthread;
        }

        if (isInterruptionRequested()) {
            goto exitthread;
        }

        RideItem *item = nullptr;
        { // define locker scope
            QMutexLocker locker(&cache->updateMutex);

            if (n < cache->reverse_.count()) {
                item = cache->reverse_[n];
            }
        }
    }
exitthread:
    if (cache) {
        cache->threadCompleted(this);
    }
}
