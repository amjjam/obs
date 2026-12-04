#include "FringeTrackerGUI.H"
#include "ui_FringeTrackerGUI.h"

#include <QMetaObject>
#include <QString>
#include <amjCom/amjComSerialize.H>
#include <amjQCom.H>

#include <cmath>
#include <cstring>

#include "../../FringeTracker/include/StateMachine.H"
#include "../../protocol/include/FringeTrackerFormat.H"
namespace ftf= FringeTrackerFormat;

FringeTrackerGUI::FringeTrackerGUI(QWidget *parent)
  : QMainWindow(parent), ui(new Ui::FringeTrackerGUI),
    serverEntry(new amjQCom::ServerEntry),
    timeDisplay(new amjWidgets::TimeDisplay),
    messages(new amjQLog), frameRate(new QLabel),
    clientStatus(new amjQCom::ClientStatus) {
  ui->setupUi(this);
  ui->control->insertWidget(0, serverEntry);
  serverEntry->setDefault(":27014");

  callbackTarget->receiver= this;

  connect(serverEntry, &amjQCom::ServerEntry::serverEntered, this,
          &FringeTrackerGUI::server_updated);

  // Build two-line statusbar
  QWidget *container= new QWidget;
  QVBoxLayout *rows= new QVBoxLayout(container);
  rows->setContentsMargins(0, 0, 0, 0);
  rows->setSpacing(2);
  rows->addWidget(messages);
  messages->setLocalLogger(amjLog::defaultLogger());
  QHBoxLayout *bot= new QHBoxLayout;
  bot->addWidget(timeDisplay);
  timeDisplay->setShowDate(false);
  bot->addStretch();
  bot->addWidget(frameRate);
  bot->addWidget(new QLabel("/s"));
  bot->addWidget(clientStatus);
  rows->addLayout(bot);
  ui->statusbar->addPermanentWidget(container, 1);

  // ui->statusbar->addWidget(timeDisplay);
  // timeDisplay->setShowDate(false);
  // ui->statusbar->addWidget(messages, 1);
  // ui->statusbar->addPermanentWidget(new QLabel("Frames/s: "));
  // ui->statusbar->addPermanentWidget(frameRate);
  // ui->statusbar->addPermanentWidget(clientStatus);
  connect(this, &FringeTrackerGUI::signal_setFrameRate, frameRate,
	  &QLabel::setText);

  // connect(this, &FringeTrackerGUI::signal_update_config, this,
  //         &FringeTrackerGUI::update_config);

  // Connect panels to configEdited()
  connect(ui->phasorsAveragePanel, &PhasorsAveragePanel::configEdited, this,
          &FringeTrackerGUI::configEdited);
  connect(ui->calcPowerSpectrumPanel, &CalcPowerSpectrumPanel::configEdited,
          this, &FringeTrackerGUI::configEdited);
  connect(ui->powerSpectrumAveragePanel,
          &PowerSpectrumAveragePanel::configEdited, this,
          &FringeTrackerGUI::configEdited);
  connect(ui->powerSpectrumSmoothPanel,
          &PowerSpectrumSmoothPanel::configEdited, this,
          &FringeTrackerGUI::configEdited);
  connect(ui->analyzePowerSpectrumPanel,
          &AnalyzePowerSpectrumPanel::configEdited, this,
          &FringeTrackerGUI::configEdited);
  connect(ui->delayFilterPanel, &DelayFilterPanel::configEdited, this,
          &FringeTrackerGUI::configEdited);
  connect(ui->stateMachinesPanel, &StateMachinesPanel::configEdited, this,
          &FringeTrackerGUI::configEdited);
  connect(ui->outputPanel, &OutputPanel::configEdited, this,
          &FringeTrackerGUI::configEdited);

  // Connect the SNR sliders panel to the State Machines panel
  connect(ui->stateMachinesPanel, &StateMachinesPanel::selectedSnrChanged,
          ui->snrSlidersPanel, &SnrSlidersPanel::setSelectedBaseline);
  connect(ui->snrSlidersPanel, &SnrSlidersPanel::snrFoundEdited,
          ui->stateMachinesPanel, &StateMachinesPanel::setSelectedSnrFound);
  connect(ui->snrSlidersPanel, &SnrSlidersPanel::snrLostEdited,
          ui->stateMachinesPanel, &StateMachinesPanel::setSelectedSnrLost);
  connect(ui->snrSlidersPanel, &SnrSlidersPanel::mouseEditActiveChanged,
          ui->stateMachinesPanel, &StateMachinesPanel::setSnrMouseEditActive);
  ui->stateMachinesPanel->publishSelectedSnr();

  // Test baseline configuration setup
  BaselineNameConfig c;
  c.version= -1;
  c.names= { "Baseline 1", "Baseline 2", "Baseline 3" };
  ui->stateMachinesPanel->config(c);
  connect(ui->stateMachinesPanel, &StateMachinesPanel::configEdited, this,
          &FringeTrackerGUI::test);

  update_timer.callOnTimeout(this, &FringeTrackerGUI::client_request_update);
  client_request_update();
  update_timer.start(1000);
}

