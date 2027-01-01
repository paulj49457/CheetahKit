/*
 * SPDX-FileCopyrightText: 2010 Mark Liversedge (liversedge@gmail.com)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _CK_SpecialFields_h
#define _CK_SpecialFields_h
#include "CheetahKit.h"

class QStringListModel;
class RideMetric;

class SpecialFields
{
    Q_DECLARE_TR_FUNCTIONS(SpecialFields)

    public:

        // Singleton pattern
        static SpecialFields& getInstance() {
            static SpecialFields instance;
            return instance;
        }
        SpecialFields(SpecialFields const&) = delete;
        void operator=(SpecialFields const&) = delete;

        void reloadFields();

        bool isUser(const QString&) const;                  // is this a real user defined field?
        bool isSpecial(const QString&) const;               // is this a special field name?
        bool isMetric(const QString&) const;                // is this a metric override?

        QString makeTechName(const QString&) const;         // return a SQL friendly name
        QString metricSymbol(const QString&) const;         // return symbol for user friendly name
        const RideMetric *rideMetric(const QString&) const; // return metric ptr for user friendly name
        QString displayName(const QString&) const;          // return display (localized) name for name
        QString internalName(const QString&) const;         // return internal (english) Name for display

    private:
        SpecialFields();

        QMap<QString, QString> namesmap; // Map Internal (english) name to external (Localized) name
        QSet<QString> specialset; // Internal names of special fields
        QMap<QString, const RideMetric *> metricmap;
};

class SpecialTabs
{
    Q_DECLARE_TR_FUNCTIONS(SpecialTabs)

    public:
        // Singleton pattern
        static SpecialTabs& getInstance() {
            static SpecialTabs instance;
            return instance;
        }
        SpecialTabs(SpecialTabs const&) = delete;
        void operator=(SpecialTabs const&) = delete;

        QString displayName(const QString&) const;       // return display (localized)
        QString internalName(const QString&) const;      // return internal (english)

    private:
        SpecialTabs();

        QMap<QString, QString> namesmap; // Map Internal (english) name to external (Localized) name
};

#endif
