#include "../protocol/include/DataProcessorFormat.H"
namespace dpf= DataProcessorFormat;
#include "../protocol/include/DataProcessorProtocol.H"
#include "DataProcessorGUI.H"

#include <QByteArray>
#include <QFileDialog>
#include <cstdint>

DataProcessorGUI::DataProcessorGUI(QWidget *parent)
  : ObsWindow(QStringLiteral(":27013"), parent) {

  // Connect PhasorsCommandPanel to send function
  connect(ui->phasorsCommandPanel, &PhasorsCommandPanel::command, this,
          &DataProcessorGUI::send_phasorscommand);

  // Connect DataProcessorBaselinePanel to send function
  connect(ui->baselinesPanel, &BaselinesPanel::configEdited, this,
          &DataProcessorGUI::send_baselineconfig);

  // Connect BiasRecordingPanel signals to functions
  connect(ui->biasRecordingPanel, &BiasRecordingPanel::command, this,
          &DataProcessorGUI::send_biascommand);
  connect(ui->biasRecordingPanel, &BiasRecordingPanel::request, this,
          &DataProcessorGUI::send_biasstatusrequest);

  // Connect file recording panel
  connect(ui->fileRecordingPanel, &FileRecordingPanel::command, this,
          &DataProcessorGUI::send_filecommand);
  connect(ui->fileRecordingPanel, &FileRecordingPanel::request, this,
          &DataProcessorGUI::send_filestatusrequest);

  // Configure the status bar to show run status label and receive rate
  auto *contents= new QWidget;
  auto *row= new QHBoxLayout(contents);
  row->setContentsMargins(0, 0, 0, 0);
  row->setSpacing(4);
  processorState= new StateLabel(contents);
  processorState->reserveWidth({ "Stopped", "Phasors", "Bias" });
  row->addWidget(processorState);
  row->addStretch(1);
  // processorState= new QLabel(QStringLiteral("—"), contents);
  // const auto fm= processorState->fontMetrics();
  // processorState->setMinimumWidth(qMax(fm.horizontalAdvance(tr("Stopped")),
  //                                      fm.horizontalAdvance(tr("Phasors"))));
  // processorState->setAlignment(Qt::AlignCenter);
  receiveRate= new RateLabel(contents);
  receiveRate->setTitle(tr("Rcv:"));
  receiveRate->setDecimals(0);
  row->addWidget(processorState);
  row->addStretch();
  row->addWidget(receiveRate);
  static_cast<ObsStatusBar *>(statusBar())->rate()->setTitle(tr("Tr:"));
  static_cast<ObsStatusBar *>(statusBar())->setContents(contents);

  // Stops and starts BiasRecordingPanel and FileRecordingPanel polling
  // in connection with network connects and disconnects
  connect(this, &ObsMainWindow::setclientstatus, this,
          [bias= ui->biasRecordingPanel, file= ui->fileRecordingPanel,
           wasConnected= false](const amjCom::Status &s) mutable {
            if(!s) {
              wasConnected= false;
              bias->communicationError();
              file->communicationError();
              return;
            }
            if(wasConnected)
              return;

            wasConnected= true;
            bias->refreshStatus();
            file->refreshStatus();
          });

  // Handler for regular update requests. Sends request to DataProcessor
  connect(this, &ObsMainWindow::updateRequested, this,
          &DataProcessorGUI::send_updaterequest);
}

DataProcessorGUI::~DataProcessorGUI() {
  closeClient();
}

void DataProcessorGUI::send_phasorscommand(PhasorsCommand c) {
  amjCom::Packet p;
  write(p, 'P');
  c.write(p.write(c.size()));
  if(const SendResult r= send(p); r == SendResult::Queued)
    amjLog::info(std::format("Sent PhasorsCommand: {}", dpf::format(c, 1)));
  else
    amjLog::warn(std::format("Failed sending ({}) PhasorsCommand: {}",
                             SendResult2string(r), dpf::format(c, 1)));
}

void DataProcessorGUI::send_baselineconfig() {
  BaselinesConfig c= ui->baselinesPanel->config();
  amjCom::Packet p;
  write(p, 'C');
  c.write(p.write(c.size()));
  if(const SendResult r= send(p); r == SendResult::Queued)
    amjLog::info(
      std::format("Sent DataProcessorBaselineConfig: version={}, {}",
                  c.version, dpf::format(c, 1)));
  else
    amjLog::warn(
      std::format("Failed sending ({}) DataProcessorBaselinesCommand: "
                  "version={}, {}",
                  SendResult2string(r), c.version, dpf::format(c, 1)));
}

