#ifndef BIASRECORDINGPANEL_H
#define BIASRECORDINGPANEL_H

#include "../../protocol/include/DataProcessorProtocol.H"

#include <QGroupBox>
#include <QTimer>

class QLabel;
class QLineEdit;
class QPushButton;

class BiasRecordingPanel:public QGroupBox{
  Q_OBJECT

public:
  explicit BiasRecordingPanel(QWidget *parent=nullptr);
  BiasStatusRequest get_request() const {return {};}
  void status(const BiasStatus& bias);

signals:
  void command(BiasCommand bias);
  void request();

private:
  uint32_t requestedFrames() const;
  void updateControls();

  QLineEdit *frames;
  QPushButton *start;
  QPushButton *cancel;
  QLabel *lastBias;
  QLabel *framesRecorded;
  QLabel *state;
  QTimer requestTimer;
  bool recording=false;
};

#endif
