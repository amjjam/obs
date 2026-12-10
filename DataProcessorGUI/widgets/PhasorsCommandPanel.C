#include "PhasorsCommandPanel.H"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSizePolicy>

PhasorsCommandPanel::PhasorsCommandPanel(QWidget *parent):QWidget(parent){
  setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Fixed);

  auto *start=new QPushButton(tr("Start"),this);
  auto *stop=new QPushButton(tr("Stop"),this);
  start->setObjectName(QStringLiteral("startButton"));
  stop->setObjectName(QStringLiteral("stopButton"));
  start->setAutoDefault(false);
  stop->setAutoDefault(false);

  auto *row=new QHBoxLayout(this);
  row->setContentsMargins(0,0,0,0);
  row->addWidget(new QLabel(tr("Phasors:"),this));
  row->addStretch();
  row->addWidget(start);
  row->addWidget(stop);

  connect(start,&QPushButton::clicked,this,[this]{
    emit command(PhasorsCommand{PhasorsCommand::CommandType::Start});
  });
  connect(stop,&QPushButton::clicked,this,[this]{
    emit command(PhasorsCommand{PhasorsCommand::CommandType::Stop});
  });
}
