# Include from the GUI project with FRINGETRACKER_WIDGETS_BUILD_DIR set
# to the shadow build directory of FringeTrackerWidgets.pro.
include(Protocol.pri)
QT += widgets
CONFIG += c++20

isEmpty(FRINGETRACKER_WIDGETS_BUILD_DIR): FRINGETRACKER_WIDGETS_BUILD_DIR = $$(FRINGETRACKER_WIDGETS_BUILD_DIR)
isEmpty(FRINGETRACKER_WIDGETS_BUILD_DIR): FRINGETRACKER_WIDGETS_BUILD_DIR = $$PWD
widgetlibdir = $$clean_path($$FRINGETRACKER_WIDGETS_BUILD_DIR/widgets)

INCLUDEPATH += "$$PWD/widgets"
LIBS += "-L$$widgetlibdir" -lFringeTrackerWidgets
win32-msvc* {
    PRE_TARGETDEPS += "$$widgetlibdir/FringeTrackerWidgets.lib"
} else {
    PRE_TARGETDEPS += "$$widgetlibdir/libFringeTrackerWidgets.a"
}
