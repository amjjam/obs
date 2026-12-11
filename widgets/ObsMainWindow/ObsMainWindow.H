#pragma once

#include <amjQCom.H>
#include <amjTime.H>
#include <QMainWindow>
#include <QTimer>
#include <memory>
#include <mutex>

QT_BEGIN_NAMESPACE
namespace Ui{class ObsMainWindowForm;}
QT_END_NAMESPACE

class ObsMainWindow : public QMainWindow{
  Q_OBJECT

public:
  ~ObsMainWindow() override;
  enum class SendResult { Queued, NoClient, NotConnected };
  
signals:
  void settime(amjTime time);
  void setrate(float rate);
  void setclientstatus(amjCom::Status status);
  void updateRequested();
  
protected:
  explicit ObsMainWindow(const QString &defaultServer,int updateIntervalMs,
                         QWidget *parent=nullptr);
  void installPanel(QWidget *panel);

  std::string SendResult2string(SendResult);
  SendResult send(amjCom::Packet &packet);
  // Call at the start of the derived destructor, on the GUI thread.
  void closeClient();
  void server_updated(const QString &server);
  //virtual void writeUpdateRequest(amjCom::Packet &) {}
  // Returns true when the packet is handled. Derived receivers call this first.
  virtual bool client_receive(amjCom::Packet &packet);

private:
  struct CallbackTarget;
  void showUpdateTimerSettings();
  void applyUpdateTimerSettings();
  //void pollServer();
  bool isCurrentClient(const amjCom::Client &source) const;
  void replaceClient(amjCom::Client next,std::shared_ptr<CallbackTarget> target);

  std::unique_ptr<Ui::ObsMainWindowForm> shell;
  QTimer updateTimer;
  bool updatesEnabled;
  QMetaObject::Connection serverConnection;
  std::shared_ptr<CallbackTarget> callbackTarget;
  mutable std::mutex mutex_client;
  amjCom::Client client;
};

template<class Form>
class ObsWindow : public ObsMainWindow{
protected:
  explicit ObsWindow(const QString &defaultServer,QWidget *parent=nullptr,
                     int updateIntervalMs=1000)
    :ObsMainWindow(defaultServer,updateIntervalMs,parent),ui(std::make_unique<Form>()){
    auto *panel=new QWidget(this);
    ui->setupUi(panel);
    installPanel(panel);
  }

  const std::unique_ptr<Form> ui;
};
