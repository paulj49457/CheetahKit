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

#include "OverviewItems.h"
#include "AbstractView.h"
#include "Athlete.h"
#include "RideCache.h"

#include "RideMetadata.h"
#include "SpecialFields.h"

#include "Utils.h"
#include "TimeUtils.h"

#include <cmath>
#include <QGraphicsSceneMouseEvent>

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>

//
// OverviewItem Configuration Widget
//
OverviewItemConfig::OverviewItemConfig(ChartSpaceItem *item) : QWidget(NULL), item(item), block(false)
{
    QVBoxLayout *main = new QVBoxLayout(this);
    layout = new QFormLayout();
    main->addLayout(layout);

    main->addStretch();

    name = new QLineEdit(this);
    connect(name, SIGNAL(textChanged(QString)), this, SLOT(dataChanged()));
    layout->addRow(tr("Name"), name);

    // bg color
    bgcolor = new ColorButton(this, tr("Background"), QColor(item->color()), true);
    bgcolor->setSelectAll(true);
    layout->addRow(tr("Color"), bgcolor);
    connect(bgcolor, SIGNAL(colorChosen(QColor)), this, SLOT(dataChanged()));


    // reflect current config
    setWidgets();
}

void
OverviewItemConfig::setProgram(int)
{

}

void
OverviewItemConfig::setErrors(QStringList &list)
{
    errors->setText(list.join(";"));
}

OverviewItemConfig::~OverviewItemConfig()
{
}

void
OverviewItemConfig::setWidgets()
{
    block = true;

    // ensure bkgd color is initialised.
    bgcolor->setColor(item->color());

    block = false;
}

void
OverviewItemConfig::dataChanged()
{
    // user edited or programmatically the data was changed
    // so lets update the item to reflect those changes
    // if they are valid. But block set when the widgets
    // are being initialised
    if (block) return;

}

Button::Button(QGraphicsItem*parent, QString text) : QGraphicsObject(parent), text(text), state(None), bkgdColor(GColor(CCARDBACKGROUND))
{
    // not much really
    setZValue(11);
    setAcceptHoverEvents(true);
}

void
Button::setGeometry(double x, double y, double width, double height)
{
    geom = QRectF(x,y,width, height);
}

void
Button::paint(QPainter*painter, const QStyleOptionGraphicsItem *, QWidget*)
{
    static const int gl_border = 2;
    static const int gl_radius = 24;

    // anti aliasing please- none of that sketchy lines
    painter->setRenderHint(QPainter::Antialiasing);

    // button background
    QColor pc = GCColor::invertColor(bkgdColor);
    pc.setAlpha(64);
    QPen line(pc,gl_border, Qt::SolidLine);
    line.setJoinStyle(Qt::RoundJoin);
    painter->setPen(line);
    QPointF pos=mapToParent(geom.x(), geom.y());
    if (isUnderMouse()) {
        QColor hover=GColor(CPLOTMARKER);
        if (state==Clicked) hover.setAlpha(200);
        else hover.setAlpha(100);
        painter->setBrush(QBrush(hover));
    } else painter->setBrush(QBrush(bkgdColor));
    painter->drawRoundedRect(pos.x()+gl_border, pos.y()+gl_border, geom.width()-(gl_border*2), geom.height()-(gl_border*2), gl_radius, gl_radius);

    // text using large font clipped
    if (isUnderMouse()) {
        QColor tc = GCColor::invertColor(CPLOTMARKER);
        tc.setAlpha(200);
        painter->setPen(tc);
    } else {
        QColor tc = GCColor::invertColor(bkgdColor);
        tc.setAlpha(200);
        painter->setPen(tc);
    }
    painter->setFont(font);
    painter->drawText(geom, text, Qt::AlignHCenter | Qt::AlignVCenter);
}

bool
Button::sceneEvent(QEvent *event)
{

    if (event->type() == QEvent::GraphicsSceneHoverMove) {

        // mouse moved so hover paint anyway
        update();

    }  else if (event->type() == QEvent::GraphicsSceneHoverLeave) {

        update();

    } else if (event->type() == QEvent::GraphicsSceneMouseRelease) {


        if (isUnderMouse() && state == Clicked) {
            state = None;
            update();
            QApplication::processEvents();
            emit clicked();
        } else {
            state = None;
            update();
            QApplication::processEvents();
        }


    } else if (event->type() == QEvent::GraphicsSceneMousePress) {

        if (isUnderMouse()) state = Clicked;
        update();

    } else if (event->type() == QEvent::GraphicsSceneHoverEnter) {

        update();
    }
    return false;
}

