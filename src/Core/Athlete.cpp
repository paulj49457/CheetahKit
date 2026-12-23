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

#include "Athlete.h"

#include "MainWindow.h"
#include "Context.h"
#include "Colors.h"
#include "RideMetadata.h"
#include "RideCache.h"
#include "RideMetric.h"
#include "Settings.h"
#include "TimeUtils.h"
#include "Units.h"

Athlete::Athlete(Context *context, const QDir &homeDir)
{
    // athlete name / structured directory
    this->home = new AthleteDirectoryStructure(homeDir);
    this->context = context;
    context->athlete = this;
    cyclist = this->home->root().dirName();

    // make sure that the latest folder structure exists in Athlete Directory -
    // e.g. Cache could be deleted by mistake or empty folders are not copied
    // later GC expects the folders are available

    if (!this->home->subDirsExist()) return;

    // now most dependencies are in get cache
    QEventLoop loop;
    rideCache = new RideCache(context);
    connect(rideCache, SIGNAL(loadComplete()), &loop, SLOT(quit()));
    connect(rideCache, SIGNAL(loadComplete()), this, SLOT(loadComplete()));

    // block on load complete to allow mainwindow ready to get ready, and load
    // each of the athletes in turn for splash window display.
    if (context->mainWindow->isStarting()) {
        loop.exec();
    }
}

void
Athlete::loadComplete()
{
    // trap signals
    connect(context, SIGNAL(configChanged(qint32)), this, SLOT(configChanged(qint32)));

    // done, tell main window
    context->notifyLoadCompleted(cyclist, context);
}

void
Athlete::close()
{
    // let everyone know we're going
    context->notifyAthleteClose(cyclist, context);
}

Athlete::~Athlete()
{
    // close the ride cache down first
    delete rideCache;
}

void Athlete::selectRideFile(QString)
{

}

void
Athlete::addRide(QString, bool, bool, bool, bool)
{

}

void
Athlete::removeCurrentRide()
{

}


void
Athlete::checkCPX(RideItem*)
{

}

void
Athlete::configChanged(qint32)
{
}

void
Athlete::importFilesWhenOpeningAthlete() {

}


AthleteDirectoryStructure::AthleteDirectoryStructure(const QDir home){

    myhome = home;

    athlete_activities = "activities";
    athlete_tmp_activities = "tempActivities";
    athlete_imports = "imports";
    athlete_records = "records";
    athlete_downloads = "downloads";
    athlete_fileBackup = "bak";
    athlete_config = "config";
    athlete_cache = "cache";
    athlete_calendar = "calendar";
    athlete_workouts = "workouts";
    athlete_temp = "temp";
    athlete_logs = "logs";
    athlete_quarantine = "quarantine";
    athlete_planned = "planned";
    athlete_snippets = "snippets";
    athlete_media = "media";

}

AthleteDirectoryStructure::~AthleteDirectoryStructure() {

    myhome = QDir();

}

void
AthleteDirectoryStructure::createAllSubdirs() {

    myhome.mkdir(athlete_activities);
    myhome.mkdir(athlete_tmp_activities);
    myhome.mkdir(athlete_imports);
    myhome.mkdir(athlete_records);
    myhome.mkdir(athlete_downloads);
    myhome.mkdir(athlete_fileBackup);
    myhome.mkdir(athlete_config);
    myhome.mkdir(athlete_cache);
    myhome.mkdir(athlete_calendar);
    myhome.mkdir(athlete_workouts);
    myhome.mkdir(athlete_logs);
    myhome.mkdir(athlete_temp);
    myhome.mkdir(athlete_quarantine);
    myhome.mkdir(athlete_planned);
    myhome.mkdir(athlete_snippets);
    myhome.mkdir(athlete_media);

}

bool
AthleteDirectoryStructure::subDirsExist() {

    return (activities().exists() &&
            tmpActivities().exists() &&
            imports().exists() &&
            records().exists() &&
            downloads().exists() &&
            fileBackup().exists() &&
            config().exists() &&
            cache().exists() &&
            calendar().exists() &&
            workouts().exists() &&
            logs().exists() &&
            temp().exists() &&
            quarantine().exists()&&
            planned().exists() &&
            snippets().exists() &&
            media().exists()
            );
}

bool
AthleteDirectoryStructure::upgradedDirectoriesHaveData() {

   return false;
}


