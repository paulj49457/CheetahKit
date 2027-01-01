/*
 * SPDX-FileCopyrightText: 2015 Mark Liversedge (liversedge@gmail.com)
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef PAGES_H
#define PAGES_H
#include "CheetahKit.h"

#include <QtGui>
#include <QLineEdit>
#include <QComboBox>
#include <QGroupBox>
#include <QPushButton>
#include <QTreeWidget>
#include <QTableView>
#include <QModelIndex>
#include <QCheckBox>
#include <QListWidget>
#include <QList>
#include <QFileDialog>
#include <QLabel>
#include <QDateEdit>
#include <QCheckBox>
#include <QValidator>
#include <QGridLayout>
#include <QProgressDialog>
#include <QFontComboBox>
#include "RideMetadata.h"

class QGroupBox;
class QHBoxLayout;
class QVBoxLayout;
class ColorsPage;
class Colors;
class AboutRiderPage;

class GeneralPage : public QWidget
{
    Q_OBJECT

    public:
        GeneralPage(Context *context);
        qint32 saveClicked();

        QComboBox *unitCombo;

    protected slots:
        void ChangeGcRootButton();

    private:
        Context *context;

        QComboBox *langCombo;
        QLineEdit *gcrootDirectory;

        struct {
            int unit;
        } b4;
};

class ColorsPage : public QWidget
{
    Q_OBJECT
    G_OBJECT


    public:
        ColorsPage(QWidget *parent);
        qint32 saveClicked();

    public slots:
        void applyThemeClicked();
        void applyThemeIndex(int index);
        void tabChanged();

        void scaleFont();
        void searchFilter(QString);

        void resetClicked();

    private:

        // General stuff
        QCheckBox *antiAliased;
#ifndef Q_OS_MACOS // they do scrollbars nicely
        QCheckBox *macForms;
        QCheckBox *rideScroll;
        QCheckBox *rideHead;
#endif
        QDoubleSpinBox *lineWidth;

        // Fonts
        QFontComboBox *def;
        QSlider *fontscale;
        QLabel *fonttext;

        // tabbed view between colors and themes
        QTabWidget *colorTab;

        // Colors
        QLineEdit *searchEdit;
        QTreeWidget *colors;
        QTreeWidget *themes;
        const Colors *colorSet;
        QPushButton *applyTheme;

        struct {
            bool alias;
#ifndef Q_OS_MACOS
            bool macForms, scroll, head;
#endif
            double line;
            double fontscale;
            unsigned long fingerprint;
        } b4;
};



#endif
