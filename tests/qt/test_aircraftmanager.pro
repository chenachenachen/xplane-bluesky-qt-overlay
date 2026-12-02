
QT += core testlib
QT -= gui

CONFIG += console testcase c++11
CONFIG -= app_bundle

TEMPLATE = app
TARGET = test_aircraftmanager

INCLUDEPATH += ../../src/qt

SOURCES += \
    test_aircraftmanager.cpp \
    ../../src/qt/AircraftManager.cpp

HEADERS += \
    ../../src/qt/AircraftManager.h
