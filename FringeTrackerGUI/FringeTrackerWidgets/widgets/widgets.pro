QT += widgets
TEMPLATE = lib
TARGET = FringeTrackerWidgets
CONFIG += staticlib c++20
CONFIG -= debug_and_release debug_and_release_target
DESTDIR = $$OUT_PWD
unix: QMAKE_CXXFLAGS += -fPIC

include(../Protocol.pri)

HEADERS += FringeTrackerPanels.H
SOURCES += FringeTrackerPanels.C
FORMS += FringeTrackerCommandPanel.ui \
         PhasorsAveragePanel.ui \
         CalcPowerSpectrumPanel.ui \
         PowerSpectrumAveragePanel.ui \
         PowerSpectrumSmoothPanel.ui \
         AnalyzePowerSpectrumPanel.ui \
         DelayFilterPanel.ui \
         StateMachinesPanel.ui \
         SnrSlidersPanel.ui \
         OutputPanel.ui
