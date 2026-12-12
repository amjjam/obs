include($$PWD/Protocol.pri)

QT += widgets

INCLUDEPATH += $$PWD

HEADERS += $$PWD/FringeTrackerPanels.H
SOURCES += $$PWD/FringeTrackerPanels.C

FORMS += $$PWD/FringeTrackerCommandPanel.ui \
         $$PWD/PhasorsAveragePanel.ui \
         $$PWD/CalcPowerSpectrumPanel.ui \
         $$PWD/PowerSpectrumAveragePanel.ui \
         $$PWD/PowerSpectrumSmoothPanel.ui \
         $$PWD/AnalyzePowerSpectrumPanel.ui \
         $$PWD/DelayFilterPanel.ui \
         $$PWD/StateMachinesPanel.ui \
         $$PWD/SnrSlidersPanel.ui \
         $$PWD/OutputPanel.ui
	 