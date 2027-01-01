#!/bin/bash
set -ev

### This script should be run from CheetahKit src directory after build
cd src
if [ ! -x ./CheetahKit ]; then
    echo "Build CheetahKit and execute from distribution src"
    exit 1
fi

### Create AppDir and start populating
mkdir -p appdir

# Executable
cp CheetahKit appdir

# Desktop file
cat >appdir/CheetahKit.desktop <<EOF
[Desktop Entry]
Version=1.0
Type=Application
Name=CheetahKit
Comment=GoldenCheetah DB Equipment Management Software.
Exec=CheetahKit
Icon=gc
Categories=Science;Sports;
EOF

# Icon
cp Resources/images/gc.png appdir/

### Download current version of linuxdeployqt
wget --no-verbose -c https://github.com/probonopd/linuxdeployqt/releases/download/continuous/linuxdeployqt-continuous-x86_64.AppImage
chmod a+x linuxdeployqt-continuous-x86_64.AppImage

### Deploy to appdir
./linuxdeployqt-continuous-x86_64.AppImage appdir/CheetahKit -verbose=2 -bundle-non-qt-libs -exclude-libs=libxcb-dri3.so.0 -unsupported-allow-new-glibc

# Get Qt resources directory from qmake
QT_INSTALL_PREFIX=$(qmake -query QT_INSTALL_PREFIX 2>/dev/null || echo "")
if [ -n "$QT_INSTALL_PREFIX" ] && [ -d "${QT_INSTALL_PREFIX}/resources" ]; then
    cp -r "${QT_INSTALL_PREFIX}/resources" appdir/
else
    echo "Warning: Could not find Qt resources directory"
fi

# Generate AppImage
wget --no-verbose "https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage"
chmod a+x appimagetool-x86_64.AppImage
./appimagetool-x86_64.AppImage appdir

### Cleanup
rm linuxdeployqt-continuous-x86_64.AppImage
rm appimagetool-x86_64.AppImage
rm -rf appdir

if [ ! -x ./CheetahKit*.AppImage ]; then
    echo "AppImage not generated, check the errors"
    exit 1
fi

echo "Renaming AppImage file to version number ready for deploy"
mv CheetahKit*.AppImage ../CheetahKit_v1.0_x64.AppImage

exit
