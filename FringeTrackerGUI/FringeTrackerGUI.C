#include "FringeTrackerGUI.H"
#include "ui_FringeTrackerGUI.h"

#include <QMetaObject>
#include <QString>
#include <amjCom/amjComSerialize.H>
#include <amjQCom.H>

#include <cmath>
#include <cstring>
#include <format>

#include "../../FringeTracker/include/StateMachine.H"
#include "../../protocol/include/FringeTrackerFormat.H"
namespace ftf= FringeTrackerFormat;

FringeTrackerGUI::FringeTrackerGUI(QWidget *parent)
  : ObsWindow(QStringLiteral(":27014"), parent, 1000) {
  //  : QMainWindow(parent), ui(new Ui::FringeTrackerGUI),
  //  serverEntry(new amjQCom::ServerEntry),
  //  timeDisplay(new amjWidgets::TimeDisplay),
  //  messages(new amjQLog), frameRate(new QLabel),
  //  clientStatus(new amjQCom::ClientStatus) {
  //ui->setupUi(this);
  //ui->control->insertWidget(0, serverEntry);
  //serverEntry->setDefault(":27014");

  //callbackTarget->receiver= this;

  //connect(serverEntry, &amjQCom::ServerEntry::serverEntered, this,
  //        &FringeTrackerGUI::server_updated);

  // Build two-line statusbar
  // QWidget *container= new QWidget;
  // QVBoxLayout *rows= new QVBoxLayout(container);
  // rows->setContentsMargins(0, 0, 0, 0);
  // rows->setSpacing(2);
  // rows->addWidget(messages);
  // messages->setLocalLogger(amjLog::defaultLogger());
  // QHBoxLayout *bot= new QHBoxLayout;
  // bot->addWidget(timeDisplay);
  // timeDisplay->setShowDate(false);
  // bot->addStretch();
  // bot->addWidget(frameRate);
  // bot->addWidget(new QLabel("/s"));
  // bot->addWidget(clientStatus);
  // rows->addLayout(bot);
  // ui->statusbar->addPermanentWidget(container, 1);

  // connect(this, &FringeTrackerGUI::signal_setFrameRate, frameRate,
  // 	  &QLabel::setText);

  // Connect panels to configEdited()
  connect(ui->fringeTrackerCommandPanel,
          &FringeTrackerCommandPanel::configEdited, this,
          &FringeTrackerGUI::configEdited);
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

    // Configure the status bar to show run status label and receive rate
  auto *contents= new QWidget;
  auto *row= new QHBoxLayout(contents);
  row->setContentsMargins(0, 0, 0, 0);
  row->setSpacing(4);
  processorState= new StateLabel(contents);
  processorState->reserveWidth({ "Stopped", "Running"});
  row->addWidget(processorState);
  row->addStretch(1);
  receiveRate= new RateLabel(contents);
  receiveRate->setTitle(tr("Rcv:"));
  receiveRate->setDecimals(0);
  row->addWidget(processorState);
  row->addStretch();
  row->addWidget(receiveRate);
  static_cast<ObsStatusBar *>(statusBar())->rate()->setTitle(tr("Tr:"));
  static_cast<ObsStatusBar *>(statusBar())->setContents(contents);

  
  // Periodic updates
  connect(this, &ObsMainWindow::updateRequested,
        this, &FringeTrackerGUI::client_request_update);
  
// update_timer.callOnTimeout(this, &FringeTrackerGUI::client_request_update);
  // client_request_update();
  // update_timer.start(1000);
}

#include <iostream>

FringeTrackerGUI::~FringeTrackerGUI(){
  //delete ui;
  closeClient();
}

void FringeTrackerGUI::configEdited() {
  const QObject *s= sender();
  amjCom::Packet p;
  *p.write(1)= 'G';
  write(p, ui->stateMachinesPanel->config().version);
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
  const auto r= send(p);
  if(r != SendResult::Queued)
    amjLog::warn(std::format("Failed to send configuration ({})",
			     SendResult2string(r)));
  // std::lock_guard<std::mutex> lock(mutex_client);
  // if(!client)
  //   return;
  // client->send(p);
}

// void FringeTrackerGUI::server_updated(QString server) {
//   messages->setCommunicator({}, 0);

//   auto target= callbackTarget;
//   auto next= amjCom::TCP::create_client(
//     server.toStdString(),
//     [target](amjCom::Client c, amjCom::Packet &p) {
//       std::lock_guard<std::mutex> lock(target->mutex);
//       auto *gui= target->receiver;
//       if(!gui)
//         return;

