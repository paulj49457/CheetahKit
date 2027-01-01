/*
 * SPDX-FileCopyrightText: 2020 Mark Liversedge (liversedge@gmail.com)
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _CK_OverviewWindow_h
#define _CK_OverviewWindow_h 1

// basics
#include "CheetahKit.h"
#include "Settings.h"
#include "Units.h"
#include "Colors.h"
#include "Context.h"
#include "Athlete.h"
#include "RideItem.h"
#include "RideMetric.h"
#include <QSpinBox>

#include "ChartSpace.h"
#include "OverviewItems.h"
#include "AddTileWizard.h"

class OverviewWindow : public GcChartWindow
{
    Q_OBJECT

    Q_PROPERTY(QString config READ getConfiguration WRITE setConfiguration USER true)
    Q_PROPERTY(int minimumColumns READ minimumColumns WRITE setMinimumColumns USER true)

    public:

        // used by children
        Context *context;

    public slots:

        // get/set config
        QString getConfiguration() const;
        void setConfiguration(QString x);

        int minimumColumns() const { return mincolsEdit->value(); }
        void setMinimumColumns(int x) { if (x>0 && x< 11) {mincolsEdit->setValue(x); space->setMinimumColumns(x); }}

        // add a tile to the window
        virtual ChartSpaceItem* addTile();
        void settings();

        // config item requested
        virtual void configItem(ChartSpaceItem *item, QPoint pos) = 0;

        const ChartSpace* getSpace() const { return space; };

    protected:

        // Hide constructor to create an Abstract class
        OverviewWindow(Context* context, MainWindow *mainWindow, OverviewScope scope, bool blank);

        // Support optional derived window behaviour
        virtual void tileAddedNotication(ChartSpaceItem* /* added */) {}
        virtual void importChartNotification(ChartSpaceItem* /* add */) {}

        // Support derived window behaviour
        virtual QString getChartSource() const = 0;
        virtual GcWindowTypes::gcwinid getWindowType() const = 0;
        virtual AddTileWizard* getTileWizard(ChartSpaceItem* &added) const = 0;

        // Support additional tile types in derived classes for get/set tile config.
        virtual void getTileConfig(ChartSpaceItem* item, QString& config) const;
        virtual ChartSpaceItem* setTileConfig(const QJsonObject& obj, int type, const QString& name,
                                   const QString& datafilter, int order, int column,
                                   int span, int deep) const;

        ChartSpace* space;
        QFormLayout *formlayout;

    private:

        // gui setup
        bool configured;
        bool blank;

        QSpinBox *mincolsEdit;
};

class OverviewConfigDialog : public QDialog
{
    Q_OBJECT

    public:

        ~OverviewConfigDialog();

    public slots:

        virtual void removeItem();
        void exportUserChart();
        void close();

    protected:

        // Hide constructor to create an Abstract class
        OverviewConfigDialog(ChartSpaceItem*, QPoint pos);

        void showEvent(QShowEvent*) override;

        // Support optional derived config dialog behaviour
        virtual void updateItemNotification() {};

        // Support derived config dialog behaviour
        virtual QString getViewForExport() const = 0;
        virtual int getTypeForExport() const = 0;

        ChartSpaceItemDetail itemDetail;
        ChartSpaceItem* item;

    private:
        QPoint pos;
        QVBoxLayout *main;
        QPushButton *remove, *ok, *exp;
};

#endif // _CK_OverviewWindow_h
