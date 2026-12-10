QT += widgets

isEmpty(AMJ_INCLUDE) {
    AMJ_INCLUDE = /opt/amj/include
}
INCLUDEPATH += "$$PWD" "$$AMJ_INCLUDE"
HEADERS += "$$PWD/FileRecordingPanel.H"
SOURCES += "$$PWD/FileRecordingPanel.C"
