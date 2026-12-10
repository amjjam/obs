#ifndef DATAPROCESSORGUI_H
#define DATAPROCESSORGUI_H

#include "ObsMainWindow.H"
#include "ObsStatusBar.H"
#include "ui_DataProcessorGUI.h"

class DataProcessorGUI: public ObsWindow<Ui::DataProcessorGUI> {
  Q_OBJECT

public:
  DataProcessorGUI(QWidget *parent= nullptr);
  ~DataProcessorGUI() override;
private:
  int32_t version;
  QLabel *processorState;
  RateLabel *receiveRate;

  void send_phasorscommand(PhasorsCommand);
  void send_dataprocessorbaselineconfig();
  void send_biascommand(BiasCommand);
  void send_biasstatusrequest();
  void send_filecommand(FileCommand);
  void send_filestatusrequest();

  void writeUpdateRequest(amjCom::Packet &) override;

  bool client_receive(amjCom::Packet &) override;
};
#endif// DATAPROCESSORGUI_H
