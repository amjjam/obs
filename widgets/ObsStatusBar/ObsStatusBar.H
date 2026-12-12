#pragma once

#include "RateLabel.H"
#include "StateLabel.H"
#include <amjQCom.H>
#include <amjQLog.H>
#include <amjWidgets.H>
#include <QPointer>
#include <QStatusBar>

class QVBoxLayout;

class ObsStatusBar : public QStatusBar{
  Q_OBJECT
  Q_PROPERTY(bool rateVisible READ rateVisible WRITE setRateVisible)

public:
  explicit ObsStatusBar(QWidget *parent=nullptr);

  amjQLog *messages() const{return logWidget;}
  amjWidgets::TimeDisplay *timeDisplay() const{return timeWidget;}
  RateLabel *rate() const{return rateLabel;}
  amjQCom::ClientStatus *clientStatus() const{return clientWidget;}

  bool rateVisible() const{return !rateLabel->isHidden();}
  void setRateVisible(bool visible){rateLabel->setVisible(visible);}

  QWidget *contents() const{return centerContents.data();}
  void addCenterWidget(QWidget *widget);

  // Designer and uic install the middle widget from the .ui file.
  // setContents takes ownership and deletes any previous contents.
  Q_INVOKABLE void setContents(QWidget *widget);
  QWidget *takeContents();

private:
  amjQLog *logWidget;
  amjWidgets::TimeDisplay *timeWidget;
  RateLabel *rateLabel;
  amjQCom::ClientStatus *clientWidget;
  QVBoxLayout *centerLayout;
  QPointer<QWidget> centerContents;
};
