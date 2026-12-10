QT       += core gui
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

isEmpty(prefix){
  prefix=/opt/obs
}
isEmpty(INC){
  INC=/opt/amj/include /opt/amj/include/amjCom/ /opt/QCustomPlot/include /opt/asio/include
}
isEmpty(LIB){
  LIB=-L/opt/amj/lib -L/opt/QCustomPlot/lib
}


CONFIG += c++20

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += main.C \
    DataProcessorGUI.C \
    ../protocol/src/DataProcessorProtocol.C \
    ../protocol/src/DataProcessorFormat.C

include($$PWD/widgets/DataProcessorBaselinesPanel.pri)
include($$PWD/widgets/BiasRecordingPanel.pri)
include(../widgets/ObsStatusBar/ObsStatusBar.pri)
include(../widgets/ObsMainWindow/ObsMainWindow.pri)
include($$PWD/widgets/PhasorsCommandPanel.pri)
include($$PWD/widgets/FileRecordingPanel.pri)

HEADERS += DataProcessorGUI.H

FORMS += DataProcessorGUI.ui

LIBS += $${LIB} -lamjCom -lamjTime -lamjQCom -lamjWidgets

INCLUDEPATH += $${INC}

# Default rules for deployment.
target.path=$${prefix}/bin
!isEmpty(target.path): INSTALLS += target
