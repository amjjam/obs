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

BiasRecordingPanel::BiasRecordingPanel(QWidget *parent)
  :QGroupBox(parent),
   frames(new QLineEdit(QStringLiteral("1000"),this)),
   start(new QPushButton(tr("Start"),this)),
   cancel(new QPushButton(tr("Cancel"),this)),
   lastBias(new QLabel(this)),
   framesRecorded(new QLabel(this)),
   state(new QLabel(this)){
  frames->setObjectName(QStringLiteral("framesToRecord"));
  start->setObjectName(QStringLiteral("startButton"));
  cancel->setObjectName(QStringLiteral("cancelButton"));
  lastBias->setObjectName(QStringLiteral("lastBias"));
  framesRecorded->setObjectName(QStringLiteral("framesRecorded"));
  state->setObjectName(QStringLiteral("recordingState"));

  frames->setMaximumWidth(110);
  frames->setAlignment(Qt::AlignRight);
  frames->setValidator(new QRegularExpressionValidator(
    QRegularExpression(QStringLiteral("[0-9]{1,10}")),frames));
  start->setAutoDefault(false);
  cancel->setAutoDefault(false);

  auto *controls=new QHBoxLayout;
  controls->addWidget(frames);
  controls->addStretch();
  controls->addWidget(start);
  controls->addWidget(cancel);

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

  const auto countMetrics=framesRecorded->fontMetrics();
  int countWidth=0;
  for(const QChar digit:QStringLiteral("0123456789"))
    countWidth=qMax(countWidth,countMetrics.horizontalAdvance(QString(5,digit)));
  framesRecorded->setMinimumWidth(countWidth);
  framesRecorded->setAlignment(Qt::AlignRight|Qt::AlignVCenter);

  auto *biasRow=new QHBoxLayout;
  biasRow->addWidget(lastBias);
  biasRow->addStretch();
  biasRow->addWidget(new QLabel(tr("Recorded:"),this));
  biasRow->addWidget(framesRecorded);

  auto *intervalLabel=new QLabel(tr("Interval:"),this);
  intervalLabel->setBuddy(interval);
  auto *stateRow=new QHBoxLayout;
  stateRow->addWidget(state);
  stateRow->addStretch();
  stateRow->addWidget(intervalLabel);
  stateRow->addWidget(interval);

  auto *form=new QFormLayout(this);
  form->addRow(framesLabel,controls);
  form->addRow(tr("Last bias:"),biasRow);
  form->addRow(tr("State:"),stateRow);

  requestTimer.setInterval(qRound(interval->value()*1000));
  connect(interval,&QDoubleSpinBox::valueChanged,this,[this](double seconds){
    requestTimer.setInterval(qRound(seconds*1000));
  });
  connect(&requestTimer,&QTimer::timeout,this,&BiasRecordingPanel::request);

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

void BiasRecordingPanel::status(const BiasStatus& bias){
  recording=bias.recording!=0;
  if(!recording)
    requestTimer.stop();
  QString stamp=QStringLiteral("---");
  if(bias.hasbias){
    const auto& t=bias.biastime;
    const QDate date(t.yr(),t.mo(),t.dy());
    const QTime time(t.hr(),t.mn(),t.se());
    if(date.isValid() && time.isValid())
      stamp=date.toString(Qt::ISODate)+QLatin1Char(' ')+time.toString(Qt::ISODate);
  }
  lastBias->setText(stamp);

  const auto count=recording ? bias.recorded : (bias.hasbias ? bias.nframes : 0);
  framesRecorded->setText(QString::number(count));
  state->setText(recording ? tr("Recording") : (bias.hasbias ? tr("Complete") : tr("None")));
  updateControls();
}

uint32_t BiasRecordingPanel::requestedFrames() const{
  return frames->hasAcceptableInput() ? frames->text().toUInt() : 0;
}

void BiasRecordingPanel::updateControls(){
  frames->setEnabled(!recording);
  start->setEnabled(!recording && requestedFrames()>0);
}
