#ifndef DATASTREAMERGUI_H
#define DATASTREAMERGUI_H

#include <QMainWindow>
#include <QStringList>
#include <amjQCom.H>
#include <amjWidgets.H>
#include <functional>
#include <memory>
#include <mutex>
#include <QTimer>
#include <amjQLog.H>

class QLabel;
class QLineEdit;
class QListWidget;
class QTimer;
class QWidget;

// namespace amjCom{class Packet;}
namespace Ui{class DataStreamerGUI;}

class DataStreamerGUI: public QMainWindow{
  Q_OBJECT
public:
  // using SendPacket=std::function<void(amjCom::Packet&)>;

  explicit DataStreamerGUI(QWidget *parent= nullptr);
  ~DataStreamerGUI();

  QString connectionDescription() const;
  void setConnectionDescription(const QString& description);
  void processPacket(amjCom::Packet& packet);

  // public slots:
  //   void setFrameRate(float framesPerSecond);

signals:
  void signal_setFrameRate(QString);

private slots:
  void addFiles1();
  void addFiles2();
  void removeFiles1();
  void removeFiles2();
  void runStreamer();
  void stopStreamer();
  void updateInterval();
  // void requestStatistics();
  // void updateFallbackClock();

private:
  void addFiles(QListWidget *list);
  void removeFiles(QListWidget *list);
  QStringList files(const QListWidget *list) const;
  void send(amjCom::Packet& packet);

  Ui::DataStreamerGUI *ui;
  // SendPacket _sendPacket;
  QLabel *_rateLabel= nullptr;      // delete later
  QLabel *_fallbackClock= nullptr;  // delete later
  QTimer *_statisticsTimer= nullptr;// delete later
  QTimer *_clockTimer= nullptr;     // delete later

  amjQCom::ServerEntry *serverEntry;
  amjWidgets::TimeDisplay *timeDisplay;
  amjQLog *messages;
  QLabel *frameRate;
  amjQCom::ClientStatus *clientStatus;
  amjCom::Client client;
  std::mutex client_mutex;

  void server_updated(QString);
  void client_request_update();
  void client_receive(amjCom::Client c, amjCom::Packet &p);
  void client_status(amjCom::Client c,amjCom::Status s);

  // Callback gate: worker threads only queue work while this GUI is alive.
  struct CallbackTarget;
  std::shared_ptr<CallbackTarget> callbackTarget;

  QTimer update_timer;
};

#endif
