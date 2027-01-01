#!/bin/bash
set -ev

cp src/ckconfig.pri.in src/ckconfig.pri
# required to use bison version higher than 3.7
sed -i "s|#\(QMAKE_MOVE = cp.*\)|\1|" src/ckconfig.pri
# make a release build
sed -i "s|#\(CONFIG += release.*\)|\1 static|" src/ckconfig.pri
sed -i "s|^#QMAKE_CXXFLAGS|QMAKE_CXXFLAGS|" src/ckconfig.pri
# GSL
sed -i "s|#GSL_LIBS =.*|GSL_LIBS = -lgsl -lgslcblas -lm|" src/ckconfig.pri