#include <iostream>

FringeTrackerGUI::~FringeTrackerGUI(){
  delete ui;
}

void FringeTrackerGUI::configEdited() {
  const QObject *s= sender();
  amjCom::Packet p;
  *p.write(1)= 'G';
  {
    // std::lock_guard<std::mutex> lock(mutex_version);
    write(p, ui->stateMachinesPanel->config().version);
    // memcpy(p.write(sizeof(uint32_t)), &version, sizeof(uint32_t));
  }
  if(s == ui->fringeTrackerCommandPanel) {
    *p.write(1)= '1';
    FringeTrackerCommand c= ui->fringeTrackerCommandPanel->config();
    c.write(p.write(c.size()));
    amjLog::debug("FringeTrckerCommand: " + ftf::format(c, 1));
  } else if(s == ui->phasorsAveragePanel) {
    *p.write(1)= '2';
    PhasorsAverageConfig c= ui->phasorsAveragePanel->config();
    c.write(p.write(c.size()));
    amjLog::debug("PhasorsAverageConfig: " + ftf::format(c, 1));
  } else if(s == ui->calcPowerSpectrumPanel) {
    *p.write(1)= '3';
    CalcPowerSpectrumConfig c= ui->calcPowerSpectrumPanel->config();
    c.write(p.write(c.size()));
    amjLog::debug("CalcPowerSpectrumConfig: " + ftf::format(c, 1));
  } else if(s == ui->powerSpectrumAveragePanel) {
    *p.write(1)= '4';
    PowerSpectrumAverageConfig c= ui->powerSpectrumAveragePanel->config();
    c.write(p.write(c.size()));
    amjLog::debug("PowerSpectrumAverageConfig: " + ftf::format(c, 1));
  } else if(s == ui->powerSpectrumSmoothPanel) {
    *p.write(1)= '5';
    PowerSpectrumSmoothingConfig c= ui->powerSpectrumSmoothPanel->config();
    c.write(p.write(c.size()));
    amjLog::debug("PowerSpectrumSmoothingConfig: " + ftf::format(c, 1));
  } else if(s == ui->analyzePowerSpectrumPanel) {
    *p.write(1)= '6';
    AnalyzePowerSpectrumConfig c= ui->analyzePowerSpectrumPanel->config();
    c.write(p.write(c.size()));
    amjLog::debug("AnalyzePowerSpectrumConfig: " + ftf::format(c, 1));
  } else if(s == ui->delayFilterPanel) {
    *p.write(1)= '7';
    DelayFilterConfig c= ui->delayFilterPanel->config();
    c.write(p.write(c.size()));
    amjLog::debug("DelayFilterConfig: " + ftf::format(c, 1));
  } else if(s == ui->stateMachinesPanel) {
    std::cout << "ui->stateMachinesPanel" << std::endl;
    *p.write(1)= '8';
    StateMachinesConfig c= ui->stateMachinesPanel->config();
    c.write(p.write(c.size()));
    amjLog::debug("StateMachinesConfig: " + ftf::format(c, 1));
    std::cout << "StateMachineConfig.size()=" << c.size() << std::endl;
  } else if(s == ui->outputPanel) {
    *p.write(1)= '9';
    OutputConfig c= ui->outputPanel->config();
    c.write(p.write(c.size()));
    amjLog::debug("OutputConfig " + ftf::format(c, 1));
  }
  *p.write(1)= '\0';
  std::lock_guard<std::mutex> lock(mutex_client);
  if(!client)
    return;
  client->send(p);
}

