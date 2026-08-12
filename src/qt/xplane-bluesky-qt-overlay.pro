QT += core widgets network

CONFIG += c++11

# macOS-specific overlay configuration
macx {
    LIBS += -framework Cocoa -framework Carbon

    QMAKE_INFO_PLIST = Info.plist

    app_bundle.files = Info.plist
    app_bundle.path = Contents
}

TARGET = XPlaneBlueSkyOverlay
TEMPLATE = app

SOURCES += \
    main.cpp \
    AircraftManager.cpp \
    XPlaneReceiver.cpp \
    BlueSkyCommunicator.cpp \
    TrafficDisplayWidget.cpp \
    MainWindow.cpp

HEADERS += \
    AircraftManager.h \
    XPlaneReceiver.h \
    BlueSkyCommunicator.h \
    TrafficDisplayWidget.h \
    MainWindow.h
