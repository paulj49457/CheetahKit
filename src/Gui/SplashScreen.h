/*
 * SPDX-FileCopyrightText: 2024 Joachim Kohlhammer (joachim.kohlhammer@gmx.de)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef SPLASHSCREEN_H
#define SPLASHSCREEN_H

#include <QSplashScreen>
#include <QLabel>


class SplashScreen : public QSplashScreen
{
    Q_OBJECT

public:
    SplashScreen();
    virtual ~SplashScreen();

public slots:
    void showMessage(const QString &msg);
    void clearMessage();

private:
    QLabel *msgLabel;
};

#endif