// void FringeTrackerGUI::server_updated(QString server) {
//   std::lock_guard<std::mutex> lock(mutex_client);
//   messages->setCommunicator({},0);
//   client.reset();
//   client= amjCom::TCP::create_client(
//     server.toStdString(),
//     [this](amjCom::Client c, amjCom::Packet &p) { client_receive(c, p); },
//     [this](amjCom::Client, amjCom::Status s) { clientStatus->pushStatus(s);
//     });
//   client->start();
// }

void FringeTrackerGUI::server_updated(QString server) {
  messages->setCommunicator({}, 0);

  auto target= callbackTarget;
  auto next= amjCom::TCP::create_client(
    server.toStdString(),
    [target](amjCom::Client c, amjCom::Packet &p) {
      std::lock_guard<std::mutex> lock(target->mutex);
      auto *gui= target->receiver;
      if(!gui)
        return;

      QMetaObject::invokeMethod(
        gui, [gui, c, p]() mutable { gui->client_receive(c, p); },
        Qt::QueuedConnection);
    },
    [target](amjCom::Client c, amjCom::Status s) {
      std::lock_guard<std::mutex> lock(target->mutex);
      auto *gui= target->receiver;
      if(!gui)
        return;

      QMetaObject::invokeMethod(
        gui, [gui, c, s] { gui->client_status(c, s); }, Qt::QueuedConnection);
    });

  amjCom::Client previous;
  {
    std::lock_guard<std::mutex> lock(mutex_client);
    previous= std::move(client);
    client= next;
  }
  previous.reset();

  messages->setCommunicator(next, 1000);
  next->start();
}

void FringeTrackerGUI::client_status(amjCom::Client c, amjCom::Status s) {
  if(c != client)
    return;// Ignore a callback from a replaced client
  clientStatus->pushStatus(s);
  messages->pushStatus(s);
}

void FringeTrackerGUI::client_request_update() {
  amjCom::Packet p;
  write(p, 'G');
  int32_t version= ui->stateMachinesPanel->config().version;
  {
    // std::lock_guard<std::mutex> lock(mutex_version);
    write(p, version);
  }
  write(p, '\0');
  if(!send(p))
    amjLog::debug(
      "Could not send 1 s update request because there is no client present");
  else
    amjLog::debug("Sent update request with version number "
                  + std::to_string(version));
}

void FringeTrackerGUI::client_receive(amjCom::Client _c, amjCom::Packet &p) {
  // Called on the GUI thread by the queued network callback above
  if(_c != client)
    return;// Ignore messages from a replaced client
  if(messages->receive(p))
    return;// L replies go to the logging widget
  char c= p.read(1)[0];
  while(c != '\0') {
    if(c == 'B') {
      BaselineNameConfig b;
      b.read1(p.read(b.size1()));
      b.read2(p.read(b.size2()));
      QMetaObject::invokeMethod(this,
                                &FringeTrackerGUI::new_BaselineNameConfig,
                                Qt::QueuedConnection, b);
      // QMetaObject::invokeMethod(
      //  this, [this, b= std::move(b)] { ui->stateMachinesPanel->config(b); },
      //  Qt::QueuedConnection);
    } else if(c == 'U') {
      amjTime T;
      T.read(p.read(T.size()));
      uint32_t framerate;
      read(p, framerate);
      QMetaObject::invokeMethod(this, [this, T, framerate] {
        timeDisplay->setTime(T);
        frameRate->setText(QString::number(framerate));
      });
    }
    c= p.read(1)[0];
  }
}

