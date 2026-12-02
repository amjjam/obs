QT += core gui widgets

isEmpty(prefix){
  prefix=/opt/obs
}
isEmpty(INC){
  INC=/opt/amj/include /opt/amj/include/amjCom/ /opt/asio/include
}
isEmpty(LIB){
  LIB=-L/opt/amj/lib
}

CONFIG += c++17
TEMPLATE = app


SOURCES += \
  main.C \
  DataStreamerGUI.C

HEADERS += \
  DataStreamerGUI.H \
  DataStreamerProtocol.H

FORMS += \
  DataStreamerGUI.ui

LIBS += $${LIB} -lamjQLog -lamjLogCom -lamjLog -lamjQCom -lamjWidgets -lamjCom -lamjTime
#INCLUDEPATH += $${INC}
INCLUDEPATH += \
  /opt/amj/include \
  /opt/amj/include/amjCom \
  /opt/asio/include

TARGET = DataStreamerGUI

target.path=$${prefix}/bin
!isEmpty(target.path): INSTALLS += target


message("INC = $$INC")
message("INCLUDEPATH = $$INCLUDEPATH")
