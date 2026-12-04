#ifndef FRINGETRACKERGUI_H
#define FRINGETRACKERGUI_H

#include <QMainWindow>
// #include <QVector>
// #include <QRadioButton>
// #include <QCheckBox>
// #include <QLineEdit>
// #include <QUdpSocket>

#include <amjCom/amjComTCP.H>
#include <amjCom/amjPacket.H>
#include <amjQCom.H>
#include <amjQLog.H>
#include <amjWidgets.H>

#include "../../protocol/include/FringeTrackerProtocol.H"

// #include "../../FringeTracker/include/StateMachine.H"

#include <iostream>

// #define SLIDER_MIN 0
// #define SLIDER_MAX 1000
// #define SNR_MIN 1
// #define SNR_MAX 300

// #define TRACKER_ADDRESS "127.0.0.1"
// #define TRACKER_PORT 27010

QT_BEGIN_NAMESPACE
namespace Ui { class FringeTrackerGUI; }
QT_END_NAMESPACE

class FringeTrackerGUI: public QMainWindow {
  Q_OBJECT

public:
  FringeTrackerGUI(QWidget *parent= nullptr);
  ~FringeTrackerGUI();
  void test() {
    std::cout << "New config " << std::to_string(counter) << std::endl;
    counter++;
  }
signals:
  void signal_update_config(uint32_t, std::vector<std::string>);
  void signal_setFrameRate(QString);

private:
  Ui::FringeTrackerGUI *ui;
  // std::vector<std::string> names;
  amjQCom::ServerEntry *serverEntry;
  amjWidgets::TimeDisplay *timeDisplay;
  amjQLog *messages;
  QLabel *frameRate;
  amjQCom::ClientStatus *clientStatus;
  amjCom::Client client;
  std::mutex mutex_client;
  // int32_t version= -1;
  // std::mutex mutex_version;

  QTimer update_timer;


  int32_t counter= 0;

  // std::vector<FringeTrackerStateMachineConfig> smcs;

  void configEdited();

  void server_updated(QString);
  void client_status(amjCom::Client, amjCom::Status);
  void client_request_update();
  void client_receive(amjCom::Client c, amjCom::Packet &p);
  void new_BaselineNameConfig(const BaselineNameConfig &);

  bool send(amjCom::Packet &);

  // Callback gate: worker threads only queue work while this GUI is alive.
  struct CallbackTarget {
    std::mutex mutex;
    FringeTrackerGUI *receiver= nullptr;
  };
  std::shared_ptr<CallbackTarget> callbackTarget
    = std::make_shared<CallbackTarget>();

  // void update_config(uint32_t, std::vector<std::string>);

  // void slider(int);
  // void state_machine_change();
  // void delay_machine_change();

  // void updateNames(std::vector<std::string>);
};
#endif // FRINGETRACKERGUI_H
