
QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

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

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += ../../FringeTracker/src/StateMachine.C \
    ../../protocol/src/FringeTrackerProtocol.C \
    ../../protocol/src/FringeTrackerFormat.C \
    BaselineConfigurator.C \
    FringeTrackerGUI.C \
    main.C

HEADERS += \
    BaselineConfigurator.H \
    FringeTrackerGUI.H \

FORMS += FringeTrackerGUI.ui \
    BaselineConfigurator.ui

LIBS += $${LIB} -lamjCom -lamjQCom -lamjWidgets -lamjTime \
-lamjQLog -lamjLogCom -lamjLog
include(../FringeTrackerWidgets/Panels.pri)
INCLUDEPATH += $${INC}
        
# Default rules for deployment.
target.path = $${prefix}/bin
INSTALLS += target
