#include "FringeTrackerPanels.H"

#include <algorithm>
#include <cmath>
#include <limits>
#include <QAbstractTextDocumentLayout>
#include <QButtonGroup>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QStyle>
#include <QStyleOptionHeader>
#include <QTextDocument>

#include "ui_FringeTrackerCommandPanel.h"
#include "ui_PhasorsAveragePanel.h"
#include "ui_CalcPowerSpectrumPanel.h"
#include "ui_PowerSpectrumAveragePanel.h"
#include "ui_PowerSpectrumSmoothPanel.h"
#include "ui_AnalyzePowerSpectrumPanel.h"
#include "ui_DelayFilterPanel.h"
#include "ui_StateMachinesPanel.h"
#include "ui_SnrSlidersPanel.h"
#include "ui_OutputPanel.h"

namespace {
template<typename Enum>
void addChoice(QComboBox *box,const QString& label,Enum value){
  box->addItem(label,static_cast<int>(value));
}

template<typename Enum>
void loadChoice(QComboBox *box,Enum value){
  box->setCurrentIndex(box->findData(static_cast<int>(value)));
}

template<typename Enum>
Enum readChoice(const QComboBox *box,Enum original){
  return box->currentIndex()<0?original:static_cast<Enum>(box->currentData().toInt());
}

template<typename Enum>
void addNone(QComboBox *box,const QString& label){
  if constexpr(requires {Enum::None;})
    addChoice(box,label,Enum::None);
}

template<typename Enum>
Enum noneOrBoxcar(){
  if constexpr(requires {Enum::None;})
    return Enum::None;
  else
    return Enum::Boxcar;
}

template<typename Config>
void loadFilterStride(const Config& cfg,QSpinBox *stride,QLabel *label){
  if constexpr(requires {cfg.stride;}){
    stride->setValue(cfg.stride);
  }else{
    stride->hide();
    label->hide();
  }
}

template<typename Config>
void readFilterStride(Config& cfg,const QSpinBox *stride){
  if constexpr(requires {cfg.stride;})
    cfg.stride=stride->value();
}

template<typename Panel>
void notifyOnEdit(QComboBox *box,Panel *panel){
  QObject::connect(box,QOverload<int>::of(&QComboBox::currentIndexChanged),
                   panel,&Panel::configEdited);
}

template<typename Panel>
void notifyOnEdit(QSpinBox *box,Panel *panel){
  QObject::connect(box,QOverload<int>::of(&QSpinBox::valueChanged),
                   panel,&Panel::configEdited);
}

template<typename Panel>
void notifyOnEdit(QDoubleSpinBox *box,Panel *panel){
  QObject::connect(box,QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                   panel,&Panel::configEdited);
}

enum BaselineColumn{NameColumn,SnrFoundColumn,SnrLostColumn,TrackColumn,SelectColumn};
constexpr double snrIncrement=0.01;

class BaselineHeader:public QHeaderView{
public:
  explicit BaselineHeader(QWidget *parent):QHeaderView(Qt::Horizontal,parent){}

protected:
  void paintSection(QPainter *painter,const QRect& rect,int column) const override{
    if(column<SnrFoundColumn||column>SnrLostColumn){
      QHeaderView::paintSection(painter,rect,column);
      return;
    }
    if(!rect.isValid())return;

    static const QString labels[]={
      QStringLiteral("SNR<sub>F</sub>"),QStringLiteral("SNR<sub>L</sub>")
    };
    QStyleOptionHeader option;
    initStyleOption(&option);
    initStyleOptionForIndex(&option,column);
    option.rect=rect;
    option.text.clear();
    style()->drawControl(QStyle::CE_Header,&option,painter,this);

    QTextDocument label;
    label.setDocumentMargin(0);
    label.setDefaultFont(font());
    label.setHtml(labels[column-SnrFoundColumn]);
    const QSizeF size=label.size();
    QAbstractTextDocumentLayout::PaintContext context;
    context.palette=option.palette;
    context.palette.setColor(QPalette::Text,option.palette.color(QPalette::ButtonText));
    painter->save();
    painter->setClipRect(rect);
    painter->translate(QRectF(rect).center()-QPointF(size.width()/2,size.height()/2));
    label.documentLayout()->draw(painter,context);
    painter->restore();
  }
};

template<typename Config>
bool sameBaselineVersion(const Config& cfg,int32_t version){
  if constexpr(requires {cfg.version;})
    return cfg.version==version;
  return true;
}

template<typename Config>
void setBaselineVersion(Config& cfg,int32_t version){
  if constexpr(requires {cfg.version;})
    cfg.version=version;
}

QDoubleSpinBox *snrEditor(QTableWidget *table,float value){
  auto *editor=new QDoubleSpinBox(table);
  editor->setDecimals(2);
  editor->setRange(-std::numeric_limits<float>::max(),std::numeric_limits<float>::max());
  editor->setKeyboardTracking(false);
  editor->setValue(value);
  return editor;
}

void setCenteredButton(QTableWidget *table,int row,int column,QAbstractButton *button){
  auto *cell=new QWidget(table);
  auto *layout=new QHBoxLayout(cell);
  layout->setContentsMargins(0,0,0,0);
  layout->addWidget(button,0,Qt::AlignCenter);
  table->setCellWidget(row,column,cell);
}

double roundedSnr(double value){
  return std::round(value/snrIncrement)*snrIncrement;
}

float adjustedSnr(float current,double other,double value,bool found,
                  double minimum=-std::numeric_limits<float>::max(),
                  double maximum=std::numeric_limits<float>::max()){
  const double lower=found?std::max(minimum,roundedSnr(other)+snrIncrement):minimum;
  const double upper=found?maximum:std::min(maximum,roundedSnr(other)-snrIncrement);
  if(lower>upper)return current;
  const float next=static_cast<float>(std::clamp(roundedSnr(value),lower,upper));
  return (found?next>other:next<other)?next:current;
}

double sliderSnr(int position,int steps,double minimum,double maximum){
  const double snr=std::exp(std::lerp(std::log(minimum),std::log(maximum),double(position)/steps));
  return std::clamp(roundedSnr(snr),minimum,maximum);
}

int sliderPosition(double value,int steps,double minimum,double maximum){
  if(!std::isfinite(value))return 0;
  const double snr=std::clamp(value,minimum,maximum);
  return static_cast<int>(std::lround(steps*std::log(snr/minimum)/std::log(maximum/minimum)));
}
}

