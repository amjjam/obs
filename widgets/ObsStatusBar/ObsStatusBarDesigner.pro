TEMPLATE = lib
TARGET = ObsStatusBarDesigner
QT += designer uiplugin
CONFIG += plugin c++20
# Use the build directory itself when it is already named designer.
build_dir_name = $$basename(OUT_PWD)
DESTDIR = $$OUT_PWD/build/designer
equals(build_dir_name, designer): DESTDIR = $$OUT_PWD

include(ObsStatusBar.pri)
SOURCES += ObsStatusBarDesigner.C
QMAKE_RPATHDIR += $$AMJ_PREFIX/lib
