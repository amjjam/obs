# FringeTrackerWidgets/Panels.pri
include(Protocol.pri)
QT += widgets

panel_dir = $$PWD/widgets
INCLUDEPATH += $$panel_dir

HEADERS += $$panel_dir/FringeTrackerPanels.H
SOURCES += $$panel_dir/FringeTrackerPanels.C

FORMS += $$panel_dir/FringeTrackerCommandPanel.ui \
         $$panel_dir/PhasorsAveragePanel.ui \
         $$panel_dir/CalcPowerSpectrumPanel.ui \
         $$panel_dir/PowerSpectrumAveragePanel.ui \
         $$panel_dir/PowerSpectrumSmoothPanel.ui \
         $$panel_dir/AnalyzePowerSpectrumPanel.ui \
         $$panel_dir/DelayFilterPanel.ui \
         $$panel_dir/StateMachinesPanel.ui \
         $$panel_dir/SnrSlidersPanel.ui \
         $$panel_dir/OutputPanel.ui
	 