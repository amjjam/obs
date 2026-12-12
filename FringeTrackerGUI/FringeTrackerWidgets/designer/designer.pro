QT += widgets uiplugin
TEMPLATE = lib
TARGET = FringeTrackerDesigner
CONFIG += plugin c++20
CONFIG -= debug_and_release debug_and_release_target
DESTDIR = $$OUT_PWD
          INCLUDEPATH += /opt/amj/include

include(../Panels.pri)

SOURCES += FringeTrackerDesignerPlugin.cpp
