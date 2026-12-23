/*
 * Copyright (c) 2013 Mark Liversedge (liversedge@gmail.com)
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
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

#ifndef ABOUTDIALOG_H
#define ABOUTDIALOG_H
#include "CheetahKit.h"

#include "Pages.h"
#include <QDialog>

class Context;
class AboutPage;
class VersionPage;
class ConfigPage;
class ContributorsPage;

class AboutDialog: public QDialog
{
    Q_OBJECT
    G_OBJECT

    public:
        AboutDialog(Context *context);

    private:
        Context *context;

        AboutPage *aboutPage;
        VersionPage *versionPage;
        ContributorsPage *contributorsPage;

        QTabWidget *tabWidget;
        QVBoxLayout *mainLayout;
};


class AboutPage : public QWidget
{
    Q_OBJECT
    G_OBJECT


    public:
        AboutPage(Context *context);

    private:
        Context *context;
};

class VersionPage : public QWidget
{
    Q_OBJECT
    G_OBJECT


    public:
        VersionPage(Context *context);

    private:
        Context *context;
};

class ContributorsPage : public QWidget
{
    Q_OBJECT
    G_OBJECT


    public:
        ContributorsPage(Context *context);

    private:
        Context *context;

};


#endif // ABOUTDIALOG_H