//       QMetaObject::invokeMethod(
//         gui, [gui, c, p]() mutable { gui->client_receive(c, p); },
//         Qt::QueuedConnection);
//     },
//     [target](amjCom::Client c, amjCom::Status s) {
//       std::lock_guard<std::mutex> lock(target->mutex);
//       auto *gui= target->receiver;
//       if(!gui)
//         return;

//       QMetaObject::invokeMethod(
//         gui, [gui, c, s] { gui->client_status(c, s); }, Qt::QueuedConnection);
//     });

//   amjCom::Client previous;
//   {
//     std::lock_guard<std::mutex> lock(mutex_client);
//     previous= std::move(client);
//     client= next;
//   }
//   previous.reset();

//   messages->setCommunicator(next, 1000);
//   next->start();
// }

// void FringeTrackerGUI::client_status(amjCom::Client c, amjCom::Status s) {
//   if(c != client)
//     return;// Ignore a callback from a replaced client
//   clientStatus->pushStatus(s);
//   messages->pushStatus(s);
// }

void FringeTrackerGUI::client_request_update() {
  amjCom::Packet p;
  write(p, 'G');
  write(p, ui->stateMachinesPanel->config().version);
  write(p, '\0');
  const auto r= send(p);
  if(r == SendResult::Queued)
    amjLog::debug("Sent UpdateRequest");
  else
    amjLog::debug(std::format("Failed to send ({}) UpdateRequest",
                             SendResult2string(r)));
}

// void FringeTrackerGUI::client_request_update() {
//   amjCom::Packet p;
//   write(p, 'G');
//   int32_t version= ui->stateMachinesPanel->config().version;
//   write(p, version);
//   write(p, '\0');
//   if(!send(p))
//     amjLog::debug(
//       "Could not send 1 s update request because there is no client present");
//   else
//     amjLog::debug("Sent update request with version number "
//                   + std::to_string(version));
// }

bool FringeTrackerGUI::client_receive(amjCom::Packet &p) {
  if(ObsMainWindow::client_receive(p))
    return true;

  char c= p.read(1)[0];
  while(c != '\0') {
    if(c == 'B') {
      BaselineNameConfig b;
      b.read1(p.read(b.size1()));
      b.read2(p.read(b.size2()));
      ui->stateMachinesPanel->config(b);
    } else if(c == 'U') {
      FringeTrackerStatus s;
      s.read(p.read(s.size()));
      emit settime(s.t);
      receiveRate->setRate(s.rrate);
      emit setrate(s.trate);
      switch(s.runstate) {
      case RunState::Stopped:
	processorState->setState("Stopped", QColor("#FFCCCC"));
	break;
      case RunState::Running:
	processorState->setState("Running", QColor("#CCFFCC"));
	break;
      default:
	processorState->setState("Invalid");
	break;
      }
      // emit setrate(...);
      // put all the information from FringeTrackerStatus in its proper place
    } else {
      return false;
    }
    c= p.read(1)[0];
  }
  return true;
}

// void FringeTrackerGUI::client_receive(amjCom::Client _c, amjCom::Packet &p) {
//   // Called on the GUI thread by the queued network callback above
//   if(_c != client)
//     return;// Ignore messages from a replaced client
//   if(messages->receive(p))
//     return;// L replies go to the logging widget
//   char c= p.read(1)[0];
//   while(c != '\0') {
//     if(c == 'B') {
//       BaselineNameConfig b;
//       b.read1(p.read(b.size1()));
//       b.read2(p.read(b.size2()));
//       QMetaObject::invokeMethod(
//         this,
//         [this, b= std::move(b)] {
//           amjLog::debug("New BaselineNameConfig: " + ftf::format(b, 1));
//           ui->stateMachinesPanel->config(b);
//         },
//         Qt::QueuedConnection);
//     } else if(c == 'U') {
//       FringeTrackerStatus s;
//       s.read(p.read(s.size()));
//       // The code which sets the values needs to be updated, but I
//       // decided to first update FringeTrackerGUI to use ObsMainWindow
//       // amjTime T;
//       // T.read(p.read(T.size()));
//       // uint32_t framerate;
//       // read(p, framerate);
//       // QMetaObject::invokeMethod(this, [this, T, framerate] {
//       //   timeDisplay->setTime(T);
//       //   frameRate->setText(QString::number(framerate));
//       // });
//     }
//     c= p.read(1)[0];
//   }
// }

// bool FringeTrackerGUI::send(amjCom::Packet &p) {
//   std::lock_guard<std::mutex> lock(mutex_client);
//   if(!client)
//     return false;
//   client->send(p);
//   return true;
// }

