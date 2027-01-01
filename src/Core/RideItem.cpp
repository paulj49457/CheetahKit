/*
 * SPDX-FileCopyrightText: 2006 Sean C. Rhea (srhea@srhea.net)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "RideItem.h"
#include "RideCache.h"
#include "RideMetric.h"
#include "RideMetadata.h"
#include "Context.h"
#include "Athlete.h"
#include "Settings.h"

#include "TimeUtils.h" // time_to_string()

#include <cmath>
#include <QtAlgorithms>
#include <QMap>
#include <QMapIterator>
#include <QByteArray>

// used to create a temporary ride item that is not in the cache and just
// used to enable using the same calling semantics in things like the
// merge wizard and interval navigator
RideItem::RideItem() : 
    context(NULL), isedit(false), skipsave(false), path(""), fileName(""),
    color(QColor(1,1,1)), sport(""), isBike(false), isRun(false), isSwim(false), isXtrain(false), isAero(false), samples(false), zoneRange(-1), hrZoneRange(-1), paceZoneRange(-1), fingerprint(0), metacrc(0), crc(0), timestamp(0), dbversion(0), udbversion(0) {
    metrics_.fill(0, RideMetricFactory::instance().metricCount());
    count_.fill(0, RideMetricFactory::instance().metricCount());
}

RideItem::RideItem(QString path, QString fileName, QDateTime &dateTime, Context *context, bool planned) :
    context(context), isedit(false), skipsave(false), path(path), fileName(fileName),
    dateTime(dateTime), color(QColor(1,1,1)), planned(planned), sport(""), isBike(false), isRun(false), isSwim(false), isXtrain(false), isAero(false), samples(false), zoneRange(-1), hrZoneRange(-1), paceZoneRange(-1), fingerprint(0),
    metacrc(0), crc(0), timestamp(0), dbversion(0), udbversion(0) 
{
    metrics_.fill(0, RideMetricFactory::instance().metricCount());
    count_.fill(0, RideMetricFactory::instance().metricCount());
}

// clone a ride item
void
RideItem::setFrom(RideItem&here, bool) // used when loading cache/rideDB.json
{
    pjmetrics_ = here.pjmetrics_;
    metrics_ = here.metrics_;
    count_ = here.count_;
    stdmean_ = here.stdmean_;
    stdvariance_ = here.stdvariance_;
    metadata_ = here.metadata_;
    xdata_ = here.xdata_;
    errors_ = here.errors_;

    context = here.context;
    isedit = here.isedit;
    skipsave = here.skipsave;
    if (planned == false)
        path = here.path;
    fileName = here.fileName;
    dateTime = here.dateTime;
    zoneRange = here.zoneRange;
    hrZoneRange = here.hrZoneRange;
    paceZoneRange = here.paceZoneRange;
    fingerprint = here.fingerprint;
    metacrc = here.metacrc;
    crc = here.crc;
    timestamp = here.timestamp;
    dbversion = here.dbversion;
    udbversion = here.udbversion;
    color = here.color;
    present = here.present;
    sport = here.sport;
    isBike = here.isBike;
    isRun = here.isRun;
    isSwim = here.isSwim;
    isXtrain = here.isXtrain;
    isAero = here.isAero;
    overrides_ = here.overrides_;
    samples = here.samples;
}

// set the metric array
void
RideItem::setFrom(QHash<QString, RideMetricPtr> computed)
{
    QHashIterator<QString, RideMetricPtr> i(computed);
    while (i.hasNext()) {
        i.next();
        metrics_[i.value()->index()] = i.value()->value();
        count_[i.value()->index()] = i.value()->count();
        double stdmean = i.value()->stdmean();
        double stdvariance = i.value()->stdvariance();
        if (stdmean || stdvariance) {
            stdmean_.insert(i.value()->index(), stdmean);
            stdvariance_.insert(i.value()->index(), stdvariance);
        }
    }
}

// calculate metadata crc
unsigned long 
RideItem::metaCRC()
{
    QMapIterator<QString,QString> i(metadata_);
    QByteArray ba;
    i.toFront();
    while(i.hasNext()) {
        i.next();

        // ignore calendar texts as they change 
        // with configuration, not user updates
        if (i.key() == "Calendar Text") continue;

        ba.append(i.key().toUtf8());
        ba.append(i.value().toUtf8());
    }
    return qChecksum(ba);
}

RideItem::~RideItem()
{
    // add to the deleted list
    if (context && context->athlete && context->athlete->rideCache) context->athlete->rideCache->addToDeleteList(this);


}

void
RideItem::notifyRideDataChanged()
{

}

void
RideItem::notifyRideMetadataChanged()
{
    emit rideMetadataChanged();
}

void
RideItem::modified()
{
}

void
RideItem::saved()
{
}

void
RideItem::reverted()
{
}

// name gets changed when file is converted in save
void
RideItem::setFileName(QString path, QString fileName)
{
    this->path = path;
    this->fileName = fileName;
}

bool
RideItem::isOpen()
{
    return false;
}

void
RideItem::close()
{
}

double
RideItem::getForSymbol(QString name, bool useMetricUnits)
{
    auto it = pjmetrics_.find(name);
    if (it != pjmetrics_.end()) {
            return useMetricUnits ? pjmetrics_[name] : pjmetrics_[name]/1.609;
    } else {
        return 0.0f;
    }
}

// access the metadata
QString
RideItem::getText(QString name, QString fallback) const
{
    // Start Date and Time are special cases, defined as metadata fields but stored in a different way
    if (name == "Start Date") return QString::number(QDate(1900,01,01).daysTo(dateTime.date()));
    if (name == "Start Time") return QString::number(QTime(0,0,0).secsTo(dateTime.time()));
    return metadata_.value(name, fallback);
}

bool
RideItem::hasText(QString name) const
{
    if (name == "Start Date") return true;
    if (name == "Start Time") return true;
    return metadata_.contains(name);
}

QString
RideItem::getStringForSymbol(QString name, bool useMetricUnits)
{
    QString returning("-");

    const RideMetricFactory &factory = RideMetricFactory::instance();
    if (metrics_.size() && metrics_.size() == factory.metricCount()) {

        // return the precomputed metric value
        const RideMetric *m = factory.rideMetric(name);
        if (m) {

            double value = metrics_[m->index()];
            if (std::isinf(value) || std::isnan(value)) value=0;
            returning = m->toString(m->value(value, useMetricUnits));
        }
    }
    return returning;
}

struct effort {
    int start, duration, joules;
    int zone;
    double quality;
};


// search through the xdata and match against wildcards passed
// if found return true and set mname and mseries to what matched
// otherwise return false
bool
RideItem::xdataMatch(QString name, QString series, QString &mname, QString &mseries)
{
    QMapIterator<QString, QStringList>xi(xdata_);
    xi.toFront();
    while (xi.hasNext()) {
        xi.next();

        if (name == xi.key() || QDir::match(name, xi.key())) {

            // name matches
            foreach(QString s, xi.value()) {

                if (s == series || QDir::match(series, s)) {

                    // series matches too
                    mname = xi.key();
                    mseries = s;
                    return true;
                }
            }
        }
    }
    return false;
}

bool
RideItem::addImage(QString )
{
   
    return false;
}

bool
RideItem::removeImage(QString )
{

    return false;
}

// read from the metadata but also check they actually exist
QStringList
RideItem::images() const
{
    QStringList exist;


    return exist;
}

// we hide the implementation of directory here since we may change our
// minds later and store in sub-folders etc
QStringList RideItem::imagePaths() const
{
    QStringList paths;
    foreach(QString filename, images())
        paths << context->athlete->home->media().canonicalPath() + "/" + filename;

    return paths;
}


