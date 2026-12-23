#!/bin/bash
set -ev

export PATH="/usr/local/opt/python@${PYTHON_VERSION}/bin:$PATH"

# Get config
cp qwt/qwtconfig.pri.in qwt/qwtconfig.pri
cp src/ckconfig.pri.in src/ckconfig.pri

# Bison
echo QMAKE_YACC=/usr/local/opt/bison@2.7/bin/bison >> src/ckconfig.pri

# Enable compress library
echo LIBZ_LIBS = -lz >> src/ckconfig.pri

# GSL
GSL_PATH=$(brew --prefix gsl)
sed -i "" "s|#GSL_INCLUDES =.*|GSL_INCLUDES = ${GSL_PATH}/include|" src/ckconfig.pri
sed -i "" "s|#GSL_LIBS =.*|GSL_LIBS = -L${GSL_PATH}/lib -lgsl -lgslcblas -lm|" src/ckconfig.pri

# Define GC version string, only for tagged builds
if [ -n "$TRAVIS_TAG" ]; then echo DEFINES += GC_VERSION=VERSION_STRING >> src/ckconfig.pri; fi

sed -i "" "s|#\(CONFIG += release.*\)|\1 static |" src/ckconfig.pri
sed -i "" "s|^#CloudDB|CloudDB|" src/ckconfig.pri
sed -i "" "s|^#LIBZ|LIBZ|" src/ckconfig.pri

# SRMIO
sed -i "" "s|#\(SRMIO_INSTALL =.*\)|\1 /usr/local|" src/ckconfig.pri

# D2XX
sed -i "" "s|libftd2xx.dylib|@executable_path/../Frameworks/libftd2xx.1.4.24.dylib|" src/FileIO/D2XX.cpp
sed -i "" "s|#\(D2XX_INCLUDE =.*\)|\1 ../D2XX|" src/ckconfig.pri
sed -i "" "s|#\(D2XX_LIBS    =.*\)|\1 -L../D2XX -lftd2xx|" src/ckconfig.pri

# ICAL
sed -i "" "s|#\(ICAL_INSTALL =.*\)|\1 /usr/local|" src/ckconfig.pri
sed -i "" "s|#\(ICAL_LIBS    =.*\)|\1 -L/usr/local/lib -lical|" src/ckconfig.pri

# LIBUSB
sed -i "" "s|#\(LIBUSB_INSTALL =\).*|\1 /usr/local|" src/ckconfig.pri
sed -i "" "s|#\(LIBUSB_LIBS    =.*\)|\1 -L/usr/local/lib -lusb-1.0|" src/ckconfig.pri
sed -i "" "s|#\(LIBUSB_USE_V_1 = true.*\)|\1|" src/ckconfig.pri

# SAMPLERATE
sed -i "" "s|#\(SAMPLERATE_INSTALL =\).*|\1 /usr/local|" src/ckconfig.pri
sed -i "" "s|#\(SAMPLERATE_LIBS =\).*|\1 -L/usr/local/lib -lsamplerate|" src/ckconfig.pri

# LMFIT
sed -i "" "s|#\(LMFIT_INSTALL =\).*|\1 /usr/local|" src/ckconfig.pri

sed -i "" "s|#\(DEFINES += GC_HAVE_LION*\)|\1|" src/ckconfig.pri

# HTTP Server
sed -i "" "s|#\(HTPATH = ../httpserver.*\)|\1 |" src/ckconfig.pri

# Robot
sed -i "" "s|#\(DEFINES += GC_WANT_ROBOT.*\)|\1 |" src/ckconfig.pri

# Enable R embedding
sed -i "" "s|#\(DEFINES += GC_WANT_R.*\)|\1 |" src/ckconfig.pri

# Python (avoiding collision between GC Context.h and Python context.h)
sed -i "" "s|#\(DEFINES += GC_WANT_PYTHON\)\.*|\1 |" src/ckconfig.pri

# TrainerDay Query API
echo DEFINES += GC_WANT_TRAINERDAY_API >> src/ckconfig.pri
echo DEFINES += GC_TRAINERDAY_API_PAGESIZE=25 >> src/ckconfig.pri

# macOS version config
echo "QMAKE_CXXFLAGS += -mmacosx-version-min=10.7 -arch x86_64" >> src/ckconfig.pri
echo "QMAKE_CFLAGS_RELEASE += -mmacosx-version-min=10.7 -arch x86_64" >> src/ckconfig.pri
echo "QMAKE_MACOSX_DEPLOYMENT_TARGET = 10.15" >> src/ckconfig.pri