FringeTrackerCommandPanel::FringeTrackerCommandPanel(QWidget *parent):
  QWidget(parent),ui(std::make_unique<Ui::FringeTrackerCommandPanel>()){
  ui->setupUi(this);
  connect(ui->start,&QPushButton::clicked,this,[this]{
    requestCommand(FringeTrackerCommand::CommandType::Start);
  });
  connect(ui->stop,&QPushButton::clicked,this,[this]{
    requestCommand(FringeTrackerCommand::CommandType::Stop);
  });
}

FringeTrackerCommandPanel::~FringeTrackerCommandPanel()=default;

FringeTrackerCommand FringeTrackerCommandPanel::config() const{
  return loadedConfig;
}

void FringeTrackerCommandPanel::setConfig(const FringeTrackerCommand& cfg){
  loadedConfig=cfg;
}

void FringeTrackerCommandPanel::requestCommand(FringeTrackerCommand::CommandType command){
  loadedConfig.cmd=static_cast<uint8_t>(command);
  emit configEdited();
  emit commandRequested(command);
}

PhasorsAveragePanel::PhasorsAveragePanel(QWidget *parent):
  QWidget(parent),ui(std::make_unique<Ui::PhasorsAveragePanel>()){
  ui->setupUi(this);
  using Type=PhasorsAverageConfig::AverageType;
  addNone<Type>(ui->avgType,tr("None"));
  addChoice(ui->avgType,tr("Boxcar"),Type::Boxcar);
  addChoice(ui->avgType,tr("Leaky box"),Type::LeakyBox);
  PhasorsAverageConfig cfg{};
  cfg.avgType=Type::Boxcar;
  cfg.tavg=1;
  cfg.stride=1;
  setConfig(cfg);
  notifyOnEdit(ui->avgType,this);
  notifyOnEdit(ui->tavg,this);
  notifyOnEdit(ui->stride,this);
}

PhasorsAveragePanel::~PhasorsAveragePanel()=default;

