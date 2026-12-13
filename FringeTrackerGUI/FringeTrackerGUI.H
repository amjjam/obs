#ifndef FRINGETRACKERGUI_H
#define FRINGETRACKERGUI_H

//#include <QMainWindow>

#include "ObsMainWindow.H"
#include "ObsStatusBar.H"
#include "ui_FringeTrackerGUI.h"

#include <amjCom/amjComTCP.H>
#include <amjCom/amjPacket.H>
#include <amjQCom.H>
#include <amjQLog.H>
#include <amjWidgets.H>

#include "../../protocol/include/FringeTrackerProtocol.H"


#include <iostream>

QT_BEGIN_NAMESPACE
namespace Ui { class FringeTrackerGUI; }
QT_END_NAMESPACE

class FringeTrackerGUI: public ObsWindow<Ui::FringeTrackerGUI> {
  //class FringeTrackerGUI: public QMainWindow {
  Q_OBJECT

public:
  FringeTrackerGUI(QWidget *parent= nullptr);
  ~FringeTrackerGUI();
  void test() {
    std::cout << "New config " << std::to_string(counter) << std::endl;
    counter++;
  }
signals:
  //void signal_update_config(uint32_t, std::vector<std::string>);
  //void signal_setFrameRate(QString);

private:
  StateLabel *processorState;
  RateLabel *receiveRate;
  //Ui::FringeTrackerGUI *ui;
  // std::vector<std::string> names;
  //amjQCom::ServerEntry *serverEntry;
  //amjWidgets::TimeDisplay *timeDisplay;
  //amjQLog *messages;
  //QLabel *frameRate;
  //amjQCom::ClientStatus *clientStatus;
  //amjCom::Client client;
  //std::mutex mutex_client;

  //QTimer update_timer;


  int32_t counter= 0;

  void configEdited();

  //void server_updated(QString);
  //void client_status(amjCom::Client, amjCom::Status);
  void client_request_update();
  bool client_receive(amjCom::Packet &p) override;
  //void client_receive(amjCom::Client c, amjCom::Packet &p);
  //void new_BaselineNameConfig(const BaselineNameConfig &);

  //bool send(amjCom::Packet &);

  // Callback gate: worker threads only queue work while this GUI is alive.
  // struct CallbackTarget {
  //   std::mutex mutex;
  //   FringeTrackerGUI *receiver= nullptr;
  // };
  // std::shared_ptr<CallbackTarget> callbackTarget
  //   = std::make_shared<CallbackTarget>();
};
#endif // FRINGETRACKERGUI_H
