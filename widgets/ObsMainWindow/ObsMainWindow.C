#include "ObsMainWindow.H"
#include "ui_ObsMainWindow.h"
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFont>
#include <QFontMetrics>
#include <QFormLayout>
#include <QVBoxLayout>
#include <amjCom/amjComTCP.H>
#include <amjLog.H>
#include <limits>
#include <utility>

struct ObsMainWindow::CallbackTarget{
  explicit CallbackTarget(ObsMainWindow *window):receiver(window){}

  void clear(){
    std::lock_guard<std::mutex> lock(mutex);
    receiver=nullptr;
  }

  template<class Value,class Handler>
  void post(amjCom::Client source,const Value &value,Handler handler){
    std::lock_guard<std::mutex> lock(mutex);
    auto *window=receiver;
    if(!window)
      return;
    QMetaObject::invokeMethod(window,
      [window,source=std::move(source),value=value,handler]() mutable {
        if(window->isCurrentClient(source))
          (window->*handler)(value);
      },Qt::QueuedConnection);
  }

private:
  std::mutex mutex;
  ObsMainWindow *receiver;
};

ObsMainWindow::ObsMainWindow(const QString &defaultServer,int updateIntervalMs,
                             QWidget *parent)
  :QMainWindow(parent),shell(std::make_unique<Ui::ObsMainWindowForm>()),
   updatesEnabled(updateIntervalMs>0){
  shell->setupUi(this);
  auto *bar=shell->statusbar;
  bar->messages()->setLocalLogger(amjLog::defaultLogger());
  connect(this,&ObsMainWindow::setclientstatus,bar->messages(),&amjQLog::pushStatus);
  connect(this,&ObsMainWindow::setclientstatus,bar->clientStatus(),
          &amjQCom::ClientStatus::pushStatus);
  bar->timeDisplay()->setShowDate(false);
  connect(this,&ObsMainWindow::settime,bar->timeDisplay(),
          qOverload<const amjTime &>(&amjWidgets::TimeDisplay::setTime));
  bar->rate()->setDecimals(0);
  connect(this,&ObsMainWindow::setrate,bar->rate(),&RateLabel::setRate);

  shell->serverEntry->setDefault(defaultServer);
  serverConnection=connect(shell->serverEntry,&amjQCom::ServerEntry::serverEntered,this,
                           &ObsMainWindow::server_updated);
  updateTimer.setInterval(updatesEnabled?updateIntervalMs:1000);
  //connect(&updateTimer,&QTimer::timeout,this,&ObsMainWindow::pollServer);
  connect(&updateTimer,&QTimer::timeout,
	  this,&ObsMainWindow::updateRequested);
  connect(shell->updateTimerButton,&QToolButton::clicked,
          this,&ObsMainWindow::showUpdateTimerSettings);
  shell->updateTimerButton->setText(tr("T: 88.8 s"));
  shell->updateTimerButton->setFixedSize(shell->updateTimerButton->sizeHint());
  applyUpdateTimerSettings();
  setFocus(Qt::OtherFocusReason);
}

ObsMainWindow::~ObsMainWindow(){
  closeClient();
}

void ObsMainWindow::installPanel(QWidget *panel){
  shell->contentLayout->addWidget(panel);
  if(!panel->windowTitle().isEmpty())
    setWindowTitle(panel->windowTitle());
  const auto placeControl=[panel](QWidget *control,QWidget *defaultHost,
                                 const QString &hostName){
    auto *host=panel->findChild<QWidget *>(hostName);
    if(!host)
      return;
    auto *layout=host->layout();
    if(!layout){
      layout=new QVBoxLayout(host);
      layout->setContentsMargins(0,0,0,0);
    }
    layout->addWidget(control);
    defaultHost->hide();
  };
  placeControl(shell->serverEntry,shell->defaultServerEntryHost,
               QStringLiteral("serverEntryHost"));
  placeControl(shell->updateTimerButton,shell->defaultUpdateTimerHost,
               QStringLiteral("updateTimerHost"));
  if(shell->defaultServerEntryHost->isHidden() && shell->defaultUpdateTimerHost->isHidden())
    shell->sharedControlRow->hide();
}

void ObsMainWindow::server_updated(const QString &server){
  auto target=std::make_shared<CallbackTarget>(this);
  auto next=amjCom::TCP::create_client(
    server.toStdString(),
    [target](amjCom::Client source,amjCom::Packet &packet){
      target->post(std::move(source),packet,&ObsMainWindow::client_receive);
    },
    [target](amjCom::Client source,amjCom::Status status){
      target->post(std::move(source),status,&ObsMainWindow::setclientstatus);
    });
  if(!next)
    return;

  replaceClient(next,std::move(target));
  shell->statusbar->messages()->setCommunicator(next,1000);
  next->start();
  applyUpdateTimerSettings();
}

