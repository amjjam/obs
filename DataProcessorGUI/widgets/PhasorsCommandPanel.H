#ifndef PHASORSCOMMANDPANEL_H
#define PHASORSCOMMANDPANEL_H

#include "../../protocol/include/DataProcessorProtocol.H"

#include <QWidget>

class PhasorsCommandPanel:public QWidget{
  Q_OBJECT

public:
  explicit PhasorsCommandPanel(QWidget *parent=nullptr);

signals:
  void command(PhasorsCommand phasors);
};

#endif