void PhasorsAveragePanel::setConfig(const PhasorsAverageConfig& cfg){
  const QSignalBlocker blocker(this);
  loadedConfig=cfg;
  loadChoice(ui->avgType,cfg.avgType);
  ui->tavg->setValue(cfg.tavg);
  ui->stride->setValue(cfg.stride);
}

PhasorsAverageConfig PhasorsAveragePanel::config() const{
  PhasorsAverageConfig cfg=loadedConfig;
  cfg.avgType=readChoice(ui->avgType,cfg.avgType);
  cfg.tavg=static_cast<float>(ui->tavg->value());
  cfg.stride=ui->stride->value();
  return cfg;
}

CalcPowerSpectrumPanel::CalcPowerSpectrumPanel(QWidget *parent):
  QWidget(parent),ui(std::make_unique<Ui::CalcPowerSpectrumPanel>()){
  ui->setupUi(this);
  ui->calcType->addItem(tr("FFT"),static_cast<int>(CalcPowerSpectrumConfig::CalcType::FFT));
  ui->calcType->addItem(tr("DFT"),static_cast<int>(CalcPowerSpectrumConfig::CalcType::DFT));
  CalcPowerSpectrumConfig cfg{};
  cfg.calcType=CalcPowerSpectrumConfig::CalcType::DFT;
  cfg.dftMin=static_cast<float>(ui->dftMin->value());
  cfg.dftMax=static_cast<float>(ui->dftMax->value());
  cfg.dftStep=static_cast<float>(ui->dftStep->value());
  cfg.nOver=ui->nOver->value();
  setConfig(cfg);

  connect(ui->calcType,QOverload<int>::of(&QComboBox::currentIndexChanged),
          this,&CalcPowerSpectrumPanel::controlsEdited);
  connect(ui->nOver,QOverload<int>::of(&QSpinBox::valueChanged),
          this,&CalcPowerSpectrumPanel::controlsEdited);
  for(QDoubleSpinBox *field:{ui->dftMin,ui->dftMax,ui->dftStep})
    connect(field,QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this,&CalcPowerSpectrumPanel::controlsEdited);
}

CalcPowerSpectrumPanel::~CalcPowerSpectrumPanel()=default;

void CalcPowerSpectrumPanel::setConfig(const CalcPowerSpectrumConfig& cfg){
  const QSignalBlocker blocker(this);
  loadedConfig=cfg;
  ui->calcType->setCurrentIndex(ui->calcType->findData(static_cast<int>(cfg.calcType)));
  ui->nOver->setValue(cfg.nOver);

  // The tracker can leave the DFT grid unset in its initial FFT configuration.
  const bool unsetGrid=cfg.dftMin==0&&cfg.dftMax==0&&cfg.dftStep==0;
  ui->dftMin->setValue(unsetGrid?-100:cfg.dftMin);
  ui->dftMax->setValue(unsetGrid?100:cfg.dftMax);
  ui->dftStep->setValue(unsetGrid?1:cfg.dftStep);
  controlsEdited();
}

CalcPowerSpectrumConfig CalcPowerSpectrumPanel::config() const{
  CalcPowerSpectrumConfig cfg=loadedConfig;
  if(ui->calcType->currentIndex()>=0)
    cfg.calcType=static_cast<CalcPowerSpectrumConfig::CalcType>(ui->calcType->currentData().toInt());
  cfg.dftMin=static_cast<float>(ui->dftMin->value());
  cfg.dftMax=static_cast<float>(ui->dftMax->value());
  cfg.dftStep=static_cast<float>(ui->dftStep->value());
  cfg.nOver=static_cast<int16_t>(ui->nOver->value());
  return cfg;
}

void CalcPowerSpectrumPanel::controlsEdited(){
  const CalcPowerSpectrumConfig cfg=config();
  const bool dft=cfg.calcType==CalcPowerSpectrumConfig::CalcType::DFT;
  const bool validRange=!dft||cfg.dftMin<=cfg.dftMax;
  ui->parameters->setCurrentWidget(dft?ui->dftPage:ui->fftPage);
  ui->rangeError->setVisible(!validRange);
  if(ui->calcType->currentIndex()>=0&&validRange)
    emit configEdited();
}