VScrollBar::VScrollBar(QGraphicsWidget *parent, ChartSpace *space) : QGraphicsItem(parent), parent(parent), space(space), height(0)
{
    setZValue(11); // slightly higher than host

    // hovering and dragging state set to initial conditions
    origin = QPointF(0,0);
    barhover=hover=false;
    obarpos=barpos=0;
    state=NONE;

    // we need to watch events...
    setAcceptHoverEvents(true);
}

double
VScrollBar::pos() const
{
    if (geom.height() == 0) return 0;

    // return pos as point in scrollarea thats at the top
    return height * (barpos / geom.height());
}
void
VScrollBar::setGeometry(double x, double y, double width, double height)
{
    geom = QRectF(x,y,width,height);
    barpos = 0;
}

void
VScrollBar::setAreaHeight(double n)
{
    height = n;
    barpos = 0;
}

void
VScrollBar::setPos(double x)
{
    Q_UNUSED(x);
    // xxx todo
}

void
VScrollBar::movePos(int x)
{
    // just normalise to plus or minus but not natural scrolling
    // which is how the chart space works too
    x = x < 0 ? +1 : -1;

    // move at least .8 of a page down
    double barheight = geom.height() * (geom.height() / height);
    barpos += barheight * 0.8 * x;
    if (barpos < 0) barpos = 0;
    if (barpos + barheight > geom.height()) barpos = geom.height() - barheight;

    parent->update();
    update();
}

// the usual
void
VScrollBar::paint(QPainter*painter, const QStyleOptionGraphicsItem *, QWidget*)
{
    if (isVisible() && geom.height() && geom.height() < height) {

        canscroll=true;
        double barheight = geom.height() * (geom.height() / height);
        QColor barcolor(127,127,127,64);
        if (state == DRAG) {
            barcolor = GColor(CPLOTMARKER);
        } else if (hover) {
            if (barhover) barcolor = QColor(127,127,127,255);
            else barcolor = QColor(127,127,127,127);
        }

        painter->setBrush(barcolor);
        painter->setPen(Qt::NoPen);
        painter->drawRoundedRect(QRectF(geom.x(), geom.y()+barpos, geom.width(), barheight), geom.width()/2, geom.width()/2);
    } else {
        canscroll=false;
    }
}

// spotting mouse events hover, click move and wheel (but only in small area of scrollbar)
bool
VScrollBar::sceneEvent(QEvent *event)
{
    // we are not needed as scrollable area fits anyway
    if (height == 0 || geom.height() >= height) return false;

    // set value based upon the location of the mouse
    QPoint vpos = space->mapFromGlobal(QCursor::pos());
    QPointF spos = space->view->mapToScene(vpos);
    QPointF cpos = spos - parent->geometry().topLeft();

    // remember what it was....
    bool oldhover = hover;
    bool oldbarhover = barhover;

    // scrollbar space
    if (geom.contains(cpos)) hover = true;
    else hover=false;

    // the actual bar
    double barheight = geom.height() * (geom.height() / height);
    QRectF barrect = QRectF(geom.x(), geom.y()+barpos, geom.width(), barheight);
    if (barrect.contains(cpos)) barhover = true;
    else barhover = false;

    // plain old mouse move
    if (oldhover != hover || oldbarhover != barhover) update();

    if (event->type() == QEvent::GraphicsSceneMouseMove && state == DRAG) {

        // mouse moved so hover paint anyway
        barpos = obarpos + cpos.y() - origin.y();
        if (barpos < 0) barpos = 0;
        if (barpos + barheight > geom.height()) barpos = geom.height() - barheight;
        parent->update();
        update();

        return true;

    } else if (barhover && event->type() == QEvent::GraphicsSceneMousePress) {

        state = DRAG;
        origin = cpos;
        obarpos = barpos;
        update();

        return true;

    } else if (event->type() == QEvent::GraphicsSceneMouseRelease) {

        // remember what it was
        state = NONE;
        update();

        return true;
    }
    return false;
}
