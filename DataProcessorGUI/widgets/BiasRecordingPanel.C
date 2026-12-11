#include "BiasRecordingPanel.H"

#include <QDateTime>
#include <QDoubleSpinBox>
#include <QFontMetrics>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpressionValidator>

namespace {
const auto unavailable=QStringLiteral("--");

QString formatBiasTime(const amjTime& t){
  const QDate date(t.yr(),t.mo(),t.dy());
  const QTime time(t.hr(),t.mn(),t.se());
  if(!date.isValid() || !time.isValid())
    return unavailable;
  return date.toString(Qt::ISODate)+QLatin1Char(' ')+time.toString(Qt::ISODate);
}
}

BiasRecordingPanel::BiasRecordingPanel(QWidget *parent)
  :QGroupBox(parent),
   frames(new QLineEdit(QStringLiteral("1000"),this)),
   start(new QPushButton(tr("Start"),this)),
   cancel(new QPushButton(tr("Cancel"),this)),
   storedTime(new QLabel(this)),
   storedFrames(new QLabel(this)),
   recordingTime(new QLabel(this)),
   recordedFrames(new QLabel(this)){
  frames->setObjectName(QStringLiteral("framesToRecord"));
  start->setObjectName(QStringLiteral("startButton"));
  cancel->setObjectName(QStringLiteral("cancelButton"));
  storedTime->setObjectName(QStringLiteral("storedBiasTime"));
  storedFrames->setObjectName(QStringLiteral("storedBiasFrames"));
  recordingTime->setObjectName(QStringLiteral("recordingTime"));
  recordedFrames->setObjectName(QStringLiteral("framesRecorded"));

  frames->setMaximumWidth(110);
  frames->setAlignment(Qt::AlignRight);
  frames->setValidator(new QRegularExpressionValidator(
    QRegularExpression(QStringLiteral("[0-9]{1,10}")),frames));
  start->setAutoDefault(false);
  cancel->setAutoDefault(false);

  auto *framesLabel=new QLabel(tr("Record:"),this);
  framesLabel->setBuddy(frames);

  auto *interval=new QDoubleSpinBox(this);
  interval->setObjectName(QStringLiteral("requestInterval"));
  interval->setDecimals(1);
  interval->setMinimum(0.1);
  interval->setSingleStep(0.1);
  interval->setValue(0.1);
  interval->setSuffix(tr(" s"));
  interval->setAlignment(Qt::AlignRight);
  interval->setFixedWidth(frames->maximumWidth()*3/5);

  auto *intervalLabel=new QLabel(tr("Interval:"),this);
  intervalLabel->setBuddy(interval);
  auto *controls=new QHBoxLayout;
  controls->setSpacing(4);
  controls->addWidget(framesLabel);
  controls->addWidget(frames);
  controls->addStretch();
  controls->addWidget(start);
  controls->addWidget(cancel);
  controls->addWidget(intervalLabel);
  controls->addWidget(interval);

  const auto countMetrics=storedFrames->fontMetrics();
  int countWidth=0;
  for(const QChar digit:QStringLiteral("0123456789"))
    countWidth=qMax(countWidth,countMetrics.horizontalAdvance(QString(5,digit)));

  auto *form=new QFormLayout(this);
  form->addRow(controls);
  const auto addStatusRow=[form,countWidth](const QString& label,QLabel *time,QLabel *count){
    count->setMinimumWidth(countWidth);
    count->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
    auto *row=new QHBoxLayout;
    row->addWidget(time);
    row->addStretch();
    row->addWidget(count);
    form->addRow(label,row);
  };
  addStatusRow(tr("Stored:"),storedTime,storedFrames);
  addStatusRow(tr("Recording:"),recordingTime,recordedFrames);

  requestTimer.setInterval(qRound(interval->value()*1000));
  connect(interval,&QDoubleSpinBox::valueChanged,this,[this](double seconds){
    requestTimer.setInterval(qRound(seconds*1000));
  });
  connect(&requestTimer,&QTimer::timeout,this,&BiasRecordingPanel::refreshStatus);

  connect(frames,&QLineEdit::textChanged,this,&BiasRecordingPanel::updateControls);
  connect(start,&QPushButton::clicked,this,[this]{
    const auto count=requestedFrames();
    if(recording || !count)
      return;
    requestTimer.start();
    emit command(BiasCommand{BiasCommand::CommandType::Start,count});
  });
  connect(cancel,&QPushButton::clicked,this,[this]{
    emit command(BiasCommand{BiasCommand::CommandType::Cancel,0});
  });
  status(BiasStatus{});
}

void BiasRecordingPanel::refreshStatus(){
  if(awaitingStatus)
    return;
  awaitingStatus=true;
  emit request();
}

void BiasRecordingPanel::communicationError(){
  requestTimer.stop();
  awaitingStatus=false;
}

void BiasRecordingPanel::status(const BiasStatus& bias){
  recording=bias.recording!=0;
  if(!recording)
    requestTimer.stop();
  else if(awaitingStatus && !requestTimer.isActive())
    requestTimer.start();
  awaitingStatus=false;
  storedTime->setText(bias.hasbias ? formatBiasTime(bias.biastime) : unavailable);
  storedFrames->setText(bias.hasbias ? QString::number(bias.nframes) : unavailable);
  recordingTime->setText(recording ? formatBiasTime(bias.recordingtime) : unavailable);
  recordedFrames->setText(recording ? QString::number(bias.nrecorded) : unavailable);
  updateControls();
}

uint32_t BiasRecordingPanel::requestedFrames() const{
  return frames->hasAcceptableInput() ? frames->text().toUInt() : 0;
}

void BiasRecordingPanel::updateControls(){
  frames->setEnabled(!recording);
  start->setEnabled(!recording && requestedFrames()>0);
}