PowerSpectrumAveragePanel::PowerSpectrumAveragePanel(QWidget *parent):
  QWidget(parent),ui(std::make_unique<Ui::PowerSpectrumAveragePanel>()){
  ui->setupUi(this);
  using Type=PowerSpectrumAverageConfig::AverageType;
  addNone<Type>(ui->avgType,tr("None"));
  addChoice(ui->avgType,tr("Boxcar"),Type::Boxcar);
  addChoice(ui->avgType,tr("Leaky box"),Type::LeakyBox);
  PowerSpectrumAverageConfig cfg{};
  cfg.avgType=Type::Boxcar;
  cfg.tavg=1;
  setConfig(cfg);
  notifyOnEdit(ui->avgType,this);
  notifyOnEdit(ui->tavg,this);
}

PowerSpectrumAveragePanel::~PowerSpectrumAveragePanel()=default;

void PowerSpectrumAveragePanel::setConfig(const PowerSpectrumAverageConfig& cfg){
  const QSignalBlocker blocker(this);
  loadedConfig=cfg;
  loadChoice(ui->avgType,cfg.avgType);
  ui->tavg->setValue(cfg.tavg);
}

PowerSpectrumAverageConfig PowerSpectrumAveragePanel::config() const{
  PowerSpectrumAverageConfig cfg=loadedConfig;
  cfg.avgType=readChoice(ui->avgType,cfg.avgType);
  cfg.tavg=ui->tavg->value();
  return cfg;
}

PowerSpectrumSmoothPanel::PowerSpectrumSmoothPanel(QWidget *parent):
  QWidget(parent),ui(std::make_unique<Ui::PowerSpectrumSmoothPanel>()){
  ui->setupUi(this);
  using Type=decltype(loadedConfig.smoothType);
  addChoice(ui->smoothType,tr("None"),Type::None);
  addChoice(ui->smoothType,tr("Boxcar"),Type::Boxcar);
  addChoice(ui->smoothType,tr("Gaussian"),Type::Gaussian);
  const double defaultWidth=ui->width->value();
  FringeTrackerWidgets::SmoothingConfig cfg{};
  cfg.smoothType=Type::Gaussian;
  cfg.width=static_cast<decltype(cfg.width)>(defaultWidth);
  setConfig(cfg);
  const auto edited=[this,defaultWidth]{
    if(readChoice(ui->smoothType,loadedConfig.smoothType)!=Type::None&&ui->width->value()==0){
      const QSignalBlocker blocker(ui->width);
      ui->width->setValue(defaultWidth);
    }
    emit configEdited();
  };
  connect(ui->smoothType,QOverload<int>::of(&QComboBox::currentIndexChanged),this,edited);
  connect(ui->width,QOverload<double>::of(&QDoubleSpinBox::valueChanged),this,edited);
}

PowerSpectrumSmoothPanel::~PowerSpectrumSmoothPanel()=default;

void PowerSpectrumSmoothPanel::setConfig(const FringeTrackerWidgets::SmoothingConfig& cfg){
  const QSignalBlocker blocker(this);
  loadedConfig=cfg;
  loadChoice(ui->smoothType,cfg.smoothType);
  ui->width->setValue(cfg.width);
}

FringeTrackerWidgets::SmoothingConfig PowerSpectrumSmoothPanel::config() const{
  FringeTrackerWidgets::SmoothingConfig cfg=loadedConfig;
  cfg.smoothType=readChoice(ui->smoothType,cfg.smoothType);
  cfg.width=static_cast<decltype(cfg.width)>(ui->width->value());
  return cfg;
}

AnalyzePowerSpectrumPanel::AnalyzePowerSpectrumPanel(QWidget *parent):
  QWidget(parent),ui(std::make_unique<Ui::AnalyzePowerSpectrumPanel>()){
  ui->setupUi(this);
  AnalyzePowerSpectrumConfig cfg{};
  cfg.width=40;
  setConfig(cfg);
  notifyOnEdit(ui->width,this);
}

AnalyzePowerSpectrumPanel::~AnalyzePowerSpectrumPanel()=default;

void AnalyzePowerSpectrumPanel::setConfig(const AnalyzePowerSpectrumConfig& cfg){
  const QSignalBlocker blocker(this);
  loadedConfig=cfg;
  ui->width->setValue(cfg.width);
}

