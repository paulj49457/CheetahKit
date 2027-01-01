/*
 * SPDX-FileCopyrightText: 2025 Paul Johnson (paulj49457@gmail.com)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _CK_Perspectives_h
#define _CK_Perspectives_h 1

#include "Perspective.h"

class EquipmentPerspective : public Perspective {

    Q_OBJECT

    public:
        EquipmentPerspective(MainWindow *mainWindow, const QString& title);

        GcViewType viewType() const override { return GcViewType::VIEW_EQUIPMENT; }
        QString viewsInternalName() const override;

        void configChanged(qint32) override;
        void showControls() override;

        // Don't want the base class behaviour for these...
        bool relevant(RideItem*) const override { return false; }
        bool setExpression(const QString&) override { return false; }
        void setTrainSwitch(int) override {}

    protected slots:

        void eqRecalculationComplete();

    protected:
        GcChartWindow* getNewGcWindow(GcWinID type) const override;
        ViewParser* getViewParser(bool useDefault) const override;

    private:
        MainWindow *mainWindow_;
};


#endif // _CK_Perspectives_h
