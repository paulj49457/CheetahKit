/*
 * Copyright (c) 2020 Mark Liversedge (liversedge@gmail.com)
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation; either version 2 of the License, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc., 51
 * Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 */

#ifndef _GC_OverviewItem_h
#define _GC_OverviewItem_h 1

// basics
#include "ChartSpace.h"

#include <QGraphicsItem>

#include "Colors.h"
#include "ColorButton.h"

// qt charts for zone chart
#include <QtCharts>
#include <QBarSet>
#include <QBarSeries>
#include <QLineSeries>
#include <QCursor>

// subwidgets for viz inside each overview item
class ColorButton;

// sparklines number of points - look back 6 weeks
#define SPARKDAYS 42

// number of points in a route viz - trial and error gets 250 being reasonable
#define ROUTEPOINTS 250

// types we use start from 100 to avoid clashing with main chart types
enum OverviewItemType { EQ_ITEM=114, EQ_SUMMARY, EQ_NOTES, EQ_HISTORY };

//
// Configuration widget for ALL Overview Items
//
class OverviewItemConfig : public QWidget
{
    Q_OBJECT

    public:

        OverviewItemConfig(ChartSpaceItem *);
        virtual ~OverviewItemConfig();

    public slots:

        // retrieve values when user edits them (if they're valid)
        virtual void dataChanged();

        // set the config widgets to reflect current config
        virtual void setWidgets();

        // program editor
        void setErrors(QStringList &errors);

        // legacy data table selector (connected to legacySelector below)
        void setProgram(int n);

    protected:

        // before show, lets make sure the widgets are set correctly
        void showEvent(QShowEvent *) override { setWidgets(); }

        // the widget we are configuring
        ChartSpaceItem *item;

        QFormLayout *layout;

        // block updates during initialisation
        bool block;

        QLineEdit* name; // all of them

        // background color
        ColorButton* bgcolor;

    private:

        // export data button (data table)
        QPushButton *exp;

        // editor for program
        QComboBox *legacySelector; // used for configuring the data table widget
        QLabel *errors;

        QLineEdit *string1; // all of them
        QDoubleSpinBox *double1, *double2; // KPI
        QCheckBox *cb1; // KPI/Zone

};

// vertical scrollbar
class VScrollBar : public QGraphicsItem
{
    public:
        VScrollBar(QGraphicsWidget *parent, ChartSpace *space); // create empty, geometry and boundary gets changed all the time

        // we monkey around with this *A LOT*
        void setGeometry(double x, double y, double width, double height);
        QRectF geometry() { return geom; }

        // the size of the scroll area
        void setAreaHeight(double n);

        // pos - this is the position in the area being scrolled
        //       that should be painted in the viewable area
        //       since its a vertical scrollbar its the y position
        //       it can be set by parent when e.g. catch key events
        void setPos(double x);
        void movePos(int x);
        double pos() const;

        bool isDragging() { return state == DRAG; }

        // needed as pure virtual in QGraphicsItem
        QRectF boundingRect() const override { return geom; }
        QVariant itemChange(GraphicsItemChange change, const QVariant &value) override
        {
            if (change == ItemPositionChange && parent->scene())  prepareGeometryChange();
            return QGraphicsItem::itemChange(change, value);
        }

        // the usual
        void paint(QPainter*, const QStyleOptionGraphicsItem *, QWidget*) override;

        // spotting mouse events hover, click move and wheel (but only in small area of scrollbar)
        bool sceneEvent(QEvent *event) override;

        bool canscroll; // can we do scrolling?

    private:

        QGraphicsWidget *parent;
        ChartSpace *space;
        QRectF geom;
        double height;
        bool hover; // is mouse in our rect?
        bool barhover; // is mouse over the scrollbar itself?

        QPointF origin;
        enum { NONE, DRAG } state;
        double barpos, obarpos;
};

// simple button to use on graphics views
class Button : public QGraphicsObject
{
    Q_OBJECT

    public:
        Button(QGraphicsItem *parent, QString text);

        void setText(QString text) { this->text = text; update(); }
        void setFont(QFont font) { this->font = font; }
        void setBkgdColor(const QColor& color) { bkgdColor = color; update(); }
        void resetBkgdColor() { bkgdColor = GColor(CCARDBACKGROUND); update(); }

        // we monkey around with this *A LOT*
        void setGeometry(double x, double y, double width, double height);
        QRectF geometry() { return geom; }


        // needed as pure virtual in QGraphicsItem
        void paint(QPainter*, const QStyleOptionGraphicsItem *, QWidget*);

        QRectF boundingRect() const {
            QPointF pos=mapToParent(geom.x(), geom.y());
            return QRectF(pos.x(), pos.y(), geom.width(), geom.height());
        }

        // for interaction
        bool sceneEvent(QEvent *event);

    signals:
        void clicked();

    private:
        QGraphicsItem *parent;
        QString text;
        QFont font;
        QColor bkgdColor;

        QRectF geom;
        enum { None, Clicked } state;
};

#endif // _GC_OverviewItem_h