void DataProcessorGUI::send_biascommand(BiasCommand c) {
  amjCom::Packet p;
  write(p, 'B');
  write(p, 'C');
  c.write(p.write(c.size()));
  if(const SendResult r= send(p); r == SendResult::Queued)
    amjLog::info(std::format("Sent BiasCommand: {}", dpf::format(c, 1)));
  else
    amjLog::warn(std::format("Failed sending ({}) BiasCommand: {}",
                             SendResult2string(r), dpf::format(c, 1)));
}

void DataProcessorGUI::send_biasstatusrequest() {
  amjCom::Packet p;
  write(p, 'B');
  write(p, 'U');
  BiasStatusRequest c;
  c.write(p.write(c.size()));
  if(const SendResult r= send(p); r == SendResult::Queued)
    amjLog::debug(std::format("Sent BiasStatusRequest: {}", dpf::format(c, 1)));
  else {
    amjLog::debug(std::format("Failed to send ({}) BiasStatusRequest : {}",
                              SendResult2string(r), dpf::format(c, 1)));
    ui->biasRecordingPanel->communicationError();
  }
}

void DataProcessorGUI::send_filecommand(FileCommand c) {
  amjCom::Packet p;
  write(p, 'F');
  write(p, 'C');
  c.write(p.write(c.size()));
  if(const SendResult r= send(p); r == SendResult::Queued)
    amjLog::info(std::format("Sent FileCommnad: {}", dpf::format(c, 1)));
  else
    amjLog::warn(std::format("Failed to send ({}) FileCommand : {}",
                             SendResult2string(r), dpf::format(c, 1)));
}

void DataProcessorGUI::send_filestatusrequest() {
  amjCom::Packet p;
  write(p, 'F');
  write(p, 'U');
  FileStatusRequest c;
  c.write(p.write(c.size()));
  if(const SendResult r= send(p); r == SendResult::Queued)
    amjLog::debug(std::format("Send FileStatusREquest: {}", dpf::format(c, 1)));
  else {
    amjLog::debug(std::format("Failed to send ({}) FileStatusRequest: {}",
                              SendResult2string(r), dpf::format(c, 1)));
    ui->fileRecordingPanel->communicationError();
  }
}

void DataProcessorGUI::send_updaterequest() {
  amjCom::Packet p;
  write(p, 'U');
  if(const SendResult r= send(p); r == SendResult::Queued)
    amjLog::debug("Send UpdateRequest");
  else
    amjLog::debug(
      std::format("Failed to send ({}) UpdateRequest", SendResult2string(r)));
}

// void DataProcessorGUI::writeUpdateRequest(amjCom::Packet &p) {
//   write(p, 'U');
// }

bool DataProcessorGUI::client_receive(amjCom::Packet &p) {
  if(ObsMainWindow::client_receive(p))
    return true;

  uint8_t c;
  read(p, c);
  switch(c) {
  case 'B': {
    BiasStatus b;
    b.read(p.read(b.size()));
    ui->biasRecordingPanel->status(b);
    break;
  }
  case 'F': {
    // fill in later
    break;
  }
  case 'U': {
    DataProcessorStatus s;
    s.read(p.read(s.size()));
    static_cast<ObsStatusBar *>(statusBar())->timeDisplay()->setTime(s.t);
    static_cast<ObsStatusBar *>(statusBar())->rate()->setRate(s.fpst);
    receiveRate->setRate(s.fpsr);
    // const char *text;
    switch(s.state) {
    case StateType::Stop:
      processorState->setState("Stopped", QColor("#FFCCCC"));
      break;
    case StateType::Phasors:
      processorState->setState("Phasors", QColor("#CCFFCC"));
      break;
    case StateType::Bias:
      processorState->setState("Bias", QColor("#FFF4B3"));
      break;
    default:
      processorState->setState("Invalid");
      break;
    }
    // switch(s.state) {
    // case StateType::Stop:
    //   text= "Stopped";
    //   break;
    // case StateType::Phasors:
    //   text= "Phasors";
    //   break;
    // case StateType::Bias:
    //   text= "Bias";
    //   break;
    // default:
    //   text= "Invalid";
    //   break;
    // }
    // processorState->setText(text);
    if(s.version != ui->baselinesPanel->get_version()) {
      amjLog::warn(std::format("Version mismatch: On DataProcessorGUI: {}, "
                               "on DataProcessor: {}. Sending update.",
                               ui->baselinesPanel->get_version(), s.version));
      send_baselineconfig();
    }
    break;
  }
  default: {
    amjLog::error(std::format("Received unknown packet type: 0x{:02X}",
                              static_cast<int>(c)));
    return false;
  }
  }
  return true;
}
