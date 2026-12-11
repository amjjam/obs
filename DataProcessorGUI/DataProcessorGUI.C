#include "../protocol/include/DataProcessorFormat.H"
namespace dpf= DataProcessorFormat;
#include "../protocol/include/DataProcessorProtocol.H"
#include "DataProcessorGUI.H"

#include <QByteArray>
#include <QFileDialog>
#include <cstdint>

DataProcessorGUI::DataProcessorGUI(QWidget *parent)
  : ObsWindow(QStringLiteral(":27013"), parent), version(1) {

  // Connect PhasorsCommandPanel to send function
  connect(ui->phasorsCommandPanel, &PhasorsCommandPanel::command, this,
          &DataProcessorGUI::send_phasorscommand);

  // Connect DataProcessorBaselinePanel to send function
  connect(ui->dataProcessorBaselinesPanel,
          &DataProcessorBaselinesPanel::configEdited, this,
          &DataProcessorGUI::send_dataprocessorbaselineconfig);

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
  processorState= new QLabel(QStringLiteral("—"), contents);
  const auto fm= processorState->fontMetrics();
  processorState->setMinimumWidth(qMax(fm.horizontalAdvance(tr("Stopped")),
                                       fm.horizontalAdvance(tr("Phasors"))));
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
}

DataProcessorGUI::~DataProcessorGUI() {
  closeClient();
}

void DataProcessorGUI::send_phasorscommand(PhasorsCommand c) {
  amjCom::Packet p;
  write(p, 'P');
  c.write(p.write(c.size()));
  SendResult r;
  switch(r= send(p)) {
  case SendResult::Queued: {
    amjLog::info(std::format("Sent PhasorsCommand: {}", dpf::format(c, 1)));
    break;
  }
  default:
    amjLog::warn(std::format("Failed sending ({}) PhasorsCommand: {}",
                             SendResult2string(r), dpf::format(c, 1)));
  }
}

void DataProcessorGUI::send_dataprocessorbaselineconfig() {
  std::vector<DataProcessorBaselineConfig> c
    = ui->dataProcessorBaselinesPanel->config();
  amjCom::Packet p;
  write(p, (uint8_t)DATAPROCESSORBASELINECONFIG);
  write(p, version);
  version++;
  size_t n= c.size();
  write(p, static_cast<uint32_t>(n));
  for(size_t i= 0; i < n; i++)
    c[i].write(p.write(c[i].size()));
  SendResult r;
  switch(r= send(p)) {
  case SendResult::Queued:
    amjLog::info(
      std::format("Sent DataProcessorBaselineConfig: version={}, {}", version,
                  dpf::format(c, 1)));
    break;
  default:
    amjLog::warn(
      std::format("Failed sending ({}) DataProcessorBaselinesCommand: "
                  "version={}, {}",
                  SendResult2string(r), version, dpf::format(c, 1)));
  }
}

void DataProcessorGUI::send_biascommand(BiasCommand c) {
  amjCom::Packet p;
  write(p, (uint8_t)BIASCOMMAND);
  c.write(p.write(c.size()));
  SendResult r;
  switch(r= send(p)) {
  case SendResult::Queued:
    amjLog::info(std::format("Sent BiasCommand: {}", dpf::format(c, 1)));
    break;
  default:
    amjLog::warn(std::format("Failed sending ({}) BiasCommand: {}",
                             SendResult2string(r), dpf::format(c, 1)));
  }
}

void DataProcessorGUI::send_biasstatusrequest() {
  amjCom::Packet p;
  write(p, (uint8_t)BIASSTATUSREQUEST);
  BiasStatusRequest c;
  c.write(p.write(c.size()));
  SendResult r;
  switch(r= send(p)) {
  case SendResult::Queued:
    amjLog::debug(
      std::format("Sent BiasStatusRequest: {}", dpf::format(c, 1)));
    break;
  default:
    amjLog::debug(std::format("Failed to send ({}) BiasStatusRequest : {}",
                              SendResult2string(r), dpf::format(c, 1)));
    ui->biasRecordingPanel->communicationError();
  }
}

void DataProcessorGUI::send_filecommand(FileCommand c) {
  amjCom::Packet p;
  write(p, (uint8_t)FILECOMMAND);
  c.write(p.write(c.size()));
  SendResult r;
  switch(r= send(p)) {
  case SendResult::Queued:
    amjLog::info(std::format("Sent FileCommnad: {}", dpf::format(c, 1)));
    break;
  default:
    amjLog::warn(std::format("Failed to send ({}) FileCommand : {}",
                             SendResult2string(r), dpf::format(c, 1)));
  }
}

void DataProcessorGUI::send_filestatusrequest() {
  amjCom::Packet p;
  write(p, (uint8_t)FILESTATUSREQUEST);
  FileStatusRequest c;
  c.write(p.write(c.size()));
  SendResult r;
  switch(r= send(p)) {
  case SendResult::Queued:
    amjLog::debug(
      std::format("Send FileStatusREquest: {}", dpf::format(c, 1)));
    break;
  default:
    amjLog::debug(std::format("Failed to send ({}) FileStatusRequest: {}",
                              SendResult2string(r), dpf::format(c, 1)));
    ui->fileRecordingPanel->communicationError();
  }
}

void DataProcessorGUI::writeUpdateRequest(amjCom::Packet &p) {
  write(p, 'U');
  write(p, version);
}

bool DataProcessorGUI::client_receive(amjCom::Packet &p) {
  if(ObsMainWindow::client_receive(p))
    return true;

  uint8_t c;
  read(p, c);
  switch(c) {
  case BIASSTATUS: {
    BiasStatus b;
    b.read(p.read(b.size()));
    ui->biasRecordingPanel->status(b);
    break;
  }
  case FILESTATUS: {
    // fill in later
    break;
  }
  case DATAPROCESSORSTATUS: {
    DataProcessorStatus s;
    s.read(p.read(s.size()));
    static_cast<ObsStatusBar *>(statusBar())->timeDisplay()->setTime(s.t);
    static_cast<ObsStatusBar *>(statusBar())->rate()->setRate(s.fpst);
    receiveRate->setRate(s.fpsr);
    const char *text= "Invalid";
    switch(s.state) {
    case DataProcessorStatus::StateType::Stop:
      text= "Stopped";
      break;
    case DataProcessorStatus::StateType::Phasors:
      text= "Phasors";
      break;
    case DataProcessorStatus::StateType::Bias:
      text= "Bias";
      break;
    }
    processorState->setText(text);
    if(s.version != version) {
      amjLog::warn(std::format("Version mismatch: On DataProcessorGUI: {}, "
                               "on DataProcessor: {}. Sending update.",
                               version, s.version));
      send_dataprocessorbaselineconfig();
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
