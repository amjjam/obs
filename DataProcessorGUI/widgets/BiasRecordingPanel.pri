QT += widgets

isEmpty(AMJ_INCLUDE) {
    AMJ_INCLUDE = /opt/amj/include
}
INCLUDEPATH += "$$PWD" "$$AMJ_INCLUDE"
HEADERS += "$$PWD/BiasRecordingPanel.H"
SOURCES += "$$PWD/BiasRecordingPanel.C"
