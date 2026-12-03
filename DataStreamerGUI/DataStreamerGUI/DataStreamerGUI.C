#include "DataStreamerGUI.H"
#include "DataStreamerProtocol.H"
#include "ui_DataStreamerGUI.h"

// Change this one include if Packet lives in a different amjCom header.
#include <amjCom/amjCom.H>
#include <amjCom/amjComTCP.H>
#include <amjQCom.H>

#include <QDateTime>
#include <QDoubleValidator>
#include <QFileDialog>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QLocale>
#include <QMessageBox>
#include <QStatusBar>
#include <QTimer>

#include <cstdint>
#include <string>
#include <utility>

using DataStreamerProtocol::Command;

struct DataStreamerGUI::CallbackTarget{
  std::mutex mutex;
  DataStreamerGUI *receiver=nullptr;
};

DataStreamerGUI::DataStreamerGUI(QWidget *parent)
  : QMainWindow(parent), ui(new Ui::DataStreamerGUI),
    serverEntry(new amjQCom::ServerEntry),
    timeDisplay(new amjWidgets::TimeDisplay),
    messages(new amjQLog), frameRate(new QLabel),
    clientStatus(new amjQCom::ClientStatus) {
  callbackTarget=std::make_shared<CallbackTarget>();
  callbackTarget->receiver=this;
  ui->setupUi(this);
  ui->connectionLayout->insertWidget(0, serverEntry);
  serverEntry->setDefault(":27015");
  connect(serverEntry, &amjQCom::ServerEntry::serverEntered, this,
          &DataStreamerGUI::server_updated);

  // Build the 2-line status bar
  QWidget *container= new QWidget;
  QVBoxLayout *rows= new QVBoxLayout(container);
  rows->setContentsMargins(0, 0, 0, 0);
  rows->setSpacing(2);
  QHBoxLayout *top= new QHBoxLayout;
  top->addWidget(timeDisplay);
  timeDisplay->setShowDate(false);
  top->addStretch();
  top->addWidget(frameRate);
  top->addWidget(new QLabel("/s"));
  top->addWidget(clientStatus);
  rows->addWidget(messages);
  rows->addLayout(top);
  messages->setLocalLogger(amjLog::defaultLogger());
  ui->statusBar->addPermanentWidget(container, 1);

  // ui->statusBar->addWidget(timeDisplay);
  // timeDisplay->setShowDate(false);
  // ui->statusBar->addWidget(messages, 1);
  // messages->setLocalLogger(amjLog::defaultLogger());
  // ui->statusBar->addPermanentWidget(frameRate);
  // ui->statusBar->addPermanentWidget(new QLabel("/s"));
  // ui->statusBar->addPermanentWidget(clientStatus);

  connect(this, &DataStreamerGUI::signal_setFrameRate, frameRate,
          &QLabel::setText);
  connect(messages,&amjQLog::communicationError,this,
          [this](const QString &text){messages->add("Logging connection: "+text);});

  auto *validator= new QDoubleValidator(0.001, 1.0e9, 6, this);
  validator->setNotation(QDoubleValidator::StandardNotation);
  ui->intervalEdit->setValidator(validator);

  connect(ui->addFiles1Button,&QPushButton::clicked,this,&DataStreamerGUI::addFiles1);
  connect(ui->addFiles2Button,&QPushButton::clicked,this,&DataStreamerGUI::addFiles2);
  connect(ui->removeFiles1Button,&QPushButton::clicked,this,&DataStreamerGUI::removeFiles1);
  connect(ui->removeFiles2Button,&QPushButton::clicked,this,&DataStreamerGUI::removeFiles2);
  connect(ui->runButton, &QPushButton::clicked, this,
          &DataStreamerGUI::runStreamer);
  connect(ui->stopButton,&QPushButton::clicked,this,&DataStreamerGUI::stopStreamer);
  connect(ui->overrideIntervalCheck,&QCheckBox::toggled,ui->intervalEdit,&QLineEdit::setEnabled);

  connect(ui->overrideIntervalCheck,&QCheckBox::toggled,this,&DataStreamerGUI::updateInterval);
  connect(ui->intervalEdit,&QLineEdit::textEdited,this,&DataStreamerGUI::updateInterval);
  ui->intervalEdit->setEnabled(ui->overrideIntervalCheck->isChecked());

  update_timer.callOnTimeout(this, &DataStreamerGUI::client_request_update);
  update_timer.start(1000);
}

DataStreamerGUI::~DataStreamerGUI(){
  update_timer.stop();
  {
    std::lock_guard<std::mutex> lock(callbackTarget->mutex);
    callbackTarget->receiver=nullptr;
  }
  messages->setCommunicator({},0);
  {
    std::lock_guard<std::mutex> lock(client_mutex);
    client.reset();
  }
  delete ui;
}

