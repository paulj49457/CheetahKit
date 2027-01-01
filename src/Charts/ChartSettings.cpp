/*
 * SPDX-FileCopyrightText: 2012 Mark Liversedge (liversedge@gmail.com)
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "ChartSettings.h"
#include <QVBoxLayout>

ChartSettings::ChartSettings(QWidget *parent, QWidget *contents) : QDialog(parent)
{
  // Set the main window title.
  setWindowTitle(tr("Chart Settings"));
  setAttribute(Qt::WA_DeleteOnClose);
  setWindowFlags(windowFlags() | Qt::WindowCloseButtonHint);
  setModal(true);

  // Create the main layout box.
  QVBoxLayout *mainVBox = new QVBoxLayout(this);

  // Set up the instructions field.
  mainVBox->addWidget(contents);

  // "Done" button.
  QHBoxLayout *buttonHBox = new QHBoxLayout;
  btnOK = new QPushButton(this);
  btnOK->setFocusPolicy(Qt::NoFocus);
  btnOK->setText(tr("Done"));
  buttonHBox->addStretch();
  buttonHBox->addWidget(btnOK);
  mainVBox->addLayout(buttonHBox);
  connect(btnOK, SIGNAL(clicked()), this, SLOT(on_btnOK_clicked()));

  hide();
}

void ChartSettings::on_btnOK_clicked() {
  // all done!
  hide();
}

// close doesnt really close, just hides
void
ChartSettings::closeEvent(QCloseEvent* event)
{
    event->ignore();
    hide();
}

void
ChartSettings::reject()
{
    hide();
}
