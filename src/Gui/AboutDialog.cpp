/*
 * SPDX-FileCopyrightText: 2013 Mark Liversedge <liversedge@gmail.com>
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "AboutDialog.h"
#include "Athlete.h"
#include "Colors.h" // for dpiXFactor
#include "RideDB.h" // for RideDB Schema Version
#include "RideMetric.h" // for Metric DB Schema Version
#include <gsl/gsl_version.h> // for GSL version
#include "Version.h"

#ifdef Q_CC_GNU
#define COMPILER "CKC"
#define COMPILER_VERSION QString("%1.%2.%3").arg(__GNUC__).arg(__GNUC_MINOR__).arg(__GNUC_PATCHLEVEL__)
#endif

#ifdef Q_CC_MSVC
#define COMPILER "MSVC"
#define COMPILER_VERSION QString("%1").arg(_MSC_VER)
#endif

QString gl_version; // Its value is initialised by MainWindow

AboutDialog::AboutDialog(Context *context) : context(context)
{
    setWindowTitle(tr("About Cheetah Kit"));
    aboutPage = new AboutPage(context);
    versionPage = new VersionPage(context);
    contributorsPage = new ContributorsPage(context);

    tabWidget = new QTabWidget;
    tabWidget->setContentsMargins(0,0,0,0);
    tabWidget->addTab(aboutPage, tr("About"));
    tabWidget->addTab(versionPage, tr("Version"));
    tabWidget->addTab(contributorsPage, tr("Contributors"));

    mainLayout = new QVBoxLayout;
    mainLayout->addWidget(tabWidget);

    setLayout(mainLayout);
}


//
// About page
//
AboutPage::AboutPage(Context *context) : context(context)
{
    QLabel *text;
    text=new QLabel(this);
    text->setContentsMargins(0,0,0,0);
    text->setOpenExternalLinks(true);
    text->setText(
              tr(
                "<center>"
                "<img src=\":images/gc.png\" height=80>"
                "<h2>Cheetah Kit</h2>"
                "Equipment Management Software<br>"
                "for Linux, Mac, and Windows to maintain<br>"
                "equipment held in GoldenCheetah databases"
                "<br>Licensed under the<br>"
                "<a href=\"http://www.gnu.org/copyleft/gpl.html\">GNU General "
                "Public License</a><br>"
                "<br>Source code can be obtained from<br>"
                "<a href=\"https://github.com/paulj49457/CheetahKit/\">"
                "https://github.com/paulj49457/CheetahKit/</a>."
                "<br><p>Cheetah Kit data files are stored in<br>"
                "<a href=\"%1\">%2</a>"
                "</center>"
                ).arg(QString(QUrl::fromLocalFile(context->athlete->home->root().absolutePath()).toEncoded()))
                .arg(context->athlete->home->root().absolutePath().replace(" ", "&nbsp;")));

    QVBoxLayout *mainLayout = new QVBoxLayout;
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(30,30,30,30);
    mainLayout->addWidget(text);
    setLayout(mainLayout);
}

//
// Version page
//
VersionPage::VersionPage(Context *context) : context(context)
{
    // -- OS ----
    QString os = QSysInfo::prettyProductName();

    // -- SCHEMA VERSION ----
    QString schemaVersion = QString("%1").arg(DBSchemaVersion);

    // -- DB Schema & Metrics
    QString gc_version = tr(
            "<p>Build date: %1 %2"
            "<br>Build id: %3"
            "<br>Version: %4"
            "<p>RideDB Schema: %9"
            "<br>Metric DB Schema: %5"
            "<p>OS: %6"
#ifdef Q_OS_LINUX
            "<br>OpenGL: %10"
#endif
            "<br>UI: dpi scale (%7) font size (%8)"
            "<br>")
            .arg(__DATE__)
            .arg(__TIME__)
            .arg(BUILD_NUMBER)
            .arg(VERSION_STRING)
            .arg(schemaVersion)
            .arg(os)
            .arg(dpiXFactor)
            .arg(QFont().pointSizeF())
            .arg(RIDEDB_VERSION)
#ifdef Q_OS_LINUX
            .arg(gl_version)
#endif
            ;

    // -- GSL --
    QString gsl = "none";
    gsl = GSL_VERSION;

    QString lib_version = tr(
            "<table>"
            "<tr><td colspan=\"2\">Qt</td><td>%1</td></tr>"
            "<tr><td colspan=\"2\">%2</td><td>%3</td></tr>"
            "<tr><td colspan=\"2\">GSL</td><td>%4</td></tr>"
            "</table>"
            )
            .arg(QT_VERSION_STR)
            .arg(COMPILER)
            .arg(COMPILER_VERSION)
            .arg(gsl);

    QString versionText = QString("<center>"  + gc_version  + lib_version + "</center>");

    QLabel *text;
    text=new QLabel(this);
    text->setContentsMargins(0,0,0,0);
    text->setText(versionText);
    QVBoxLayout *mainLayout = new QVBoxLayout;
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(15,15,15,15);
    mainLayout->addWidget(text);
    mainLayout->addStretch();

    setLayout(mainLayout);
}

//
// Contributors page
//
ContributorsPage::ContributorsPage(Context *context) : context(context)
{
    QStringList contributors;
    contributors.append("Paul Johnson");

    QString contributorsTable = "<table><top><tr>";
    for (int i=0;i<contributors.count();i++){
        contributorsTable.append("<td><center>"+contributors.at(i)+"</center></td>");
        if ((i+1) % 4 == 0)
            contributorsTable.append("</tr><tr>");
    }
    contributorsTable.append("</tr></top></table>");

    QVBoxLayout *mainLayout = new QVBoxLayout;
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(15,15,15,15);

    QLabel* text=new QLabel(this);
    text->setContentsMargins(0,0,0,0);
    text->setText(contributorsTable);
    mainLayout->addWidget(text);

    mainLayout->addStretch();

    QString gcContributors = "<i>See GoldenCheetah contributors for base functionality<i>";
    QLabel* Others = new QLabel(this);
    Others->setContentsMargins(15,15,15,15);
    Others->setText(gcContributors);
    mainLayout->addWidget(Others);

    setLayout(mainLayout);
}