void DataStreamerGUI::server_updated(QString server){
  std::lock_guard<std::mutex> lock(client_mutex);
  messages->setCommunicator({},0);
  client.reset();
  auto target=callbackTarget;
  client=amjCom::TCP::create_client(
    server.toStdString(),
    [target](amjCom::Client c,amjCom::Packet &p){
      // Network callbacks run off-thread. Copy the packet before returning.
      std::lock_guard<std::mutex> lock(target->mutex);
      auto *gui=target->receiver;
      if(!gui) return;
      QMetaObject::invokeMethod(gui,[gui,c,packet=p]() mutable {
        gui->client_receive(c,packet);
      },Qt::QueuedConnection);
    },
    [target](amjCom::Client c,amjCom::Status s){
      std::lock_guard<std::mutex> lock(target->mutex);
      auto *gui=target->receiver;
      if(!gui) return;
      QMetaObject::invokeMethod(gui,[gui,c,s]{
        gui->client_status(c,s);
      },Qt::QueuedConnection);
    });
  // Attach before start(), so the initial Connected event reaches the log client.
  messages->setCommunicator(client,1000);
  client->start();
}

void DataStreamerGUI::client_status(amjCom::Client c,amjCom::Status s){
  if(c!=client) return; // Ignore a callback from a replaced connection.
  clientStatus->pushStatus(s);
  messages->pushStatus(s);
}

void DataStreamerGUI::client_request_update() {
  amjCom::Packet p;
  char c= 'U';// U for update
  write(p, c);
  send(p);
}

void DataStreamerGUI::send(amjCom::Packet &p) {
  std::lock_guard<std::mutex> lock(client_mutex);
  if(!client)
    return;
  client->send(p);
}

void DataStreamerGUI::client_receive(amjCom::Client c,amjCom::Packet &p){
  // Called on the GUI thread by the queued network callback above.
  if(c!=client) return;
  if(messages->receive(p)) return; // L replies go to the logging widget.

  if(p.pos()<0 || size_t(p.pos())>=p.size()) return;
  char command;
  read(p,command);
  if(command!='U') return;
  if(p.size()-size_t(p.pos())!=sizeof(uint32_t)){
    amjLog::warn("Invalid status reply: update both DataStreamer and its GUI.");
    return;
  }
  uint32_t framerate;
  read(p,framerate);
  emit signal_setFrameRate(QString::number(framerate));
  timeDisplay->setTime(amjTime::Now());
}

void DataStreamerGUI::addFiles1() { addFiles(ui->fileList1); }

void DataStreamerGUI::addFiles2() { addFiles(ui->fileList2); }

void DataStreamerGUI::removeFiles1() { removeFiles(ui->fileList1); }

void DataStreamerGUI::removeFiles2() { removeFiles(ui->fileList2); }

void DataStreamerGUI::addFiles(QListWidget *list){
  const QStringList selected=QFileDialog::getOpenFileNames(this,"Add data files",QString(),
                                                           "FITS files (*.fits *.fit *.fts);;All files (*)");
  for(const QString& file:selected){
    if(!list->findItems(file,Qt::MatchExactly).isEmpty()) continue;
    auto *item=new QListWidgetItem(file,list);
    item->setToolTip(file);
  }
}

void DataStreamerGUI::removeFiles(QListWidget *list){
  const QList<QListWidgetItem*> selected=list->selectedItems();
  for(QListWidgetItem *item:selected) delete item;
}

QStringList DataStreamerGUI::files(const QListWidget *list) const{
  QStringList result;
  result.reserve(list->count());
  for(int i=0;i<list->count();++i) result<<list->item(i)->text();
  return result;
}

// Send: character R followed by float override interval in ms (<=0 means don't
// override), uint32_t number of files, followed by files
void DataStreamerGUI::runStreamer() {
  const QListWidget *selected=ui->list1Radio->isChecked()?ui->fileList1:ui->fileList2;
  const QStringList qfilelist= files(selected);
  if(qfilelist.isEmpty()) {
    QMessageBox::warning(this,"DataStreamer","The selected file list is empty.");
    return;
  }

  std::vector<std::string> filelist;
  filelist.reserve(qfilelist.size());
  for(const QString &file: qfilelist)
    filelist.push_back(file.toStdString());

  float intervalMs=-1.0f;
  if(ui->overrideIntervalCheck->isChecked()){
    if(!ui->intervalEdit->hasAcceptableInput()){
      QMessageBox::warning(this,"DataStreamer",
                           "Enter a positive data interval in milliseconds.");
      ui->intervalEdit->setFocus();
      ui->intervalEdit->selectAll();
      return;
    }
    intervalMs=ui->intervalEdit->validator()->locale().toFloat(ui->intervalEdit->text());
  }

  // write packet
  amjCom::Packet p;
  write(p, 'R');
  // write(p, overrideInterval);
  write(p, intervalMs);
  write(p, filelist);

  // send packet
  {
    std::lock_guard<std::mutex> lock(client_mutex);
    if(client)
      client->send(p);
  }
}

void DataStreamerGUI::stopStreamer(){
  amjCom::Packet p;
  char c= 'S';// S for stop
  write(p, c);
  send(p);
}

// I changes cadence without replacing the current file list.
void DataStreamerGUI::updateInterval(){
  float intervalMs=-1.0f;
  if(ui->overrideIntervalCheck->isChecked()){
    // Incomplete input while typing leaves the last valid interval in effect.
    if(!ui->intervalEdit->hasAcceptableInput()) return;
    intervalMs=ui->intervalEdit->validator()->locale().toFloat(ui->intervalEdit->text());
  }
  amjCom::Packet p;
  write(p,'I');
  write(p,intervalMs);
  send(p);
}