AnalyzePowerSpectrumConfig AnalyzePowerSpectrumPanel::config() const{
  AnalyzePowerSpectrumConfig cfg=loadedConfig;
  cfg.width=static_cast<float>(ui->width->value());
  return cfg;
}

DelayFilterPanel::DelayFilterPanel(QWidget *parent):
  QWidget(parent),ui(std::make_unique<Ui::DelayFilterPanel>()){
  ui->setupUi(this);
  using Type=decltype(loadedConfig.filteringType);
  addNone<Type>(ui->filterType,tr("None"));
  addChoice(ui->filterType,tr("Boxcar"),Type::Boxcar);
  addChoice(ui->filterType,tr("Leaky box"),Type::LeakyBox);
  addChoice(ui->filterType,tr("Median"),Type::Median);
  DelayFilterConfig cfg{};
  cfg.filteringType=noneOrBoxcar<Type>();
  cfg.tfilter=1;
  ui->stride->setValue(1);
  readFilterStride(cfg,ui->stride);
  setConfig(cfg);
  notifyOnEdit(ui->filterType,this);
  notifyOnEdit(ui->tfilter,this);
  notifyOnEdit(ui->stride,this);
}

DelayFilterPanel::~DelayFilterPanel()=default;

void DelayFilterPanel::setConfig(const DelayFilterConfig& cfg){
  const QSignalBlocker blocker(this);
  loadedConfig=cfg;
  loadChoice(ui->filterType,cfg.filteringType);
  ui->tfilter->setValue(cfg.tfilter);
  loadFilterStride(cfg,ui->stride,ui->strideLabel);
}

DelayFilterConfig DelayFilterPanel::config() const{
  DelayFilterConfig cfg=loadedConfig;
  cfg.filteringType=readChoice(ui->filterType,cfg.filteringType);
  cfg.tfilter=static_cast<decltype(cfg.tfilter)>(ui->tfilter->value());
  readFilterStride(cfg,ui->stride);
  return cfg;
}

StateMachinesPanel::StateMachinesPanel(QWidget *parent):
  QWidget(parent),ui(std::make_unique<Ui::StateMachinesPanel>()),
  baselineSelection(new QButtonGroup(this)){
  ui->setupUi(this);
  auto *header=new BaselineHeader(ui->baselines);
  ui->baselines->setHorizontalHeader(header);
  header->setSectionResizeMode(QHeaderView::Stretch);
  header->setSectionResizeMode(TrackColumn,QHeaderView::ResizeToContents);
  header->setSectionResizeMode(SelectColumn,QHeaderView::ResizeToContents);
  connect(baselineSelection,&QButtonGroup::idToggled,this,[this](int,bool checked){
    if(checked)publishSelectedSnr();
  });
  StateMachinesConfig cfg{};
  cfg.sc={10,50,10000,25,2};
  cfg.stride=1;
  setConfig(cfg);
  notifyOnEdit(ui->hold,this);
  notifyOnEdit(ui->amin,this);
  notifyOnEdit(ui->amax,this);
  notifyOnEdit(ui->step,this);
  notifyOnEdit(ui->factor,this);
  notifyOnEdit(ui->stride,this);
  notifyOnEdit(ui->tFound,this);
  notifyOnEdit(ui->tLost,this);
}

StateMachinesPanel::~StateMachinesPanel()=default;

void StateMachinesPanel::config(const BaselineNameConfig& cfg){
  snrMouseEditChanged=false;
  baselineNames.clear();
  for(const auto& name:cfg.names)
    baselineNames.append(QString::fromStdString(name));
  baselineVersion=cfg.version;
  setBaselineVersion(loadedConfig,baselineVersion);
  loadedConfig.bc.assign(cfg.names.size(),defaultBaseline);
  {
    const QSignalBlocker blocker(this);
    ui->tFound->setValue(defaultBaseline.TFound);
    ui->tLost->setValue(defaultBaseline.TLost);
  }
  refreshBaselines();
  emit configEdited();
}

