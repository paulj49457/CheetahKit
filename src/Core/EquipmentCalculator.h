/*
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _CK_EquipmentCalculator_h
#define _CK_EquipmentCalculator_h 1

#include "Context.h"
#include "EquipmentItems.h"

#include <chrono>

class EquipmentCalculator;

class EquipCalculationThread : public QThread
{
    public:
        EquipCalculationThread(EquipmentCalculator* equipCalculator) : eqCalculator_(equipCalculator) {}

    protected:

        // recalculate distances
        virtual void run() override;

    private:
        EquipmentCalculator* eqCalculator_;
};

class EquipmentCalculator : public QObject
{
    Q_OBJECT

    public:

        // Singleton pattern
        static EquipmentCalculator& getInstance() {
            static EquipmentCalculator instance;
            return instance;
        }
        ~EquipmentCalculator();

        EquipmentCalculator(EquipmentCalculator const&) = delete;
        void operator=(EquipmentCalculator const&) = delete;

        void initialise(MainWindow* mainWindow);

        // mechanism to disabled calculations during CK shutdown.
        void disableCalculations(bool disableCalculations);

        const QVector<AbstractEqItem*>& itemWarnings() const { return itemWarnings_; }

    protected slots:

        // Global context signal handlers
        void configChanged(qint32 cfg);
        void eqRecalculation(const QString& reason);
        void eqItemRecalculation(const QUuid& equipmentRef, const QString& reason);
        void eqRecalculationComplete();

        // Context signal handlers
        void athleteLoadDone(QString folder, Context* context);
        void athleteloadCompleted(QString folder, Context* context);
        void autoImportCompleted();
        void refreshEnd();

    private:
        EquipmentCalculator();

        friend class ::EquipCalculationThread;

        bool calculationInProgress(const QString& reason);
        void recalculateCache(const QString& reason);
        void checkRide(RideItem* rideItem);
        RideItem* getNextRide();
        void threadCompleted(EquipCalculationThread* thread);

        // Equipment recalculation
        QMutex updateMutex_;
        QVector<EquipCalculationThread*> recalculationThreads_;
        QVector<RideItem*> rideItemList_;

        std::atomic<bool> calculationsDisabled_;
        std::atomic<int> eqCalculationInProgress_;
        QVector<AbstractEqItem*> allAbsEqItems_;

        uint32_t threadsUsed_;
        uint32_t numActivities_;
        std::chrono::time_point<std::chrono::high_resolution_clock> startTime_;

        QVector<AbstractEqItem*> itemWarnings_;

        MainWindow* mainWindow_;
};

#endif // _CK_EquipmentCalculator_h
