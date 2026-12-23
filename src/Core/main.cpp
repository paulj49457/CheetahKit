/*
 * Copyright (c) 2006 Sean C. Rhea (srhea@srhea.net)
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

#define VERSION_STRING "1.0"
#define VERSION_LATEST 1001
#include "Context.h"
#include "Athlete.h"
#include "MainWindow.h"
#include "Settings.h"
#include "Colors.h"

#include "EquipmentOverviewItems.h"
#include "EquipmentCache.h"
#include "EquipmentCalculator.h"

#include <QApplication>
#include <QtGui>
#include <QFile>
#include <QMessageBox>
#include <signal.h>


#ifdef GC_WANT_X11
#include <X11/Xlib.h>
#endif

#include <QStandardPaths>

#include <gsl/gsl_errno.h>

#ifdef Q_OS_WIN
#include <QStyleFactory>
#endif

#ifdef Q_CC_MSVC
// 'freopen': This function or variable may be unsafe.
// 'fileno': The POSIX name for this item is deprecated.
// 'dup2': The POSIX name for this item is deprecated.
#pragma warning(disable:4996)
#endif

//
// global application
//
QString gcroot;
QApplication *application;

//
// Trap signals / termination
//
void terminate(int code)
{
    // tidy up static stuff (our globals) that are not tied
    // to a mainwindow instance (which will be deleted on close)
    delete appsettings;
    application->exit();

    // because QT starts a bunch of threads (e.g. reading XcbEvents)
    // calling exit() during startup is a no-no. So we go nuclear and
    // exit without calling the static destructors via _Exit(), unless we did
    // actually open an athlete and start-up proper with app->exec().
    exit(code);
}

//
// redirect stderr to `home'/goldencheetah.log or to the file specified with --debug-file
//
#include <stdio.h>
#include <cstdio>
#include <iostream>

#ifdef WIN32
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif

void nostderr(QString file)
{
    int fd;
    int fd_stderr = 2;
    FILE *fp;

    // On Windows, stderr is not connected to fd_stderr = 2
    // freopen seems the only function available to redirect stderr
    qDebug() << "GoldenCheetah: redirecting log messages (stderr) to file " << file;
    fp = freopen(file.toLocal8Bit(), "w", stderr);
    if (fp == NULL) {
        qDebug() << "GoldenCheetah: cannot redirect stderr, unable to open file " << file;
        return;
    }

    fd = fileno(stderr); 
    if (fd < 0) {
        qDebug() << "GoldenCheetah: invalid handle obtained from stderr " << fd;
        return;
    }

    // We redirect fd_stderr to this new file with dup2(), in case some libraries write fd_stderr.
    // Normally we would close fd right after it is duplicated, but not in this case.
    // Indeed stderr still uses fd. Both fd and fd_stderr may be used interchangeably after dup2().
    int ret = dup2(fd, fd_stderr);
    if (ret < 0) {
        qDebug() << "Goldencheetah: cannot redirect STDERR_FILENO, dup2 failed with return value " << ret;
        return;
    }

    // Synchronize cerr with the new stderr
    std::ios::sync_with_stdio();

#ifdef WIN32
    // Redirect STD_ERROR_HANDLE to the new file   
    HANDLE fileHandle = (HANDLE)_get_osfhandle(fd_stderr);
    if(fileHandle == INVALID_HANDLE_VALUE) qDebug() << "GoldenCheetah: cannot get Win32 HANDLE for stderr";
    
    bool res = SetStdHandle(STD_ERROR_HANDLE, fileHandle);
    if (!res) qDebug() << "GoldenCheetah: cannot redirect STD_ERROR_HANDLE";
#endif
}

int
main(int argc, char *argv[])
{
    int ret=2; // return code from qapplication, default to error

#ifdef Q_OS_WIN
    // On Windows without console, we try to attach to the parent's console
    // and redirect stderr and stdout on success, to have a more Unix-like
    // behavior when launched from cmd or PowerShell.
    if (_fileno(stderr) == -2 && AttachConsole(ATTACH_PARENT_PROCESS )) {
        freopen("CONOUT$", "w", stderr);
        freopen("CONOUT$", "w", stdout);
    }
#endif

    //
    // PROCESS COMMAND LINE SWITCHES
    //

    // snaffle arguments into a stringlist we can play with into sargs
    // and only keep non-switch args in the args string list
    QStringList sargs, args;
    for (int i=0; i<argc; i++) sargs << argv[i];
#ifdef GC_DEBUG
    bool debug = true;
    QString debugFormat = QString("[%{time h:mm:ss.zzz}] %{type} [%{function}]: %{message} (%{file}:%{line})");
#else
    bool debug = false;
    QString debugFormat = QString("[%{time h:mm:ss.zzz}] %{type}: %{message}");
#endif

    // By default, print messages from all categories, but not those from
    // specialised categories like qt.* or gc.* which can be quite verbose
    QString debugRules = QString("*.debug=true;gc.*.debug=false;qt.*.debug=false");
    QString debugFile = QString();

    bool help = false;

    // honour command line switches
    QString arg;
    for(int i = 0; i < sargs.length();) {
        arg = sargs[i];
        i++;

        // help, usage or version requested, basic information
        if (arg == "--help" || arg == "--usage" || arg == "--version") {

            help = true;
            fprintf(stderr, "GoldenCheetah %s (%d)\n", VERSION_STRING, VERSION_LATEST);

        }

        // help or usage requrested, additional information
        if (arg == "--help" || arg == "--usage") {

            fprintf(stderr, "usage: GoldenCheetah directory\n\n");
            fprintf(stderr, "--help or --usage   to print this message and exit\n");
            fprintf(stderr, "--version           to print detailed version information and exit\n");
#ifdef GC_DEBUG
            fprintf(stderr, "--debug             to turn on redirection of messages to goldencheetah.log [debug build]\n");
#else
            fprintf(stderr, "--debug             to direct diagnostic messages to the terminal instead of goldencheetah.log\n");
#endif
            fprintf(stderr, "--debug-file file   to direct diagnostic messages to file\n");
            fprintf(stderr, "--debug-rules \"rules\" to specify which diagnostic messages to output, using the same syntax as QT_LOGGING_RULES\n");
            fprintf(stderr, "--debug-format \"format\" to specify the format of diagnostic messages, using the same syntax as QT_MESSAGE_PATTERN\n");
            fprintf(stderr, "\nSpecify the home folder for the athletes to open on startup\n");
            fprintf(stderr, "The application will exit if no home folder is passed.\n\n");

        // version requested, additional information
        } else if (arg == "--version") {

            QString text = "1.0";
            QByteArray ba = text.toLocal8Bit();
            const char *c_str = ba.data();
            fprintf(stderr, "\n%s\n\n", c_str);

        } else if (arg == "--debug") {

#ifdef GC_DEBUG
            // debug, so don't redirect stderr!
            debug = false;
#else
            debug = true;
#endif
        } else if (arg == "--debug-file" && i < sargs.length()) {
            debugFile = QString(sargs[i]);
            i++;
        } else if (arg == "--debug-format" && i < sargs.length()) {
            debugFormat = QString(sargs[i]);
            i++;
        } else if (arg == "--debug-rules" && i < sargs.length()) {
            debugRules = QString(sargs[i]);
            i++;
        } else {

            // not switches !
            args << arg;
        }
    }

    #if 0 // quick hack to get list of metrics and descriptions
    RideMetricFactory::instance().initialize();

    const RideMetricFactory &factory = RideMetricFactory::instance();
    QHashIterator<QString,RideMetric*> it(factory.metricHash());
    it.toFront();
    while(it.hasNext()) {
        it.next();
        fprintf(stderr, "%s|%s\n",
                it.value()->name().toUtf8().data(),
                it.value()->description().toUtf8().data());
    }
    exit(0);
    #endif

    // help or version printed so just exit now
    if (help) {
        exit(0);
    }

    //
    // INITIALISE ONE TIME OBJECTS
    //
#ifdef GC_WANT_X11
    XInitThreads();
#endif

    // numerous bugs related to autoscaling and opengl that have persisted since Qt5.6 on and off
    // now we support hidpi natively we will unset scaling factors and use our own scaling ratios
#ifdef Q_OS_LINUX
    unsetenv("QT_SCALE_FACTOR");
#endif

    // we don't want program aborts when maths routines don't know
    // what to do. We may add our own error handler later.
    gsl_set_error_handler_off();

    // create the application -- only ever ONE regardless of restarts
    application = new QApplication(argc, argv);

#ifdef Q_OS_WIN
    if (application->style()->name() == "windows11") {
        application->setStyle(QStyleFactory::create("Windows"));
        qDebug()<<"Replacing windows11 by Windows style to avoid a Qt bug";
    }
#endif

    // output colors as configured so we can cut and paste into Colors.cpp
    // uncomment when developers working on theme colors
    //GCColor::dumpColors();

    // get defaults in case need them later
    AppearanceSettings defaults = GSettings::defaultAppearanceSettings();

    // set font family and size
    QFont font;
    font.fromString(appsettings->value(NULL, GC_FONT_DEFAULT, defaults.fontfamily).toString());
    font.setPointSize(defaults.fontpointsize);

    // use the default before taking into account screen size
    baseFont = font;

    // hidpi ratios
    dpiXFactor = defaults.xfactor;
    dpiYFactor = defaults.yfactor;

#ifndef Q_OS_MACOS // not needed on a Mac

    application->setStyleSheet(QString("QPushButton { padding-left: %1px; padding-right: %1px; "
                                       "              padding-top: %2px; padding-bottom: %2px; }"
                                       "QComboBox   { padding-left: %1px; padding-right: %1px; }")
                                       .arg(15*dpiXFactor)
                                       .arg(3*dpiYFactor));

#endif

    // scale up to user scale factor
    double fontscale = appsettings->value(NULL, GC_FONT_SCALE, defaults.fontscale).toDouble();
    font.setPointSizeF(baseFont.pointSizeF() * fontscale);

    // now apply !
    application->setFont(font); // set default font

    // set application wide
    appsettings->setValue(GC_FONT_DEFAULT, font.toString());
    appsettings->setValue(GC_FONT_CHARTLABELS, font.toString());
    appsettings->setValue(GC_FONT_DEFAULT_SIZE, font.pointSizeF());
    appsettings->setValue(GC_FONT_CHARTLABELS_SIZE, font.pointSizeF() * 0.8);


    // lets do what the command line says ...
    QDir home = QDir();
    if (args.count() > 1) { // $ ./GoldenCheetah ~/AthletesHome

        // first parameter is a folder that exists?
        if (QFileInfo(args.at(1)).isDir()) {
            home.cd(args.at(1));
        } else {
            QMessageBox::critical(NULL, "Exiting", QString("Cannot find GoldenCheetah home directory (%1)").arg(args.at(1)));
            terminate(0);
        }       
    } else {
        QMessageBox::critical(NULL, "Exiting", QString("No GoldenCheetah home directory provided"));
        terminate(0);
    }

qDebug() << "home: " << home;

    // set global root directory
    gcroot = home.canonicalPath();
    appsettings->initializeQSettingsGlobal(gcroot);


    // now redirect stderr and set the log filter and format
    if (debugFile != QString()) nostderr(debugFile);
    else if (!debug) nostderr(QString("%1/%2").arg(home.canonicalPath()).arg("goldencheetah.log"));
    qSetMessagePattern(debugFormat);
    QLoggingCategory::setFilterRules(debugRules.replace(";", "\n")); // accept ; as separator like QT_LOGGING_RULES

    // Language setting (default to system locale)
    QVariant lang = appsettings->value(NULL, GC_LANG, QLocale::system().name());

    // install QT Translator to enable QT Dialogs translation
    QTranslator qtTranslator;
    if (!qtTranslator.load("qt_" + lang.toString(), QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        qDebug()<<"Failed to load Qt translator for "<<lang.toString();
    application->installTranslator(&qtTranslator);

    // Load specific translation, try from GCROOT otherwise from binary
    QTranslator gcTranslator;
    QString translation_file = "/gc_" + lang.toString() + ".qm";
    if (gcTranslator.load(gcroot + translation_file))
        qDebug() << "Loaded translation from"+gcroot+translation_file;
    else if (!gcTranslator.load(":translations" + translation_file))
        qDebug()<<"Failed to load GC translator for "<<lang.toString();
    application->installTranslator(&gcTranslator);


    // Now the translator is installed, set default colors with translated names
    GCColor::setupColors();

    // has a default theme been applied (first run) ?
    QString powercolor = appsettings->value(NULL, "COLORPOWER", "").toString();
    if (powercolor == "")  GCColor::applyTheme(defaults.theme);

    // migration
    appsettings->migrateQSettingsSystem(); // colors must be setup before migration can take place, but reading has to be from the migrated ones
    GCColor::readConfig();

    // Initialize metrics once the translator is installed
    RideMetricFactory::instance().initialize();

    // Initialize global registry once the translator is installed
    GcWindowRegistry::initialize();

    // initialize Overview Items once the translator is installed
    EquipmentOverviewItemConfig::registerItems();

    // read equipment xml file
    EquipmentCache::getInstance();

    // register global signals
    EquipmentCalculator::getInstance();

    MainWindow *mainWindow = new MainWindow(home);
    mainWindow->show();

    ret=application->exec();

    // reset QSettings (global & Athlete)
    appsettings->clearGlobal();


    delete application;

    return ret;
}