void StateMachinesPanel::setConfig(const StateMachinesConfig& cfg){
  if(!baselineNames.isEmpty()&&
     (cfg.bc.size()!=static_cast<std::size_t>(baselineNames.size())||
      !sameBaselineVersion(cfg,baselineVersion)))
    return;

  {
    const QSignalBlocker blocker(this);
    snrMouseEditChanged=false;
    loadedConfig=cfg;
    ui->hold->setValue(cfg.sc.hold);
    ui->amin->setValue(cfg.sc.Amin);
    ui->amax->setValue(cfg.sc.Amax);
    ui->step->setValue(cfg.sc.step);
    ui->factor->setValue(cfg.sc.factor);
    ui->stride->setValue(cfg.stride);
    if(!cfg.bc.empty()){
      ui->tFound->setValue(cfg.bc.front().TFound);
      ui->tLost->setValue(cfg.bc.front().TLost);
    }
  }
  refreshBaselines();
}

void StateMachinesPanel::refreshBaselines(){
  auto *table=ui->baselines;
  const int previous=baselineSelection->checkedId();
  const QString previousName=previous>=0?table->item(previous,NameColumn)->text():QString{};
  {
    const QSignalBlocker blocker(baselineSelection);
    for(auto *button:baselineSelection->buttons())
      baselineSelection->removeButton(button);
    for(int row=0;row<table->rowCount();row++)
      for(int col=SnrFoundColumn;col<=SnrLostColumn;col++)
        table->cellWidget(row,col)->disconnect(this);
    table->setRowCount(0);
    table->setRowCount(static_cast<int>(baselineNames.size()));

    for(int row=0;row<table->rowCount();row++){
      const auto& baseline=loadedConfig.bc[row];
      const QString& name=baselineNames.at(row);
      auto *item=new QTableWidgetItem(name);
      item->setFlags(item->flags()&~Qt::ItemIsEditable);
      table->setItem(row,NameColumn,item);

      auto *select=new QRadioButton;
      select->setAccessibleName(tr("Select baseline %1").arg(name));
      baselineSelection->addButton(select,row);
      setCenteredButton(table,row,SelectColumn,select);

      auto *track=new QCheckBox;
      track->setAccessibleName(tr("Track baseline %1").arg(name));
      track->setChecked(baseline.track!=0);
      setCenteredButton(table,row,TrackColumn,track);
      connect(track,&QCheckBox::toggled,this,[this,row](bool enabled){
        loadedConfig.bc[row].track=enabled?1:0;
        emit configEdited();
      });

      auto *snrFound=snrEditor(table,baseline.SNRFound);
      auto *snrLost=snrEditor(table,baseline.SNRLost);
      table->setCellWidget(row,SnrFoundColumn,snrFound);
      table->setCellWidget(row,SnrLostColumn,snrLost);
      connect(snrFound,QOverload<double>::of(&QDoubleSpinBox::valueChanged),this,[this,row](double value){
        changeSnr(row,SnrFoundColumn,value,false);
      });
      connect(snrLost,QOverload<double>::of(&QDoubleSpinBox::valueChanged),this,[this,row](double value){
        changeSnr(row,SnrLostColumn,value,false);
      });
    }

    const int next=previous>=0?static_cast<int>(baselineNames.indexOf(previousName)):-1;
    if(auto *button=baselineSelection->button(std::max(0,next)))
      button->setChecked(true);
  }
  publishSelectedSnr();
}

void StateMachinesPanel::publishSelectedSnr(){
  const int row=baselineSelection->checkedId();
  if(row<0){
    emit selectedSnrChanged(QString{},false,0,0);
    return;
  }
  const auto& baseline=loadedConfig.bc[row];
  emit selectedSnrChanged(baselineNames.at(row),true,baseline.SNRFound,baseline.SNRLost);
}

void StateMachinesPanel::setSelectedSnrFound(double value){
  changeSnr(baselineSelection->checkedId(),SnrFoundColumn,value,true);
}

void StateMachinesPanel::setSelectedSnrLost(double value){
  changeSnr(baselineSelection->checkedId(),SnrLostColumn,value,true);
}

void StateMachinesPanel::setSnrMouseEditActive(bool active){
  if(snrMouseEditActive==active)return;
  snrMouseEditActive=active;
  if(!active&&snrMouseEditChanged){
    snrMouseEditChanged=false;
    emit configEdited();
  }
}

