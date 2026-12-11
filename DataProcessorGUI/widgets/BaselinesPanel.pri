QT += widgets

INCLUDEPATH += "$$PWD" "$$PWD/../../protocol/include"
HEADERS += "$$PWD/BaselinesPanel.H" \
           "$$PWD/DataProcessorBaselineConfig.H" \
           "$$PWD/../../protocol/include/BaselinesConfig.H"
SOURCES += "$$PWD/BaselinesPanel.C"
FORMS += "$$PWD/BaselinesPanel.ui"
