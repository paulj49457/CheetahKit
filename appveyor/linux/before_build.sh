#!/bin/bash
set -ev

cp qwt/qwtconfig.pri.in qwt/qwtconfig.pri
cp src/ckconfig.pri.in src/ckconfig.pri
# required to use bison version higher than 3.7
sed -i "s|#\(QMAKE_MOVE = cp.*\)|\1|" src/ckconfig.pri
# make a release build
sed -i "s|#\(CONFIG += release.*\)|\1 static|" src/ckconfig.pri
sed -i "s|^#QMAKE_CXXFLAGS|QMAKE_CXXFLAGS|" src/ckconfig.pri
# Enable -lz
sed -i "s|^#LIBZ_LIBS|LIBZ_LIBS|" src/ckconfig.pri
# ICAL
sed -i "s|#\(ICAL_INSTALL =.*\)|\1 /usr|" src/ckconfig.pri
# LIBUSB
sed -i "s|#\(LIBUSB_INSTALL =\).*|\1 /usr/local|" src/ckconfig.pri
sed -i "s|#\(LIBUSB_LIBS    =.*\)|\1 -lusb-1.0 -ldl -ludev|" src/ckconfig.pri
sed -i "s|#\(LIBUSB_USE_V_1 = true.*\)|\1|" src/ckconfig.pri
# HTTP Server
sed -i "s|^#HTPATH|HTPATH|" src/ckconfig.pri
# R
sed -i "s|#\(DEFINES += GC_WANT_R.*\)|\1|" src/ckconfig.pri
# Enable CloudDB
sed -i "s|^#CloudDB|CloudDB|" src/ckconfig.pri
# D2XX
sed -i "s|#\(D2XX_INCLUDE =.*\)|\1 ../D2XX/release|" src/ckconfig.pri
# SAMPLERATE
sed -i "s|#\(SAMPLERATE_INSTALL =\).*|\1 /usr|" src/ckconfig.pri
# SRMIO
sed -i "s|#\(SRMIO_INSTALL =.*\)|\1 /usr/local|" src/ckconfig.pri
# Python
sed -i "s|#\(DEFINES += GC_WANT_PYTHON\).*|\1|" src/ckconfig.pri
sed -i "s|python3-config|python${PYTHON_VERSION}-config|" src/ckconfig.pri
# GSL
sed -i "s|#GSL_LIBS =.*|GSL_LIBS = -lgsl -lgslcblas -lm|" src/ckconfig.pri

# TrainerDay Query API
echo DEFINES += GC_WANT_TRAINERDAY_API >> src/ckconfig.pri
echo DEFINES += GC_TRAINERDAY_API_PAGESIZE=25 >> src/ckconfig.pri
