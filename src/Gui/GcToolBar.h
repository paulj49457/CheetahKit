/*
 * SPDX-FileCopyrightText: 2011 Mark Liversedge (liversedge@gmail.com)
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _CK_GcToolBar_h
#define _CK_GcToolBar_h 1

#include <QtGui>
#include <QList>
#include <QAction>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include "Colors.h"

class GcToolBar : public QWidget
{
    Q_OBJECT

public:

    GcToolBar(QWidget *parent);

public slots:
    void paintEvent (QPaintEvent *event);
    void addWidget(QWidget *); // any widget but doesn't toggle selection
    void addStretch();

private:
    QHBoxLayout *layout;
    void paintBackground(QPaintEvent *);
};

// handy spacer
class Spacer : public QWidget
{
public:
    Spacer(QWidget *parent) : QWidget(parent) {
        QSizePolicy sizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        setSizePolicy(sizePolicy);
    }
    QSize sizeHint() const { return QSize(40*dpiXFactor, 1); }
};

#endif