void ObsMainWindow::replaceClient(amjCom::Client next,
                                 std::shared_ptr<CallbackTarget> target){
  if(callbackTarget)
    callbackTarget->clear();
  callbackTarget=std::move(target);
  shell->statusbar->messages()->setCommunicator({},0);
  {
    std::lock_guard<std::mutex> lock(mutex_client);
    client.swap(next);
  }
  // The previous client is released outside the client mutex.
}

void ObsMainWindow::closeClient(){
  updateTimer.stop();
  disconnect(serverConnection);
  if(callbackTarget)
    replaceClient({},{});
}

bool ObsMainWindow::isCurrentClient(const amjCom::Client &source) const{
  std::lock_guard<std::mutex> lock(mutex_client);
  return client && client==source;
}

std::string ObsMainWindow::SendResult2string(SendResult r){
  std::string s="Invalid SendResult value";
  switch(r){
  case SendResult::Queued:
    s="Queued";
    break;
  case SendResult::NoClient:
    s="No client";
    break;
  case SendResult::NotConnected:
    s="Not connected";
    break;
  }
  return s;
}

ObsMainWindow::SendResult ObsMainWindow::send(amjCom::Packet &packet){
  std::lock_guard<std::mutex> lock(mutex_client);
  if(!client)
    return SendResult::NoClient;
  return client->send(packet) ? SendResult::Queued : SendResult::NotConnected;
}

// bool ObsMainWindow::send(amjCom::Packet &packet){
//   std::lock_guard<std::mutex> lock(mutex_client);
//   return client && client->send(packet);
// }

void ObsMainWindow::showUpdateTimerSettings(){
  auto *dialog=new QDialog(this);
  dialog->setWindowTitle(tr("Update timer"));
  dialog->setAttribute(Qt::WA_DeleteOnClose);
  auto *enabled=new QCheckBox(tr("Enable updates"),dialog);
  enabled->setChecked(updatesEnabled);
  auto *interval=new QDoubleSpinBox(dialog);
  interval->setDecimals(3);
  interval->setRange(0.001,std::numeric_limits<int>::max()/1000.0);
  interval->setSingleStep(0.1);
  interval->setSuffix(tr(" s"));
  interval->setValue(updateTimer.interval()/1000.0);
  interval->setEnabled(updatesEnabled);
  auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,dialog);
  auto *layout=new QFormLayout(dialog);
  layout->setSizeConstraint(QLayout::SetFixedSize);
  layout->addRow(enabled);
  layout->addRow(tr("&Interval"),interval);
  layout->addRow(buttons);

  connect(enabled,&QCheckBox::toggled,interval,&QDoubleSpinBox::setEnabled);
  connect(buttons,&QDialogButtonBox::accepted,dialog,&QDialog::accept);
  connect(buttons,&QDialogButtonBox::rejected,dialog,&QDialog::reject);
  connect(dialog,&QDialog::accepted,this,[this,enabled,interval]{
    const int intervalMs=qRound(interval->value()*1000.0);
    if(updatesEnabled==enabled->isChecked() && updateTimer.interval()==intervalMs)
      return;
    updatesEnabled=enabled->isChecked();
    updateTimer.stop();
    updateTimer.setInterval(intervalMs);
    applyUpdateTimerSettings();
  });
  dialog->open();
}

void ObsMainWindow::applyUpdateTimerSettings(){
  auto *button=shell->updateTimerButton;
  const double seconds=updateTimer.interval()/1000.0;
  const QString label=updatesEnabled
    ?tr("T: %1 s").arg(QString::number(seconds,'f',1))
    :tr("T: off");
  QFont labelFont=font();
  const QFontMetrics metrics(labelFont);
  const int available=metrics.horizontalAdvance(tr("T: 88.8 s"));
  const int needed=metrics.horizontalAdvance(label);
  if(needed>available)
    labelFont.setStretch(qMax(1,100*available/needed));
  button->setFont(labelFont);
  button->setText(label);
  button->setToolTip(updatesEnabled
    ?tr("Set the update interval (%1 s)").arg(QString::number(seconds,'f',3))
    :tr("Configure the update timer (off)"));
  if(updatesEnabled && callbackTarget)
    updateTimer.start();
  else
    updateTimer.stop();
}

// void ObsMainWindow::pollServer(){
//   amjCom::Packet packet;
//   writeUpdateRequest(packet);
//   if(packet.size()>0)
//     send(packet);
// }

bool ObsMainWindow::client_receive(amjCom::Packet &packet){
  return shell->statusbar->messages()->receive(packet);
}
