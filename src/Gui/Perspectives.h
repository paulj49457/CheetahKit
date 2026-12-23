/*
 * Copyright (c) 2025 Paul Johnson (paulj49457@gmail.com)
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

#ifndef _GC_Perspectives_h
#define _GC_Perspectives_h 1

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


#endif // _GC_Perspectives_h