void FringeTrackerGUI::new_BaselineNameConfig(const BaselineNameConfig &b) {
  ui->stateMachinesPanel->config(b);
  amjLog::debug("New BaselineNameConfig: " + ftf::format(b, 1));
  StateMachinesConfig c= ui->stateMachinesPanel->config();
  amjCom::Packet p;
  write(p, 'G');
  write(p, c.version);
  c.write(p.write(c.size()));
  if(send(p))
    amjLog::debug("Sent new StateMachinesConfig: " + ftf::format(c, 1));
  else
    amjLog::warn("Could not send updated StateMachinesConfig because there is "
                 "no client present");
}

bool FringeTrackerGUI::send(amjCom::Packet &p) {
  std::lock_guard<std::mutex> lock(mutex_client);
  if(!client)
    return false;
  client->send(p);
  return true;
}

// void FringeTrackerGUI::update_config(
//   uint32_t new_version, std::vector<std::string> new_baselinenames) {
// // Need mutex to protect version **************************************
// for(int i= 0; i < baselineButtons.size(); i++) {
//   if(i < new_baselinenames.size()) {
//     baselineButtons[i]->setEnabled(true);
//     baselineButtons[i]->setText(
//       QString::fromStdString(new_baselinenames[i]));
//     baselineCheckBoxes[i]->setEnabled(true);
//     baselineFoundSNRs[i]->setEnabled(true);
//     baselineLostSNRs[i]->setEnabled(true);
//   } else {
//     baselineButtons[i]->setEnabled(false);
//     baselineButtons[i]->setText("");
//     baselineCheckBoxes[i]->setEnabled(false);
//     baselineCheckBoxes[i]->setChecked(false);
//     baselineFoundSNRs[i]->setEnabled(false);
//     baselineLostSNRs[i]->setEnabled(false);
//   }
// }
//   version= new_version;
// }

// void FringeTrackerGUI::state_machine_change() {
//   amjCom::Packet p;
//   char c= 'C';
//   write(p, c);
//   {
//     std::lock_guard<std::mutex> lock(version_mutex);
//     write(p, version);
//   }
//   write(p, version);
//   c= 'S';
//   write(p, c);
//   // std::vector<FringeTrackerStateMachineConfig> configs;
//   // for(int i= 0; i < names.size(); i++) {
//   //   configs.push_back(FringeTrackerStateMachineConfig());
//   //   // fill each state machine config from GUI
//   // }
//   {
//     std::lock_guard<std::mutex> lock(client_mutex);
//     if(client)
//       client->send(p);
//   }
// }

// void FringeTrackerGUI::slider(int v){
// float
// snr=exp((float)(v-SNR_MIN)/(float)(SLIDER_MAX-SLIDER_MIN)*(log(SNR_MAX)-log(SNR_MIN))+log(SNR_MIN));
//  for(int i=0;i<baselineFoundSNRs.size();i++)
//    if(baselineButtons[i]->isChecked()){
//      if(sender()==ui->verticalSlider_found)
//        baselineFoundSNRs[i]->setText(QString::number(snr));
//      else
//        baselineLostSNRs[i]->setText(QString::number(snr));
//   }
//}

// void FringeTrackerGUI::ftsm_ui(){
//   std::cout << "ftsm_ui()" << std::endl;
//   ftsm_write();
//   ftsm_send();
// }

// void FringeTrackerGUI::ftsm_write(){
//   std::cout << "ftsm_write()" << std::endl;
//   Qt::CheckState checkstate;
//   smcs.resize(names.size());
//   for(unsigned int i=0;i<smcs.size();i++){
//     checkstate=baselineCheckBoxes[i]->checkState();
//     if(checkstate==Qt::Unchecked)
//       smcs[i].onoff=0;
//     else
//       smcs[i].onoff=1;
//     smcs[i].snrFound=baselineFoundSNRs[i]->text().toFloat();
//     smcs[i].snrLost=baselineLostSNRs[i]->text().toFloat();
//     smcs[i].holdSearch=ui->lineEdit_search->text().toInt();
//     smcs[i].holdFound=ui->lineEdit_found->text().toInt();
//     smcs[i].holdLost=ui->lineEdit_lost->text().toInt();
//     smcs[i].searchAMax=ui->lineEdit_Amax->text().toFloat();
//     smcs[i].searchAMin=ui->lineEdit_Amin->text().toFloat();
//     smcs[i].searchStepSize=ui->lineEdit_step->text().toFloat();
//     smcs[i].searchFactor=ui->lineEdit_factor->text().toFloat();
//     smcs[i].maxGD=ui->lineEdit_max->text().toFloat();
//     smcs[i].gain=ui->lineEdit_gain->text().toFloat();
//   }
// }

