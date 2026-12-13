QT += core gui network widgets

isEmpty(prefix){
  prefix=/opt/obs
}
isEmpty(INC){
  INC=/opt/amj/include /opt/amj/include/amjCom
}
isEmpty(LIB){
  LIB=-L/opt/amj/lib
}

CONFIG += c++20 debug

SOURCES += ../FringeTracker/src/StateMachine.C \
    ../protocol/src/FringeTrackerProtocol.C \
    ../protocol/src/FringeTrackerFormat.C \
    FringeTrackerGUI.C \
    main.C

HEADERS += FringeTrackerGUI.H

FORMS += FringeTrackerGUI.ui

LIBS += $${LIB} -lamjCom -lamjQCom -lamjWidgets -lamjTime \
    -lamjQLog -lamjLogCom -lamjLog

include($$PWD/widgets/Panels.pri)

include(../widgets/ObsStatusBar/ObsStatusBar.pri)
include(../widgets/ObsMainWindow/ObsMainWindow.pri)


INCLUDEPATH += $${INC}

target.path = $${prefix}/bin
   INSTALLS += target




