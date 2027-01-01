/*
 * SPDX-FileCopyrightText: 2006 Sean C. Rhea (srhea@srhea.net)
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _CK_GcWindowLayout_h
#define _CK_GcWindowLayout_h

#include <QWidget>
#include <QLayout>
#include <QRect>
#include <QStyle>
#include <QWidgetItem>

// A simple layout manager that lays out widgets
// left to right and top to bottom. So as widgets
// are resized and their neighbour won't fit to
// the right they move down.
class GcWindowLayout : public QLayout
{
public:
    GcWindowLayout(QWidget *parent, int margin = -1, int hSpacing = -1, int vSpacing = -1);
    GcWindowLayout(int margin = -1, int hSpacing = -1, int vSpacing = -1);
    ~GcWindowLayout();

    void addItem(QLayoutItem *item);
    void insert(int index, QWidget *item);

    int horizontalSpacing() const;
    int verticalSpacing() const;
    Qt::Orientations expandingDirections() const;
    bool hasHeightForWidth() const;
    int heightForWidth(int) const;
    int count() const;
    QLayoutItem *itemAt(int index) const;
    QSize minimumSize() const;
    void setGeometry(const QRect &rect);
    QSize sizeHint() const;
    QLayoutItem *takeAt(int index);

private:
    int smartSpacing(QStyle::PixelMetric pm) const;
    int doLayout(const QRect &rect, bool testOnly) const;

    QList<QLayoutItem *> itemList;
    int m_hSpace;
    int m_vSpace;
};

#endif