// void FringeTrackerGUI::ftsm_send(){
//   // std::cout << "ftsm_send()" << std::endl;
//   // QByteArray data;
//   // QNetworkDatagram datagram;
//   // amjPacket packet;
//   // std::cout << names.size() << std::endl;
//   // packet << (int)names.size();
//   // for(unsigned int i=0;i<names.size();i++)
//   //   smcs[i].write(packet.write(smcs[i].size()));
//   // std::cout << "packet.size()=" << packet.size() << std::endl;
//   // data.resize(packet.size());
//   // memcpy(data.data(),packet._data(),packet.size());
//   // datagram.setData(data);
//   // datagram.setDestination(address,FTSM_DESTINATION_PORT);
//   // ftsm->writeDatagram(datagram);
//   // std::cout << datagram.data()[0] << " " << datagram.data()[1] << " " <<
//   // datagram.data()[2] << " " << datagram.data()[3] << std::endl;
// }

// void FringeTrackerGUI::ftsm_receive(){
//   // std::cout << "ftsm_receive()" << std::endl;
//   // QNetworkDatagram datagram;
//   // amjPacket packet;
//   // std::vector<std::string> names;
//   // std::vector<FringeTrackerStateMachineConfig> smcs;
//   // while(ftsm->hasPendingDatagrams()){
//   //   datagram=ftsm->receiveDatagram();
//   //   packet.clear();
//   //   std::cout << "datagram: " << datagram.data().size() << std::endl;
//   //
//   memcpy(packet.write(datagram.data().size()),datagram.data().data(),datagram.data().size());
//   //   packet.reset();
//   //   packet >> names;
//   //   smcs.resize(names.size());
//   //   for(unsigned int i=0;i<names.size();i++){
//   //     smcs[i].read(packet.read(smcs[i].size()));
//   //     //smcs[i].print();
//   //   }
//   // }
//   // updateNames(names);

//   // if(smcs!=FringeTrackerGUI::smcs){
//   //   // ui->widget_LED->set(LED_YELLOW);
//   //   // ui->widget_LED->resetWatchdog();
//   //   std::cout << "TrackerController::smcs.size()="
//   //             << FringeTrackerGUI::smcs.size()
//   //             << ", smcs.size()=" << smcs.size() << std::endl;
//   //   for(int i= 0; i < FringeTrackerGUI::smcs.size(); i++) {
//   //     std::cout << "TrackerController::smcs[" << i << "]" << std::endl;
//   //     FringeTrackerGUI::smcs[i].print();
//   //   }
//   //     for(int i=0;i<smcs.size();i++){
//   //       std::cout << "smcs[" << i << "]" << std::endl;
//   //       smcs[i].print();
//   //     }
//   // }
//   // else{
//   //   // ui->widget_LED->set(LED_GREEN);
//   //   // ui->widget_LED->resetWatchdog();
//   // }
// }

// void FringeTrackerGUI::updateNames(std::vector<std::string> _names){
//  if(_names==names)
//    return;
//  names=_names;
//  for(unsigned int i=0;i<names.size();i++){
//  baselineButtons[i]->setText(QString::fromStdString(names[i]));
//  baselineButtons[i]->setEnabled(true);
//  baselineCheckBoxes[i]->setEnabled(true);
//  baselineFoundSNRs[i]->setEnabled(true);
//  baselineLostSNRs[i]->setEnabled(true);
// }
//  for(unsigned int i=names.size();i<(unsigned
//  int)baselineButtons.size();i++){
//    baselineButtons[i]->setText("");
//    baselineButtons[i]->setDisabled(true);
//    baselineCheckBoxes[i]->setDisabled(true);
//    baselineCheckBoxes[i]->setCheckState(Qt::CheckState::Unchecked);
//    baselineFoundSNRs[i]->setDisabled(true);
//    baselineLostSNRs[i]->setDisabled(true);
//  }
//}
