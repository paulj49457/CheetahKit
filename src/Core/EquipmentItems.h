/*
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _CK_EqItems_h
#define _CK_EqItems_h 1

#include <QDate>
#include <QUuid>
#include <QMutex>
#include <QMap>
#include <QTextStream>
#include <QXmlStreamReader>
#include <QJsonObject>
#include <memory> // Atomics

static const QColor ITEM_WARNING_COLOR = QColor(255, 170, 0);
static const uint64_t EQ_DECIMAL_PRECISION = 1;

class EqTimeWindow
{
    public:
        EqTimeWindow();
        EqTimeWindow(const QString& eqLinkName);
        EqTimeWindow(const QString& eqLinkName, bool startSet, const QDate& startDate, bool endSet, const QDate& endDate);

        QString eqLinkName() const { return eqLinkName_; }

        bool startSet_, endSet_;
        QDate startDate_, endDate_;

        void reset();
        bool isWithin(const QDate& actDate) const;
        bool rangeIsValid() const;
        bool eqLinkIsCompleterVal() const { return eqLinkIsCompleterVal_; }

    private:

        QString eqLinkName_;
        bool eqLinkIsCompleterVal_;
};

enum class EqItemType { EQ_NOT_SET, EQ_ITEM, EQ_SUMMARY, EQ_NOTES, EQ_HISTORY };

class AbstractEqItem : public QObject
{
    public:

        virtual ~AbstractEqItem() {}

        virtual void startOfCalculation() {}
        virtual void endOfCalculation() {}
        virtual void unitsChanged() {}

        virtual bool itemWarning() const { return false; };

        EqItemType getEquipmentType() const { return equipmentType_; }
        const QUuid& getEquipmentRef() const { return equipmentRef_; }

        virtual void addActivity(const QStringList& /* rideEqLinkNameList */, const QDate& /* activityDate */,
                                double /* rideDistance */, double /* rideElevation */, uint64_t /* rideTimeInSecs */) {}

        virtual bool parseXml(uint32_t version, QXmlStreamReader& reader) = 0;
        virtual void writeXml(uint32_t version, QTextStream& xmlOut) const;

        QString xmlChartName_;
        QString xmlTileName_;

    protected:

        // Hide constructor to create an Abstract class
        AbstractEqItem(const QUuid& equipmentRef, const QString& xmlChartName, const QString& xmlTileName, EqItemType equipmentType);

        const EqItemType equipmentType_;
        const QUuid equipmentRef_;
};

class EqItem : public AbstractEqItem
{
    public:

        // create using existing Uuid
        EqItem(const QUuid& equipmentRef, const QString& xmlChartName = QString(""), const QString& xmlTileName = QString(""));

        // clone EqItem, with new Uuid
        EqItem(const EqItem& toCopy);

        virtual ~EqItem() {}

        // equipment use time windows
        bool isWithin(const QDate& actDate) const;
        bool isWithin(const QStringList& rideEqLinkNameList, const QDate& actDate) const;
        bool rangeIsValid() const;
        bool allEqLinkNamesCompleterVals() const;

        // equipment wear status
        bool overDistance() const { return ((repDistance_ !=0) && (totalDistance_ > repDistance_)); }
        bool overElevation() const { return ((repElevation_ !=0) && (totalElevation_ > repElevation_)); }
        bool overDate() const { return (repDateSet_ && (QDate::currentDate() > repDate_)); }
        bool itemWarning() const override { return !rangeIsValid() || !allEqLinkNamesCompleterVals() || overDistance() || overElevation() || overDate(); }

        void unitsChanged() override;
        void sortEqLinkUseWindows();

        void startOfCalculation() override;
        void endOfCalculation() override;
        void addActivity(const QStringList& rideEqLinkNameList, const QDate& actDate,
                        double rideDistance, double rideElevation, uint64_t rideTimeInSecs) override;

        // set and get primary state
        void setNonCKDistance(double nonCKDistance);
        double getNonCKDistance() const { return nonCKDistance_; }
        void setNonCKElevation(double nonCKElevation);
        double getNonCKElevation() const { return nonCKElevation_; }
        void setRepDistance(double repDistance) { repDistance_ = repDistance; }
        double getRepDistance() const { return repDistance_; }
        void setRepElevation(double repElevation) { repElevation_ = repElevation; }
        double getRepElevation() const { return repElevation_; }

        void setRepDateSet(bool repDateSet) { repDateSet_ = repDateSet; }
        bool getRepDateSet() const { return repDateSet_; }
        void setRepDate(const QDate& repDate) { repDate_ = repDate; }
        QDate getRepDate() const { return repDate_; }

        void setDisplayTotalDistance(bool displayTotalDistance) { displayTotalDistance_ = displayTotalDistance; }       
        bool displayTotalDistance() const { return displayTotalDistance_; }

        void clearEqTimeWindows() { eqLinkUseList_.clear(); }
        void addEqTimeWindow(const EqTimeWindow& eqLinkUse) { eqLinkUseList_.push_back(eqLinkUse); }
        const QVector<EqTimeWindow>& getEqTimeWindows() const { return eqLinkUseList_; }

