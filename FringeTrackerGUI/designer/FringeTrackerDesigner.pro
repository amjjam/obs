QT += widgets uiplugin

TEMPLATE = lib
TARGET = FringeTrackerDesigner
CONFIG += plugin c++20
CONFIG -= debug_and_release debug_and_release_target

isEmpty(OBS_ROOT){
  OBS_ROOT = $$clean_path($$PWD/../..)
}

target.path = "$$OBS_ROOT/lib/designer"
INSTALLS += target

INCLUDEPATH += /opt/amj/include

include(../widgets/Panels.pri)

SOURCES += FringeTrackerDesignerPlugin.cpp

