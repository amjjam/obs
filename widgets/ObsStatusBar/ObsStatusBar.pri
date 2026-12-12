QT += widgets

isEmpty(AMJ_PREFIX): AMJ_PREFIX = /opt/amj
isEmpty(OBS_STATUSBAR_LIBS) {
    OBS_STATUSBAR_LIBS = -L$$AMJ_PREFIX/lib \
        -lamjQLog -lamjLogCom -lamjWidgets -lamjQCom -lamjCom -lamjTime -lamjLog
}

INCLUDEPATH += $$PWD $$AMJ_PREFIX/include $$AMJ_PREFIX/include/amjCom
LIBS += $$OBS_STATUSBAR_LIBS
HEADERS += $$PWD/ObsStatusBar.H $$PWD/RateLabel.H $$PWD/StateLabel.H
SOURCES += $$PWD/ObsStatusBar.C $$PWD/RateLabel.C $$PWD/StateLabel.C
