/*
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "EquipmentView.h"
#include "Perspectives.h"
#include "MainWindow.h" // for gcroot

Perspective*
EquipmentViewParser::getViewParsersPerspective(const QString& name) const
{
    return new EquipmentPerspective(mainWindow_, name);
}

EquipmentView::EquipmentView(MainWindow *mainWindow, QStackedWidget *controls) :
    AbstractView(mainWindow, internalName, tr("Equipment Management"))
{
    // perspectives are stacked
    pstack = new QStackedWidget(this);

    // the missing link without splitters  :)
    stack->addWidget(pstack);

    // each perspective has a stack of controls
    cstack = new QStackedWidget(this);
    controls->addWidget(cstack);
    controls->setCurrentIndex(0);

    // the dialog box for the chart settings
    chartsettings = new ChartSettings(this, controls);
    chartsettings->setFixedWidth(650);
    chartsettings->setFixedHeight(600);
    chartsettings->hide();

    // load the default single hidden perspective
    restoreState(false);
    loaded = true;
    perspectiveSelected(0);
}

EquipmentView::~EquipmentView()
{
    // No sidebar to delete
}

Perspective*
EquipmentView::getViewsPerspective(const QString& name) const
{
    return new EquipmentPerspective(mainWindow, name);
}

ViewParser*
EquipmentView::getViewParser(bool useDefault) const
{
    return new EquipmentViewParser(mainWindow, useDefault);
}

void
EquipmentView::selectionChanged()
{
    // selects the equipment tab
    if (isSelected()) perspective_->tabSelected(perspective_->currentTab());
}

void
EquipmentView::addChart(GcWinID id)
{
    AbstractView::addChart(id);

    // need to recalculate the equipment cache after a user creates a new Equipment Overview chart.
    GlobalContext::context()->requestEqRecalculation("EquipmentOverviewWindow created");
}

