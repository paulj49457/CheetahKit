/*
 * SPDX-FileCopyrightText: 2012 Mark Liversedge (liversedge@gmail.com)
 * SPDX-FileCopyrightText: 2026 Paul Johnson <paulj49457@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "Athlete.h"
#include <QtGui>
#include <QIntValidator>

#include <assert.h>

#include "Pages.h"
#include "Units.h"
#include "Settings.h"
#include "Colors.h"
#include "ColorButton.h"
#include "SpecialFields.h"
#include "Utils.h"
#include "MainWindow.h"
#include "ConfigDialog.h"

extern ConfigDialog *configdialog_ptr;
extern QString eqMetadataLink;

#define HLO "<h4>"
#define HLC "</h4>"


//
// Main Config Page - tabs for each sub-page
//
GeneralPage::GeneralPage(Context *context) : context(context)
{
    //
    // Language Selection
    //
    langCombo = new QComboBox();
    langCombo->addItem(tr("English"));
    langCombo->addItem(tr("French"));
    langCombo->addItem(tr("Japanese"));
    langCombo->addItem(tr("Portugese (Brazil)"));
    langCombo->addItem(tr("Italian"));
    langCombo->addItem(tr("German"));
    langCombo->addItem(tr("Russian"));
    langCombo->addItem(tr("Czech"));
    langCombo->addItem(tr("Spanish"));
    langCombo->addItem(tr("Portugese"));
    langCombo->addItem(tr("Chinese (Simplified)"));
    langCombo->addItem(tr("Chinese (Traditional)"));
    langCombo->addItem(tr("Dutch"));
    langCombo->addItem(tr("Swedish"));

    // Default to system locale
    QVariant lang = appsettings->value(this, CK_LANG, QLocale::system().name());

    if(lang.toString().startsWith("en")) langCombo->setCurrentIndex(0);
    else if(lang.toString().startsWith("fr")) langCombo->setCurrentIndex(1);
    else if(lang.toString().startsWith("ja")) langCombo->setCurrentIndex(2);
    else if(lang.toString().startsWith("pt-br")) langCombo->setCurrentIndex(3);
    else if(lang.toString().startsWith("it")) langCombo->setCurrentIndex(4);
    else if(lang.toString().startsWith("de")) langCombo->setCurrentIndex(5);
    else if(lang.toString().startsWith("ru")) langCombo->setCurrentIndex(6);
    else if(lang.toString().startsWith("cs")) langCombo->setCurrentIndex(7);
    else if(lang.toString().startsWith("es")) langCombo->setCurrentIndex(8);
    else if(lang.toString().startsWith("pt")) langCombo->setCurrentIndex(9);
    else if(lang.toString().startsWith("zh-cn")) langCombo->setCurrentIndex(10);
    else if (lang.toString().startsWith("zh-tw")) langCombo->setCurrentIndex(11);
    else if (lang.toString().startsWith("nl")) langCombo->setCurrentIndex(12);
    else if (lang.toString().startsWith("sv")) langCombo->setCurrentIndex(13);
    else langCombo->setCurrentIndex(0);

    langCombo->setEnabled(false);

    //
    // Units
    //
    unitCombo = new QComboBox();
    unitCombo->addItem(tr("Metric"));
    unitCombo->addItem(tr("Imperial"));

    if (GlobalContext::context()->useMetricUnits)
        unitCombo->setCurrentIndex(0);
    else
        unitCombo->setCurrentIndex(1);

    QFormLayout *form = new QFormLayout();

    form->addItem(new QSpacerItem(0, 15 * dpiYFactor));

    form->addRow(new QLabel(HLO + tr("Localization") + HLC));
    form->addRow(tr("Language"), langCombo);
    form->addRow(tr("Unit"), unitCombo);

    form->addItem(new QSpacerItem(0, 15 * dpiYFactor));

    form->addRow(new QLabel(HLO + tr("Activity to Equipment Linking") + HLC));

    // The metadata name for equipment linking

    QLineEdit* eqMetadataEdit = new QLineEdit;
    eqMetadataEdit->setText(eqMetadataLink);
    eqMetadataEdit->setEnabled(false);

    QPushButton *metaChangeButton = new QPushButton(tr("Change"));
    QHBoxLayout *metaLayout = new QHBoxLayout();
    metaLayout->addWidget(eqMetadataEdit);
    metaLayout->addWidget(metaChangeButton);
    metaChangeButton->setEnabled(false); // Not sure whether this should be allowed
    form->addRow(tr("Metadata Link"), metaLayout);

    // The metadata values for equipment linking

    QTextEdit * eqMetadataLinkVals = new QTextEdit ;
    eqMetadataLinkVals->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    foreach(FieldDefinition field, GlobalContext::context()->rideMetadata->getFields()) {
        if (eqMetadataLink == field.name) {
            QString text = field.values.join(", ");
            eqMetadataLinkVals->setText(text);

            // set the eqMetadataLinkVals widget to fit its contents
            eqMetadataLinkVals->document()->setTextWidth(eqMetadataLinkVals->viewport()->width());
            int h = int(eqMetadataLinkVals->document()->size().height())
                  + eqMetadataLinkVals->contentsMargins().top() + eqMetadataLinkVals->contentsMargins().bottom();
            eqMetadataLinkVals->setFixedHeight(h);

            break;     
        }
    }
    eqMetadataLinkVals->setEnabled(false);
    form->addRow(tr("Metadata Values"), eqMetadataLinkVals);

    form->addItem(new QSpacerItem(0, 15 * dpiYFactor));

    form->addRow(new QLabel(HLO + tr("Paths") + HLC));

    // GoldenCheetah root directory
    QVariant gcrootDir = appsettings->value(this, CK_SETTINGS_GC_ROOT);
    gcrootDirectory = new QLineEdit;
    gcrootDirectory->setText(gcrootDir.toString());
    gcrootDirectory->setEnabled(false);

    QPushButton *gcRootChangeButton = new QPushButton(tr("Change"));
    QHBoxLayout *gcrootDirectoryLayout = new QHBoxLayout();
    gcrootDirectoryLayout->addWidget(gcrootDirectory);
    gcrootDirectoryLayout->addWidget(gcRootChangeButton);
    form->addRow(tr("GC Home"), gcrootDirectoryLayout);

    connect(gcRootChangeButton, SIGNAL(clicked()), this, SLOT(ChangeGcRootButton()));

    QScrollArea *scrollArea = new QScrollArea();
    scrollArea->setWidget(centerLayoutInWidget(form, false));
    scrollArea->setWidgetResizable(true);

    QVBoxLayout *all = new QVBoxLayout(this);
    all->addWidget(scrollArea);

    // save away initial values
    b4.unit = unitCombo->currentIndex();

}

void
GeneralPage::ChangeGcRootButton()
{
    QMessageBox msgBox;
    msgBox.setText(tr("Are you sure you want to change the GoldenCheetah home directory?"));
    msgBox.setInformativeText(QString("This will exit the application, allowing the GC home directory \nto be reselected on startup.\n\n") + \
                              "Note: To retain the currently defined equipment, the following files must be \n" + \
                              "      moved to the new GoldenCheetah home directory:\n" + \
                              "      equipment-data.xml & equipment-perspectives.xml");
    QPushButton *changeButton = msgBox.addButton(tr("Change"),QMessageBox::YesRole);
    msgBox.setStandardButtons(QMessageBox::Cancel);
    msgBox.setDefaultButton(QMessageBox::Cancel);
    msgBox.setIcon(QMessageBox::Critical);
    msgBox.exec();

    if (msgBox.clickedButton() == changeButton) {
        appsettings->setValue(CK_SETTINGS_GC_ROOT, "");
        context->mainWindow->byebye();
    }
}

qint32
GeneralPage::saveClicked()
{
    // Language
    static const QString langs[] = {
        "en", "fr", "ja", "pt-br", "it", "de", "ru", "cs", "es", "pt", "zh-cn", "zh-tw", "nl", "sv"
    };
    appsettings->setValue(CK_LANG, langs[langCombo->currentIndex()]);

    // Units
    if (unitCombo->currentIndex()==0)
        appsettings->setValue(CK_UNIT, CK_UNIT_METRIC);
    else if (unitCombo->currentIndex()==1)
        appsettings->setValue(CK_UNIT, CK_UNIT_IMPERIAL);

    qint32 state=0;

    state += CONFIG_GENERAL;

    // units prefs changed?
    if (b4.unit != unitCombo->currentIndex())
        state += CONFIG_UNITS;

    return state;
}

//
// Appearances page
//
ColorsPage::ColorsPage(QWidget *parent) : QWidget(parent)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    themes = new QTreeWidget;
    themes->headerItem()->setText(0, tr("Swatch"));
    themes->headerItem()->setText(1, tr("Name"));
    themes->setColumnCount(2);
    themes->setColumnWidth(0,240 *dpiXFactor);
    themes->setSelectionMode(QAbstractItemView::SingleSelection);
    //colors->setEditTriggers(QAbstractItemView::SelectedClicked); // allow edit
    themes->setUniformRowHeights(true); // causes height problems when adding - in case of non-text fields
    themes->setIndentation(0);
    //colors->header()->resizeSection(0,300);
    themes->setAlternatingRowColors(true);

    QLabel *searchLabel = new QLabel(tr("Search"));
    searchEdit = new QLineEdit(this);
    QHBoxLayout *searchLayout = new QHBoxLayout();
    searchLayout->addWidget(searchLabel);
    searchLayout->addWidget(searchEdit);

    colors = new QTreeWidget;
    colors->headerItem()->setText(0, tr("Group"));
    colors->headerItem()->setText(1, tr("Color"));
    colors->headerItem()->setText(2, tr("Select"));
    colors->setColumnCount(3);
    basicTreeWidgetStyle(colors, false);
    colors->setSelectionMode(QAbstractItemView::NoSelection);

    antiAliased = new QCheckBox(tr("Antialias"));
    antiAliased->setChecked(appsettings->value(this, CK_ANTIALIAS, true).toBool());
#ifndef Q_OS_MACOS
    macForms = new QCheckBox(tr("Mac styled Forms"));
    macForms->setChecked(appsettings->value(this, CK_MAC_FORMS, true).toBool());
    rideScroll = new QCheckBox(tr("Activity Scrollbar"));
    rideScroll->setChecked(appsettings->value(this, CK_RIDESCROLL, true).toBool());
    rideHead = new QCheckBox(tr("Activity Headings"));
    rideHead->setChecked(appsettings->value(this, CK_RIDEHEAD, true).toBool());
#endif
    lineWidth = new QDoubleSpinBox;
    lineWidth->setMaximum(5);
    lineWidth->setMinimum(0.5);
    lineWidth->setSingleStep(0.5);
    applyTheme = new QPushButton(tr("Apply Theme"));
    lineWidth->setValue(appsettings->value(this, CK_LINEWIDTH, 0.5*dpiXFactor).toDouble());

    def = new QFontComboBox(this);

    // get round QTBUG
    def->setCurrentIndex(0);
    def->setCurrentIndex(1);
    def->setCurrentFont(baseFont);
    def->setCurrentFont(baseFont);

    // font scaling
    double scale = appsettings->value(this, CK_FONT_SCALE, 1.0).toDouble();
    fontscale = new QSlider(this);
    fontscale->setMinimum(0);
    fontscale->setMaximum(11);
    fontscale->setTickInterval(1);
    fontscale->setValue(3);
    fontscale->setOrientation(Qt::Horizontal);
    for(int i=0; i<12; i++) {
        if (scalefactors[i] == scale) {
            fontscale->setValue(i);
            break;
        }
    }

    QFont font=baseFont;
    font.setPointSizeF(baseFont.pointSizeF() * scale);
    fonttext = new QLabel(this);
    fonttext->setText(tr("The quick brown fox jumps over the lazy dog"));
    fonttext->setFont(font);
    fonttext->setFixedHeight(90 * dpiYFactor);

    QFormLayout *lForm = newQFormLayout();
    lForm->addRow(tr("Font"), def);
    lForm->addRow(tr("Font Scaling"), fontscale);
    lForm->addRow(fonttext);

    QFormLayout *rForm = newQFormLayout();
    rForm->addRow(tr("Line Width"), lineWidth);
    rForm->addRow("", antiAliased);
#ifndef Q_OS_MACOS
    rForm->addRow("", macForms);
    rForm->addRow("", rideScroll);
    rForm->addRow("", rideHead);    // add to prevent memory leak...
    rideHead->setVisible(false);    // ...but hide
#endif

    QHBoxLayout *formsContainer = new QHBoxLayout();
    formsContainer->addLayout(lForm, 3);
    formsContainer->addSpacerItem(new QSpacerItem(15 * dpiXFactor, 0));
    formsContainer->addLayout(rForm, 1);
    mainLayout->addLayout(formsContainer);

    colorTab = new QTabWidget(this);
    colorTab->addTab(themes, tr("Theme"));

    QWidget *colortab= new QWidget(this);
    QVBoxLayout *colorLayout = new QVBoxLayout(colortab);
    colorLayout->addLayout(searchLayout);
    colorLayout->addWidget(colors);
    colorTab->addTab(colortab, tr("Colors"));
    colorTab->setCornerWidget(applyTheme);

    mainLayout->addWidget(colorTab);

    colorSet = CKColor::colorSet();
    for (int i=0; colorSet[i].name != ""; i++) {

        QTreeWidgetItem *add;
        ColorButton *colorButton = new ColorButton(this, colorSet[i].name, colorSet[i].color);
        add = new QTreeWidgetItem(colors->invisibleRootItem());
        add->setData(0, Qt::UserRole, i); // remember which index it is for since gets sorted
        add->setText(0, colorSet[i].group);
        add->setText(1, colorSet[i].name);
        colors->setItemWidget(add, 2, colorButton);

    }
    colors->setSortingEnabled(true);
    colors->sortByColumn(1, Qt::AscendingOrder); // first sort by name
    colors->sortByColumn(0, Qt::AscendingOrder); // now by group

    connect(applyTheme, SIGNAL(clicked()), this, SLOT(applyThemeClicked()));

    foreach(ColorTheme theme, CKColor::themes().themes) {

        QTreeWidgetItem *add;
        ColorLabel *swatch = new ColorLabel(theme);
        swatch->setFixedHeight(30*dpiYFactor);
        add = new QTreeWidgetItem(themes->invisibleRootItem());
        themes->setItemWidget(add, 0, swatch);
        add->setText(1, theme.name);

    }
    connect(colorTab, SIGNAL(currentChanged(int)), this, SLOT(tabChanged()));
    connect(def, SIGNAL(currentFontChanged(QFont)), this, SLOT(scaleFont()));
    connect(fontscale, SIGNAL(valueChanged(int)), this, SLOT(scaleFont()));
    connect(searchEdit, SIGNAL(textChanged(QString)), this, SLOT(searchFilter(QString)));

    // save initial values
    b4.alias = antiAliased->isChecked();
#ifndef Q_OS_MACOS
    b4.macForms = macForms->isChecked();
    b4.scroll = rideScroll->isChecked();
    b4.head = rideHead->isChecked();
#endif
    b4.line = lineWidth->value();
    b4.fingerprint = Colors::fingerprint(colorSet);
}

void
ColorsPage::searchFilter(QString text)
{
    QStringList toks = text.split(" ", Qt::SkipEmptyParts);
    bool empty;
    if (toks.count() == 0 || text == "") empty=true;
    else empty=false;

    for(int i=0; i<colors->invisibleRootItem()->childCount(); i++) {
        if (empty) colors->setRowHidden(i, colors->rootIndex(), false);
        else {
            QTreeWidgetItem *item = colors->invisibleRootItem()->child(i);
            QString text = item ? item->text(1) : "";
            bool found=false;
            foreach(QString tok, toks) {
                if (text.contains(tok, Qt::CaseInsensitive)) {
                    found = true;
                    break;
                }
            }
            colors->setRowHidden(i, colors->rootIndex(), !found);
        }
    }
}

void
ColorsPage::scaleFont()
{
    QFont font=baseFont;
    font.setFamily(def->currentFont().family());
    font.setPointSizeF(baseFont.pointSizeF()*scalefactors[fontscale->value()]);
    fonttext->setFont(font);
}

void
ColorsPage::tabChanged()
{
    // are we on the them page
    if (colorTab->currentIndex() == 0) applyTheme->show();
    else applyTheme->hide();
}

void
ColorsPage::applyThemeClicked()
{
    int index=0;

    // first check we have a selection!
    if (themes->currentItem() && (index=themes->invisibleRootItem()->indexOfChild(themes->currentItem())) >= 0) {

        applyThemeIndex(index);
    }
}

void
ColorsPage::applyThemeIndex(int index)
{
        // now get the theme selected
        ColorTheme theme = CKColor::themes().themes[index];

        // reset to base
        colorSet = CKColor::defaultColorSet(theme.dark);

        // reset the color selection tools
        colors->clear();
        colors->setSortingEnabled(false);

        for (int i=0; colorSet[i].name != ""; i++) {

            // apply theme to color
            QColor color = CKColor::getThemeColor(theme, i);

            QTreeWidgetItem *add;
            ColorButton *colorButton = new ColorButton(this, colorSet[i].name, color);
            add = new QTreeWidgetItem(colors->invisibleRootItem());
            add->setData(0, Qt::UserRole, i); // remember which index it is for since gets sorted
            add->setText(0, colorSet[i].group);
            add->setText(1, colorSet[i].name);
            colors->setItemWidget(add, 2, colorButton);

        }
        colors->setSortingEnabled(true);
        colors->sortByColumn(1, Qt::AscendingOrder); // first sort by name
        colors->sortByColumn(0, Qt::AscendingOrder);
}

void
ColorsPage::resetClicked()
{
    AppearanceSettings defaults = GSettings::defaultAppearanceSettings();

    def->setCurrentFont(QFont(defaults.fontfamily));
    fontscale->setValue(defaults.fontscaleindex);
    lineWidth->setValue(defaults.linewidth);
    antiAliased->setChecked(defaults.antialias);
#ifndef Q_OS_MACOS // they do scrollbars nicely
    macForms->setChecked(defaults.macForms);
    rideHead->setChecked(defaults.head);
    rideScroll->setChecked(defaults.scrollbar);
#endif

    applyThemeIndex(defaults.theme);
}

qint32
ColorsPage::saveClicked()
{
    appsettings->setValue(CK_LINEWIDTH, lineWidth->value());
    appsettings->setValue(CK_ANTIALIAS, antiAliased->isChecked());
    appsettings->setValue(CK_FONT_SCALE, scalefactors[fontscale->value()]);
    appsettings->setValue(CK_FONT_DEFAULT, def->font().family());
#ifndef Q_OS_MACOS
    appsettings->setValue(CK_MAC_FORMS, macForms->isChecked());
    appsettings->setValue(CK_RIDESCROLL, rideScroll->isChecked());
    appsettings->setValue(CK_RIDEHEAD, rideHead->isChecked());
#endif

    // run down and get the current colors and save
    for (int i=0; colorSet[i].name != ""; i++) {
        QTreeWidgetItem *current = colors->invisibleRootItem()->child(i);
        if (!current) continue;
        QColor newColor = ((ColorButton*)colors->itemWidget(current, 2))->getColor();
        QString colorstring = QString("%1:%2:%3").arg(newColor.red())
                                                 .arg(newColor.green())
                                                 .arg(newColor.blue());
        int colornum = current->data(0, Qt::UserRole).toInt();
        appsettings->setValue(colorSet[colornum].setting, colorstring);
    }

    // update basefont family
    baseFont.setFamily(def->currentFont().family());

    // application font needs to adapt to scale
    QFont font = baseFont;
    font.setPointSizeF(baseFont.pointSizeF() * scalefactors[fontscale->value()]);
    QApplication::setFont(font);

    // set the "old" user settings to ensure charts adopt etc
    appsettings->setValue(CK_FONT_DEFAULT, def->currentFont().toString());
    appsettings->setValue(CK_FONT_CHARTLABELS, def->currentFont().toString());
    appsettings->setValue(CK_FONT_DEFAULT_SIZE, font.pointSizeF());
    appsettings->setValue(CK_FONT_CHARTLABELS_SIZE, font.pointSizeF() * 0.8);

    // reread into colorset so we can check for changes
    CKColor::readConfig();

    // did we change anything ?
    if(b4.alias != antiAliased->isChecked() ||
#ifndef Q_OS_MACOS // not needed on mac
       b4.scroll != rideScroll->isChecked() ||
       b4.head != rideHead->isChecked() ||
#endif
       b4.line != lineWidth->value() ||
       b4.fontscale != scalefactors[fontscale->value()] ||
       b4.fingerprint != Colors::fingerprint(colorSet))
        return CONFIG_APPEARANCE;
    else
        return 0;
}





