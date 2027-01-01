/*
 * SPDX-FileCopyrightText: 2011 Mark Liversedge (liversedge@gmail.com)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "QTFullScreen.h"
#include "MainWindow.h"

QTFullScreen::QTFullScreen(MainWindow* mainWindow) : QObject(mainWindow), mainWindow(mainWindow), isFull(false)
{
    // watch for ESC key being hit when in full screen
    mainWindow->installEventFilter(this);
}

bool
QTFullScreen::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == mainWindow && event->type() == QEvent::KeyPress) {
        QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
        // F11 toggle full screen
        if (keyEvent->key() == Qt::Key_F11) {
            toggle();
        } else if (keyEvent->key() == Qt::Key_Escape && isFull) {
            mainWindow->showNormal();
            isFull = false;
        }
    }
    return false; // always pass thru, just in case
}


void
QTFullScreen::toggle()
{
    if (isFull) {
        mainWindow->showNormal();
    } else {
        mainWindow->showFullScreen();
    }
    isFull = !isFull;
}
