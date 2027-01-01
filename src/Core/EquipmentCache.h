/*
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _CK_EquipmentCache_h
#define _CK_EquipmentCache_h 1

#include "EquipmentItems.h"

#include <QMap>
#include <QUuid>
#include <QXmlStreamReader>
#include <QFileInfo>
#include <QVector>

class EquipmentCache : public QObject
{
    public:

        // Singleton pattern
        static EquipmentCache& getInstance() {
            static EquipmentCache instance;
            return instance;
        }
        ~EquipmentCache();

        EquipmentCache(EquipmentCache const&) = delete;
        void operator=(EquipmentCache const&) = delete;

        AbstractEqItem* getEquipment(const QUuid& equipmentRef);
        AbstractEqItem* createEquipment(const QUuid& equipmentRef, const QString& xmlChartName, const QString& xmlTileName, EqItemType equipmentType);
        AbstractEqItem* cloneEquipment(const QUuid& equipmentRef);
        bool deleteEquipment(const QUuid& equipmentRef);

        void writeXml() const;

        const QMap<QUuid, AbstractEqItem*>& getMap() { return allEqItems_; }

    private:
        EquipmentCache();

        bool readXml();

        const QFileInfo eqXMLDataFile_;
        QVector<QUuid> garbageItems_;
        QMap<QUuid, AbstractEqItem*> allEqItems_;
};

#endif // _CK_EquipmentCache_h