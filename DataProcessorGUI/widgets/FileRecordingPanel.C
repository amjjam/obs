#include "FileRecordingPanel.H"

#include <QDoubleSpinBox>
#include <QFontMetrics>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSizePolicy>

FileRecordingPanel::FileRecordingPanel(QWidget *parent)
  :QGroupBox(parent),
   counts(new QRadioButton(tr("Counts"),this)),
   frames(new QRadioButton(tr("Frames"),this)),
   filename(new QLineEdit(this)),
   frameLimit(new QLineEdit(QStringLiteral("0"),this)),
   start(new QPushButton(tr("Start"),this)),
   recorded(new QLabel(QStringLiteral("0"),this)),
   state(new QLabel(tr("Idle"),this)){
  counts->setChecked(true);
  filename->setObjectName(QStringLiteral("filename"));
  filename->setToolTip(tr("Path on the DataProcessor machine"));
  frameLimit->setObjectName(QStringLiteral("framesToRecord"));
  frameLimit->setToolTip(tr("Enter 0 to record until you press Stop"));
  frameLimit->setAlignment(Qt::AlignRight);
  frameLimit->setMaximumWidth(110);
  frameLimit->setValidator(new QRegularExpressionValidator(
    QRegularExpression(QStringLiteral("[0-9]{1,10}")),frameLimit));

  auto *stop=new QPushButton(tr("Stop"),this);
  start->setObjectName(QStringLiteral("startButton"));
  stop->setObjectName(QStringLiteral("stopButton"));
  start->setAutoDefault(false);
  stop->setAutoDefault(false);

  auto *interval=new QDoubleSpinBox(this);
  interval->setObjectName(QStringLiteral("requestInterval"));
  interval->setDecimals(1);
  interval->setRange(0.1,99.9);
  interval->setSingleStep(0.1);
  interval->setValue(0.1);
  interval->setSuffix(tr(" s"));
  interval->setAlignment(Qt::AlignRight);
  interval->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);

  recorded->setObjectName(QStringLiteral("framesRecorded"));
  state->setObjectName(QStringLiteral("recordingState"));
  int countWidth=0;
  const auto metrics=recorded->fontMetrics();
  for(const QChar digit:QStringLiteral("0123456789"))
    countWidth=qMax(countWidth,metrics.horizontalAdvance(QString(5,digit)));
  recorded->setMinimumWidth(countWidth);
  recorded->setAlignment(Qt::AlignRight|Qt::AlignVCenter);

  auto *controls=new QHBoxLayout;
  controls->addWidget(frameLimit);
  controls->addStretch();
  controls->addWidget(start);
  controls->addWidget(stop);

  auto *kind=new QHBoxLayout;
  kind->addWidget(counts);
  kind->addWidget(frames);
  kind->addStretch();
  kind->addWidget(new QLabel(tr("Recorded:"),this));
  kind->addWidget(recorded);

  auto *intervalLabel=new QLabel(tr("&Interval:"),this);
  intervalLabel->setBuddy(interval);
  auto *progress=new QHBoxLayout;
  progress->addWidget(state);
  progress->addStretch();
  progress->addWidget(intervalLabel);
  progress->addWidget(interval);

  auto *form=new QFormLayout(this);
  form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
  form->addRow(tr("Type:"),kind);
  form->addRow(tr("&File:"),filename);
  auto *limitLabel=new QLabel(tr("F&rames:"),this);
  limitLabel->setBuddy(frameLimit);
  form->addRow(limitLabel,controls);
  form->addRow(tr("State:"),progress);

  requestTimer.setInterval(qRound(interval->value()*1000));
  connect(interval,&QDoubleSpinBox::valueChanged,this,[this](double seconds){
    requestTimer.setInterval(qRound(seconds*1000));
  });
  connect(&requestTimer,&QTimer::timeout,this,&FileRecordingPanel::refreshStatus);

  connect(filename,&QLineEdit::textChanged,this,&FileRecordingPanel::updateControls);
  connect(frameLimit,&QLineEdit::textChanged,this,&FileRecordingPanel::updateControls);
  connect(start,&QPushButton::clicked,this,[this]{
    const auto type=counts->isChecked()?FileCommand::SaveType::Counts:FileCommand::SaveType::Frames;
    const auto limit=frameLimit->text().toUInt();
    recorded->setText(QStringLiteral("0"));
    state->setText(tr("Starting"));
    requestTimer.start();
    updateControls();
    emit command(FileCommand{type,limit,filename->text().toStdString()});
  });
  connect(stop,&QPushButton::clicked,this,[this]{
    stopping=true;
    state->setText(tr("Stopping"));
    if(!requestTimer.isActive())
      requestTimer.start();
    updateControls();
    emit command(FileCommand{FileCommand::SaveType::Stop,0,{}});
  });
  updateControls();
}

void FileRecordingPanel::refreshStatus(){
  if(awaitingStatus)
    return;
  awaitingStatus=true;
  emit request();
}

void FileRecordingPanel::status(const FileStatus& file){
  if(!awaitingStatus)
    return;
  awaitingStatus=false;
  recorded->setText(QString::number(file.nFrames));
  if(file.status==FileStatus::Writing){
    state->setText(stopping?tr("Stopping"):tr("Writing"));
    if(!requestTimer.isActive()){
      requestTimer.start();
      updateControls();
    }
    return;
  }

  requestTimer.stop();
  stopping=false;
  state->setText(file.status==FileStatus::Completed?tr("Complete"):tr("Write error"));
  updateControls();
}

void FileRecordingPanel::communicationError(){
  if(!requestTimer.isActive() && !awaitingStatus)
    return;
  requestTimer.stop();
  awaitingStatus=false;
  stopping=false;
  state->setText(tr("Connection unavailable"));
  updateControls();
}

void FileRecordingPanel::updateControls(){
  const bool idle=!requestTimer.isActive();
  bool validLimit=false;
  frameLimit->text().toUInt(&validLimit);
  counts->setEnabled(idle);
  frames->setEnabled(idle);
  filename->setEnabled(idle);
  frameLimit->setEnabled(idle);
  start->setEnabled(idle && validLimit && frameLimit->hasAcceptableInput()
                    && !filename->text().trimmed().isEmpty());
}
