/*
 * SPDX-FileCopyrightText: 2020 Mark Liversedge (liversedge@gmail.com)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _AddTileWizard_h
#define _AddTileWizard_h

#include "CheetahKit.h"
#include "Context.h"
#include "ChartSpace.h"

#include <QWizard>

class AddTileWizard : public QWizard
{
    Q_OBJECT

public:

    AddTileWizard(ChartSpace *space, OverviewScope scope, ChartSpaceItem * &added);
    QSize sizeHint() const { return QSize(600,650); }

    bool done; // have we finished?

    // what type of chart
    int type;
    OverviewScope scope;

    // add here
    ChartSpace *space;
    struct ChartSpaceItemDetail detail;

    // creating
    ChartSpaceItem *item;
    QWidget *config;

    // tell overview what we did
    ChartSpaceItem * &added;

};

class AddTileType : public QWizardPage
{
    Q_OBJECT

    public:
        AddTileType(AddTileWizard *);
        void initializePage();
        bool validate() const { return false; }
        bool isComplete() const { return false; }
        int nextId() const { return 2; };

    public slots:
        void clicked(int);

    private:
        AddTileWizard *wizard;
        QSignalMapper *mapper;
        QWidget *buttons;
        QVBoxLayout *buttonlayout;
        QScrollArea *scrollarea;
};


class AddTileConfig : public QWizardPage
{
    Q_OBJECT

    public:
        AddTileConfig(AddTileWizard *);
        ~AddTileConfig(); // spare the item's config widget when we die
        void initializePage();
        bool validate() const { return true; }
        bool isComplete() const { return true; }
        bool validatePage();
        int nextId() const { return 03; };

    public slots:

    private:
        AddTileWizard *wizard;
        QVBoxLayout *main;
};


class AddTileFinal : public QWizardPage
{
    Q_OBJECT

    public:
        AddTileFinal(AddTileWizard *);
        void initializePage();
        bool validatePage();
        bool isCommitPage() { return true; }

    private:
        AddTileWizard *wizard;

};

#endif // _AddTileWizard_h
