QT += widgets uiplugin

TEMPLATE = lib
TARGET = DataProcessorGUIDesigner
CONFIG += plugin c++17
CONFIG -= debug_and_release debug_and_release_target

isEmpty(OBS_ROOT) {
    OBS_ROOT = $$clean_path($$PWD/../..)
}
target.path = "$$OBS_ROOT/lib/designer"
INSTALLS += target

include(../widgets/DataProcessorBaselinesPanel.pri)
include(../widgets/BiasRecordingPanel.pri)
include(../widgets/PhasorsCommandPanel.pri)
include(../widgets/FileRecordingPanel.pri)

SOURCES += DataProcessorDesignerPlugin.cpp
