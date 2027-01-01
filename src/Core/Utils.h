/*
 * SPDX-FileCopyrightText: Mark Liversedge (liversedge@gmail.com)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _CK_Utils_h
#define _CK_Utils_h

// Common shared utility functions
#include <QtGui>
#include <QVector>
#include <QDate>
#include <QIcon>
#include <math.h>

#ifdef WIN32
#define PATHSEP ";"
#else
#define PATHSEP ":"
#endif
class QString;
class QColor;

#define CK_SMOOTH_FORWARD 0
#define CK_SMOOTH_BACKWARD 1
#define CK_SMOOTH_CENTERED 2

namespace Utils
{
    bool parseRideFileName(const QString &name, QDateTime *dt);

    QIcon iconFromPNG(QString filename);
    QIcon iconFromPNG(QString filename, QSize size);

    QString xmlprotect(const QString &string);
    QString unprotect(const QString &buffer);
    QString quoteEscape(const QString &string); // escape quotes (" -> \", \" -> \", \\" -> \\\", ...)
    QString unescape(const QString &string); // simple string unescaping, used in datafilters
    QString jsonprotect(const QString &buffer);
    QString jsonunprotect(const QString &buffer);
    QString jsonprotect2(const QString &buffer); // internal use- encodes / and " as :sl: :qu:
    QString jsonunprotect2(const QString &buffer); // internal use- encodes / and " as :sl: :qu:
    QString csvprotect(const QString &buffer, QChar sep);
    QStringList searchPath(QString path, QString binary, bool isexec=true);
    QString removeDP(QString);
    double number(QString);
    QVector<int> rank(QVector<double>&, bool ascending=false);
    QVector<int> argsort(QVector<double>&, bool ascending=false);
    QVector<int> argsort(QVector<QString>&v, bool ascending=false);
    QVector<int> arguniq(QVector<double> &v);
    QVector<int> arguniq(QVector<QString> &v);
    QVector<double> smooth_sma(QVector<double>&, int pos, int window, int sample=1);
    QVector<double> sample(QVector<double>&, int sample); // plain sampling nth sample
    QVector<double> smooth_ewma(QVector<double>&, double alpha);

    // heatmaps
    double heat(double min, double max, double value); // return value normalised between 0-1 for min/max
    QColor heatcolor(double value);                    // return color hear for value between 0 and 1

    // media
    bool isImage(QString);

    // used std::sort, std::lower_bound et al
    struct comparedouble { bool operator()(const double p1, const double p2) { return p1 < p2; } };
    struct compareqstring { bool operator()(const QString p1, const QString p2) { return p1 < p2; } };

    bool doubledescend(const double &s1, const double &s2);
    bool doubleascend(const double &s1, const double &s2);

    bool qstringdescend(const QString &s1, const QString &s2);
    bool qstringascend(const QString &s1, const QString &s2);

    double myisinf(double x);
    double myisnan(double x);
};

#endif