void StateMachinesPanel::changeSnr(int row,int column,double value,bool fromSlider){
  if(row<0||!std::isfinite(value))return;

  auto& baseline=loadedConfig.bc[row];
  const bool found=column==SnrFoundColumn;
  auto& threshold=found?baseline.SNRFound:baseline.SNRLost;
  const double other=found?baseline.SNRLost:baseline.SNRFound;
  const float previous=threshold;
  threshold=adjustedSnr(previous,other,value,found);
  {
    auto *editor=static_cast<QDoubleSpinBox*>(ui->baselines->cellWidget(row,column));
    const QSignalBlocker blocker(editor);
    editor->setValue(threshold);
  }
  const bool changed=threshold!=previous;
  if(row==baselineSelection->checkedId())
    publishSelectedSnr();
  if(!changed)return;
  if(fromSlider&&snrMouseEditActive)
    snrMouseEditChanged=true;
  else
    emit configEdited();
}

StateMachinesConfig StateMachinesPanel::config() const{
  StateMachinesConfig cfg=loadedConfig;
  cfg.sc.hold=ui->hold->value();
  cfg.sc.Amin=ui->amin->value();
  cfg.sc.Amax=ui->amax->value();
  cfg.sc.step=ui->step->value();
  cfg.sc.factor=ui->factor->value();
  cfg.stride=ui->stride->value();
  for(auto& baseline:cfg.bc){
    baseline.TFound=ui->tFound->value();
    baseline.TLost=ui->tLost->value();
  }
  return cfg;
}

SnrSlidersPanel::SnrSlidersPanel(QWidget *parent):
  QWidget(parent),ui(std::make_unique<Ui::SnrSlidersPanel>()){
  ui->setupUi(this);
  noBaselineText=ui->baselineLabel->text();
  resizeReadouts();
  setSelectedBaseline(QString{},false,0,0);
  connect(ui->rangeButton,&QToolButton::clicked,this,&SnrSlidersPanel::editSnrRange);
  ui->foundSlider->installEventFilter(this);
  ui->lostSlider->installEventFilter(this);
  connect(ui->foundSlider,&QSlider::valueChanged,this,[this](int position){
    editSnr(true,position);
  });
  connect(ui->lostSlider,&QSlider::valueChanged,this,[this](int position){
    editSnr(false,position);
  });
}

SnrSlidersPanel::~SnrSlidersPanel()=default;

bool SnrSlidersPanel::eventFilter(QObject *watched,QEvent *event){
  if(event->type()==QEvent::MouseButtonPress||event->type()==QEvent::MouseButtonDblClick){
    const auto button=static_cast<QMouseEvent*>(event)->button();
    if(!activeMouseSlider&&(button==Qt::LeftButton||button==Qt::MiddleButton)){
      activeMouseSlider=watched;
      activeMouseButton=button;
      emit mouseEditActiveChanged(true);
    }
  }else if(event->type()==QEvent::MouseButtonRelease&&watched==activeMouseSlider&&
           static_cast<QMouseEvent*>(event)->button()==activeMouseButton){
    activeMouseSlider=nullptr;
    activeMouseButton=Qt::NoButton;
    emit mouseEditActiveChanged(false);
  }
  return QWidget::eventFilter(watched,event);
}

void SnrSlidersPanel::editSnrRange(){
  QDialog dialog(this);
  dialog.setWindowTitle(tr("SNR slider range"));
  QFormLayout form(&dialog);
  QDoubleSpinBox minimum,maximum;
  for(auto *field:{&minimum,&maximum}){
    field->setDecimals(2);
    field->setRange(snrIncrement,std::numeric_limits<float>::max());
    field->setMaximumWidth(120);
  }
  minimum.setValue(minimumSnr);
  maximum.setValue(maximumSnr);
  form.addRow(tr("&Minimum SNR"),&minimum);
  form.addRow(tr("Ma&ximum SNR"),&maximum);

  QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
  form.addRow(&buttons);
  const auto validate=[&]{
    buttons.button(QDialogButtonBox::Ok)->setEnabled(minimum.value()<maximum.value());
  };
  validate();
  connect(&minimum,&QDoubleSpinBox::valueChanged,&dialog,validate);
  connect(&maximum,&QDoubleSpinBox::valueChanged,&dialog,validate);
  connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
  connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
  if(dialog.exec()!=QDialog::Accepted)return;

  minimumSnr=minimum.value();
  maximumSnr=maximum.value();
  resizeReadouts();
  syncSliderPositions();
}