        // get derived state
        double getCKDistance() const { return gcDistance_.load(); }
        double getTotalDistance() const { return totalDistance_.load(); }
        double getCKElevation() const { return gcElevation_.load(); }
        double getTotalElevation() const { return totalElevation_.load(); }
        uint64_t getNumActivities() const { return activities_.load(); }
        uint64_t getActivityTimeInSecs() const { return activityTimeInSecs_.load(); }
 
        bool parseXml(uint32_t version, QXmlStreamReader& reader) override;
        void writeXml(uint32_t version, QTextStream& xmlOut) const override;

        // primary state
        QString notes_;

    private:

        void resetDerived();

        // primary state
        bool displayTotalDistance_;
        double nonCKDistance_;
        double nonCKElevation_;
        double repDistance_;
        double repElevation_;
        bool repDateSet_;
        QDate repDate_;
        QVector<EqTimeWindow> eqLinkUseList_;

        // derived state
        std::atomic<uint64_t> activities_;
        std::atomic<uint64_t> activityTimeInSecs_;
        std::atomic<double> gcDistance_;
        std::atomic<double> totalDistance_;
        std::atomic<double> gcElevation_;
        std::atomic<double> totalElevation_;

};

class EqSummary : public AbstractEqItem
{
    public:

        // create using existing Uuid
        EqSummary(const QUuid& equipmentRef, const QString& xmlChartName = QString(""), const QString& xmlTileName = QString(""));

        // clone EqSummary, with new Uuid
        EqSummary(const EqSummary& toCopy);

        virtual ~EqSummary() {}

        void startOfCalculation() override;
        void endOfCalculation() override;
        void addActivity(const QStringList& rideEqLinkNameList, const QDate& actDate,
                        double rideDistance, double rideElevation, uint64_t rideTimeInSecs) override;

        void setEqLinkName(const QString& eqLinkName);
        QString getEqLinkName() const { return eqLinkName_; }
        bool eqLinkIsCompleterVal() const { return eqLinkIsCompleterVal_; }

        // get derived state
        uint64_t getEqLinkTotalTimeInSecs() const { return eqLinkTotalTimeInSecs_.load(); }
        uint64_t getEqLinkNumActivities() const { return eqLinkNumActivities_.load(); }
        double getEqLinkTotalDistance() const { return eqLinkTotalDistance_.load(); }
        double getEqLinkTotalElevation() const { return eqLinkTotalElevation_.load(); }

        const QDate& getEqLinkEarliestDate() const { return eqLinkEarliestDate_; }
        const QDate& getEqLinkLatestDate() const { return eqLinkLatestDate_; }

        bool parseXml(uint32_t version, QXmlStreamReader& reader) override;
        void writeXml(uint32_t version, QTextStream& xmlOut) const override;

    private:

        void resetDerived();

        // primary state
        QString eqLinkName_;
        bool eqLinkIsCompleterVal_;

        // derived state
        std::atomic<uint64_t> eqLinkTotalTimeInSecs_;
        std::atomic<uint64_t> eqLinkNumActivities_;
        std::atomic<double> eqLinkTotalDistance_;
        std::atomic<double> eqLinkTotalElevation_;

        QMutex activityMutex_;
        QDate eqLinkEarliestDate_, eqLinkLatestDate_;

        // calculation temporary values
        QDate calc_eqLinkEarliestDate_, calc_eqLinkLatestDate_;

};

class EqHistoryEntry
{
    public:
        EqHistoryEntry();
        EqHistoryEntry(const QDate& date, const QString& text);
        EqHistoryEntry(const EqHistoryEntry& toCopy);

        void reset();

        QDate date_;
        QString text_;
};

class EqHistory : public AbstractEqItem
{
    public:

        // create using existing Uuid
        EqHistory(const QUuid& equipmentRef, const QString& xmlChartName = QString(""), const QString& xmlTileName = QString(""));

        // clone EqHistory, with new Uuid
        EqHistory(const EqHistory& toCopy);

        void sortHistoryEntries();

        virtual ~EqHistory() {}

        bool parseXml(uint32_t version, QXmlStreamReader& reader) override;
        void writeXml(uint32_t version, QTextStream& xmlOut) const override;

        bool sortMostRecentFirst_;
        QVector<EqHistoryEntry> eqHistoryList_;

    private:

};

class EqNotes : public AbstractEqItem
{
    public:

        // create using existing Uuid
        EqNotes(const QUuid& equipmentRef, const QString& xmlChartName = QString(""), const QString& xmlTileName = QString(""));

        // clone EqNotes, with new Uuid
        EqNotes(const EqNotes& toCopy);

        bool parseXml(uint32_t version, QXmlStreamReader& reader) override;
        void writeXml(uint32_t version, QTextStream& xmlOut) const override;

        virtual ~EqNotes() {}

        QString notes_;

    private:

};

#endif // _CK_EqItems_h
