QT += widgets uiplugin
TEMPLATE = lib
TARGET = FringeTrackerDesigner
CONFIG += plugin c++20
CONFIG -= debug_and_release debug_and_release_target
DESTDIR = $$OUT_PWD

FRINGETRACKER_WIDGETS_BUILD_DIR = $$clean_path($$OUT_PWD/..)
include(../LinkWidgets.pri)

SOURCES += FringeTrackerDesignerPlugin.cpp