void SnrSlidersPanel::editSnr(bool found,int position){
  const auto *slider=found?ui->foundSlider:ui->lostSlider;
  const float current=static_cast<float>(found?selectedFound:selectedLost);
  const double other=found?selectedLost:selectedFound;
  const double requested=sliderSnr(position,slider->maximum(),minimumSnr,maximumSnr);
  const float next=adjustedSnr(current,other,requested,found,minimumSnr,maximumSnr);
  if(next==current){
    if(static_cast<float>(requested)!=current)syncSliderPositions();
    return;
  }
  if(found)emit snrFoundEdited(next);
  else emit snrLostEdited(next);
}

void SnrSlidersPanel::resizeReadouts(){
  const double largest=std::max(100.0,maximumSnr);
  const int digits=1+static_cast<int>(std::log10(largest));
  const double ones=(std::pow(10.0,digits)-snrIncrement)/9;
  int width=0;
  for(auto *label:{ui->foundValue,ui->lostValue}){
    const QString text=label->text();
    for(int digit=1;digit<=9;digit++){
      label->setText(locale().toString(ones*digit,'f',2));
      width=std::max(width,label->sizeHint().width());
    }
    label->setText(text);
    width=std::max(width,label->sizeHint().width());
  }
  ui->foundValue->setFixedWidth(width);
  ui->lostValue->setFixedWidth(width);
}

void SnrSlidersPanel::setSelectedBaseline(const QString& name,bool editable,double found,double lost){
  selectedFound=editable?found:0;
  selectedLost=editable?lost:0;
  ui->baselineLabel->setText(editable?name:noBaselineText);
  ui->foundSlider->setEnabled(editable);
  ui->lostSlider->setEnabled(editable);
  ui->foundValue->setText(editable?locale().toString(found,'f',2):QStringLiteral("—"));
  ui->lostValue->setText(editable?locale().toString(lost,'f',2):QStringLiteral("—"));
  if(ui->foundValue->sizeHint().width()>ui->foundValue->width()||
     ui->lostValue->sizeHint().width()>ui->lostValue->width())
    resizeReadouts();
  syncSliderPositions();
}

void SnrSlidersPanel::syncSliderPositions(){
  const QSignalBlocker foundBlocker(ui->foundSlider);
  const QSignalBlocker lostBlocker(ui->lostSlider);
  ui->foundSlider->setValue(sliderPosition(selectedFound,ui->foundSlider->maximum(),minimumSnr,maximumSnr));
  ui->lostSlider->setValue(sliderPosition(selectedLost,ui->lostSlider->maximum(),minimumSnr,maximumSnr));
}

OutputPanel::OutputPanel(QWidget *parent):
  QWidget(parent),ui(std::make_unique<Ui::OutputPanel>()){
  ui->setupUi(this);
  ui->maximum->setValue(10);
  OutputConfig cfg{};
  cfg.Max=std::numeric_limits<double>::infinity();
  cfg.Gain=ui->gain->value();
  cfg.stride=1;
  setConfig(cfg);
  connect(ui->unlimited,&QCheckBox::toggled,ui->maximum,&QWidget::setDisabled);
  connect(ui->unlimited,&QCheckBox::toggled,this,&OutputPanel::configEdited);
  notifyOnEdit(ui->maximum,this);
  notifyOnEdit(ui->gain,this);
  notifyOnEdit(ui->stride,this);
}

OutputPanel::~OutputPanel()=default;

void OutputPanel::setConfig(const OutputConfig& cfg){
  const QSignalBlocker blocker(this);
  loadedConfig=cfg;
  const bool unlimited=cfg.Max==std::numeric_limits<double>::infinity();
  ui->unlimited->setChecked(unlimited);
  ui->maximum->setDisabled(unlimited);
  if(!unlimited)
    ui->maximum->setValue(cfg.Max);
  ui->gain->setValue(cfg.Gain);
  ui->stride->setValue(cfg.stride);
}

OutputConfig OutputPanel::config() const{
  OutputConfig cfg=loadedConfig;
  cfg.Max=ui->unlimited->isChecked()?std::numeric_limits<double>::infinity():ui->maximum->value();
  cfg.Gain=ui->gain->value();
  cfg.stride=ui->stride->value();
  return cfg;
}
