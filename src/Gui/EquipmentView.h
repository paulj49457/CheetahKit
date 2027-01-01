/*
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _CK_EquipmentView_h
#define _CK_EquipmentView_h 1

#include "AbstractView.h"

class EquipmentViewParser : public ViewParser {

    public:
        EquipmentViewParser(MainWindow *mainWindow, bool useDefault) : ViewParser(nullptr, mainWindow, useDefault), mainWindow_(mainWindow) {}

    protected:
        Perspective* getViewParsersPerspective(const QString& name) const override;

    private:
        MainWindow *mainWindow_;
};

class EquipmentView : public AbstractView
{  
    Q_OBJECT

    public:

        EquipmentView(MainWindow *mainWindow, QStackedWidget *controls);
        ~EquipmentView();

        // the view's user name must be translated for display
        static constexpr const char* userName = "Equipment";
        QString viewsUserName() const override { return userName; }

        static constexpr const char* internalName = "equipment";
        QString viewsInternalName() const override { return internalName; }

        GcViewType viewType() const override { return GcViewType::VIEW_EQUIPMENT; }

        // Need to modify the behaviour
        virtual void selectionChanged() override;

        // Don't want the base class behaviour for these...
        void notifyViewStateRestored() override {}
        void resetLayout(QComboBox *) override {}

    public slots:

        void addChart(GcWinID id) override;

    protected:

        Perspective* getViewsPerspective(const QString& name) const override;
        ViewParser* getViewParser(bool useDefault) const override;

    private:
};

#endif // _CK_EquipmentView_h
