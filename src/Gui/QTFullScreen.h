/*
 * SPDX-FileCopyrightText: 2011 Mark Liversedge (liversedge@gmail.com)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */


#ifndef _CK_QTFullScreen_h
#define _CK_QTFullScreen_h 1

// QT stuff etc
#include <QtGui>

class MainWindow;
class QTFullScreen : public QObject
{
    Q_OBJECT

    public:

        QTFullScreen(MainWindow* mainWindow);

        // found in the supplied directory
        void toggle();

    public slots:
        bool eventFilter(QObject *obj, QEvent *event);

    private:
        MainWindow* const mainWindow;
        bool isFull;
};

#endif // _CK_QTFullScreen_h
