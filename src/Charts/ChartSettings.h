/*
 * SPDX-FileCopyrightText: 2012 Mark Liversedge (liversedge@gmal.com)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "CheetahKit.h"
#include <QDialog>
#include <QPushButton>
#include <QCloseEvent>

#ifndef CK_ChartSettings_h
#define CK_ChartSettings_h

class ChartSettings : public QDialog 
{
        Q_OBJECT
        G_OBJECT

    public:
        ChartSettings(QWidget *parent, QWidget *contents);
        void closeEvent(QCloseEvent* event);

    public slots:
        void reject();

    private:
        QPushButton *btnOK;

    private slots:
        void on_btnOK_clicked();
};
#endif
