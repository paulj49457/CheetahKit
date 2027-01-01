/*
 * SPDX-FileCopyrightText: 2010 Mark Liversedge (liversedge@gmail.com)
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _CK_ColorButton_h
#define _CK_ColorButton_h 1
#include "CheetahKit.h"
#include "Colors.h"

#include <QPushButton>
#include <QDialog>
#include <QColor>

// color chooser that also supports the standard colors (CPLOTMARKER, CPOWER)
// and returns them as a QColor(1,1,1,<int>) where <int> is the color number
// .e.g CPOWER is 18, see below for full list
class ColorButton : public QPushButton
{
    Q_OBJECT
    G_OBJECT


    public:
        ColorButton(QWidget *parent, QString, QColor, bool gc=false, bool ignore=false);

        void setColor(QColor);
        QColor getColor() { return color; }
        QString getName() { return name; }
        void setSelectAll(bool x) { all=x; }

    public slots:
        void clicked();

    signals:
        void colorChosen(QColor);

    protected:
        bool gc;
        bool all;
        QColor color;
        QString name;
};

class QColorDialog;
class QTabWidget;
class QBoxLayout;
class QTreeWidget;
class QSignalMapper;
class QLineEdit;
class CKolorDialog : public QDialog
{
    Q_OBJECT
    G_OBJECT

    public:
        // main constructor
        CKolorDialog(QColor selected, QWidget *parent, bool all);
        QColor returned() { return returning; }

        // User entry point- opens a dialog gets the answer
        // and returns, intended as a drop in replacement for
        // the standard dialog QColorDialog::getColor() method
        //
        // It differs in so much that it will return a color encoded
        // 1,1,x for CK colors configured in preferences
        // where 1,1,1 is the marker color for historic reasons
        // all other cases can be passed to the CKolor() macro
        // to convert from the CK color settings (set in appearances)
        //
        // or just r,g,b for normal colors (meaning that: 1,1,x is never a possible color)
        //
        static QColor getColor(QColor color, bool all=false);

    public slots:

        // search filter
        void searchFilter(QString);            // sets rows hidden if they are not found

        // trap buttons
        void cancelClicked();           // return what we got passed

        void standardOKClicked(QColor); // standard dialog selected r,g,b
        void gcOKClicked();             // gc dialog selected 1,1,x
        void gcClicked(int);            // color button clicked in dialog- saves a user click

    private:
        // original color passed as #rrggbb string
        QColor original;
        QColor returning;

        // container and basic setup
        QVBoxLayout *mainLayout;
        QTabWidget *tabwidget;

        // standard color dialog (first tab)
        QColorDialog *colordialog;

        // gc dialog (second tab)
        const Colors *colorSet;
        QWidget *gcdialog;
        QLineEdit *searchEdit;
        QTreeWidget *colorlist;
        QPushButton *cancel, *ok;
        QSignalMapper *mapper;

        bool all;
};

#endif
