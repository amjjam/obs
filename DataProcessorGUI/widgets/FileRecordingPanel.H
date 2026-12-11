#ifndef FILERECORDINGPANEL_H
#define FILERECORDINGPANEL_H

#include "../../protocol/include/DataProcessorProtocol.H"

#include <QGroupBox>
#include <QMetaType>
#include <QTimer>

Q_DECLARE_METATYPE(FileStatus)

class QLabel;
class QLineEdit;
class QPushButton;
class QRadioButton;

class FileRecordingPanel:public QGroupBox{
  Q_OBJECT

public:
  explicit FileRecordingPanel(QWidget *parent=nullptr);
  FileStatusRequest get_request() const {return {};}
  void refreshStatus();
  void status(const FileStatus& file);
  void communicationError();

signals:
  void command(FileCommand file);
  void request();

private:
  void updateControls();

  QRadioButton *counts;
  QRadioButton *frames;
  QLineEdit *filename;
  QLineEdit *frameLimit;
  QPushButton *start;
  QLabel *recorded;
  QLabel *state;
  QTimer requestTimer;
  bool awaitingStatus=false;
  bool stopping=false;
};

#endif
