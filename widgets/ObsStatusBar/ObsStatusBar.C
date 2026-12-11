#include "ObsStatusBar.H"

#include <QHBoxLayout>
#include <QVBoxLayout>

ObsStatusBar::ObsStatusBar(QWidget *parent)
  :QStatusBar(parent),
   logWidget(new amjQLog),
   timeWidget(new amjWidgets::TimeDisplay),
   rateLabel(new RateLabel),
   clientWidget(new amjQCom::ClientStatus){
  logWidget->setObjectName(QStringLiteral("messages"));
  timeWidget->setObjectName(QStringLiteral("timeDisplay"));
  rateLabel->setObjectName(QStringLiteral("rate"));
  clientWidget->setObjectName(QStringLiteral("clientstatus"));
  timeWidget->setShowDate(false);

  auto *panel=new QWidget(this);
  auto *rows=new QVBoxLayout(panel);
  rows->setContentsMargins(0,0,0,0);
  rows->setSpacing(2);
  rows->addWidget(logWidget);

  auto *bottom=new QHBoxLayout;
  auto *center=new QWidget(panel);
  center->setMinimumHeight(fontMetrics().height()+6);
  centerLayout=new QVBoxLayout(center);
  centerLayout->setContentsMargins(0,0,0,0);

  bottom->addWidget(timeWidget);
  bottom->addWidget(center,1);
  bottom->addWidget(rateLabel);
  bottom->addWidget(clientWidget);
  rows->addLayout(bottom);
  addPermanentWidget(panel,1);
}

void ObsStatusBar::setContents(QWidget *widget){
  if(centerContents==widget)
    return;
  delete centerContents.data();
  centerContents=widget;
  if(widget){
    centerLayout->addWidget(widget);
    widget->show();
  }
}

QWidget *ObsStatusBar::takeContents(){
  auto *widget=centerContents.data();
  if(widget){
    centerContents.clear();
    centerLayout->removeWidget(widget);
    widget->hide();
    widget->setParent(nullptr);
  }
  return widget;
}

void ObsStatusBar::addCenterWidget(QWidget *widget){
  if(!widget)
    return;
  if(!centerContents)
    setContents(new QWidget);

  auto *layout=centerContents->layout();
  if(!layout){
    auto *row=new QHBoxLayout(centerContents);
    row->setContentsMargins(0,0,0,0);
    row->addStretch();
    layout=row;
  }
  if(auto *row=qobject_cast<QHBoxLayout *>(layout)){
    const int last=row->count()-1;
    if(last>=0&&row->itemAt(last)->spacerItem()){
      row->insertWidget(last,widget);
      return;
    }
  }
  layout->addWidget(widget);
}
