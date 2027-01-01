/*
 * SPDX-FileCopyrightText: 2014 Mark Liversedge (liversedge@gmail.com)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _RideDB_h
#define _RideDB_h
#include "CheetahKit.h"

#include "Context.h"
#include "Athlete.h"
#include "RideItem.h"
#include "RideCache.h"
#include <stdio.h>
#include <QDebug>
#include <QString>

#define DATETIME_FORMAT "yyyy/MM/dd hh:mm:ss' UTC'"

// change history
// version  date       who                     what
// 1.0      Dec 2014   Mark Liversedge         initial version
// 1.1      12 Dec 14  Mark Liversedge         added color, isRun and present
// 1.2      03 May 15  Mark Liversedge         added intervals, samples bool and metric <> 0
// 1.3      27 Jun 15  Mark Liversedge         rationalised all the discovery intervals
// 1.4       5 Sep 15  Mark Liversedge         overrides_ in RideItem
// 1.5      15 Dec 15  Mark Liversedge         zone ranges added as part of metric compute() refactor
// 1.6      16 Jul 16  Mark Liversedge         xdata added
// 1.7      20 Feb 17  Mark Liversedge         Metric count (if nonzero) added
// 1.8      22 Feb 17  Mark Liversedge         Metric stdmean() stdvariance() added
// 1.9      29 Jul 18  Mark Liversedge         Mark intervals as performance tests
// 2.0      04 Apr 20  Ale Martinez            sport replaces isRun and isSwim

#define RIDEDB_VERSION "2.0"

class APIWebService;
class HttpResponse;
class HttpRequest;

// using context (we are reentrant)
struct RideDBContext {

    // athlete folder name
    QString folder;

    // either reading a cache or providing an api ...
    RideCache *cache;
    Context *context;

    // api parms
    APIWebService *api;
    HttpRequest *request;
    HttpResponse *response;

    // the scanner
    void *scanner;

    // Set during parser processing, using same
    // naming conventions as yacc/lex -p
    RideItem item;

    // term state data is held in these variables
    QString JsonString;
    QStringList JsonStringList;
    QString key, value, count;
    QStringList errors;

    // is cache/rideDB.json an older version ?
    bool old;
    int loading;

    // tracks the last progress update sent
    double lastProgressUpdate;
};

#endif

