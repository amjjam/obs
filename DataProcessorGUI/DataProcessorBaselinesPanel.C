#include "DataProcessorBaselinesPanel.H"
#include "ui_DataProcessorBaselinesPanel.h"

#include <QAbstractItemModel>
#include <QDoubleValidator>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLineEdit>
#include <QLocale>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStyledItemDelegate>

#include <cmath>
#include <limits>

namespace{
  constexpr unsigned int channelCount=256; // NL in amjFourier.H.
  enum Column{Name, FringePeriod, FirstChannel, LastChannel, ChannelSum};

  QString periodText(double period){
    QLocale locale=QLocale::c();
    locale.setNumberOptions(QLocale::OmitGroupSeparator);
    return locale.toString(period,'g',QLocale::FloatingPointShortest);
  }

  class BaselineDelegate: public QStyledItemDelegate{
  public:
    explicit BaselineDelegate(QObject *parent):QStyledItemDelegate(parent){}

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem&,
                          const QModelIndex& index) const override{
      if(index.column()==Name)
        return new QLineEdit(parent);
      if(index.column()==FringePeriod){
        auto *editor=new QLineEdit(parent);
        auto *validator=new QDoubleValidator(0,std::numeric_limits<double>::max(),-1,editor);
        QLocale locale=QLocale::c();
        locale.setNumberOptions(QLocale::RejectGroupSeparator);
        validator->setLocale(locale);
        editor->setValidator(validator);
        return editor;
      }

      const int first=index.siblingAtColumn(FirstChannel).data(Qt::EditRole).toInt();
      const int last=index.siblingAtColumn(LastChannel).data(Qt::EditRole).toInt();
      const int sum=index.siblingAtColumn(ChannelSum).data(Qt::EditRole).toInt();
      auto *editor=new QSpinBox(parent);
      editor->setKeyboardTracking(false);
      switch(index.column()){
      case FirstChannel: editor->setRange(0,last-sum+1); break;
      case LastChannel: editor->setRange(first+sum-1,channelCount-1); break;
      case ChannelSum: editor->setRange(1,last-first+1); break;
      }
      return editor;
    }

    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex& index) const override{
      if(index.column()==FringePeriod){
        bool ok;
        const double period=static_cast<QLineEdit *>(editor)->text().toDouble(&ok);
        if(ok&&std::isfinite(period)&&period>0)
          model->setData(index,periodText(period),Qt::EditRole);
      }else if(index.column()==Name){
        const QString name=static_cast<QLineEdit *>(editor)->text();
        if(!name.trimmed().isEmpty())
          model->setData(index,name,Qt::EditRole);
      }else{
        QStyledItemDelegate::setModelData(editor,model,index);
      }
    }
  };
}

DataProcessorBaselinesPanel::DataProcessorBaselinesPanel(QWidget *parent):
  QWidget(parent),ui(std::make_unique<Ui::DataProcessorBaselinesPanel>()){
  ui->setupUi(this);
  ui->baselines->setItemDelegate(new BaselineDelegate(ui->baselines));
  ui->baselines->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  ui->baselines->horizontalHeaderItem(FringePeriod)->setToolTip(
    tr("Period in pixels at the shortest wavelength (camera channel 255)"));
  ui->baselines->horizontalHeaderItem(FirstChannel)->setToolTip(
    tr("First camera channel, starting at 0"));
  ui->baselines->horizontalHeaderItem(LastChannel)->setToolTip(
    tr("Last camera channel, inclusive"));
  ui->baselines->horizontalHeaderItem(ChannelSum)->setToolTip(
    tr("Consecutive channels per phasor. An incomplete group is dropped."));

  connect(ui->addBaseline,&QToolButton::clicked,this,&DataProcessorBaselinesPanel::addBaseline);
  connect(ui->removeBaseline,&QToolButton::clicked,this,&DataProcessorBaselinesPanel::removeBaseline);
  connect(ui->baselines,&QTableWidget::itemChanged,this,&DataProcessorBaselinesPanel::configEdited);
  connect(ui->baselines->selectionModel(),&QItemSelectionModel::selectionChanged,this,[this]{
    ui->removeBaseline->setEnabled(ui->baselines->selectionModel()->hasSelection());
  });
}

DataProcessorBaselinesPanel::~DataProcessorBaselinesPanel()=default;

std::vector<DataProcessorBaselineConfig> DataProcessorBaselinesPanel::config() const{
  std::vector<DataProcessorBaselineConfig> baselines;
  baselines.reserve(ui->baselines->rowCount());
  for(int row=0;row<ui->baselines->rowCount();++row){
    const auto *table=ui->baselines;
    const unsigned int first=table->item(row,FirstChannel)->data(Qt::EditRole).toUInt();
    const unsigned int last=table->item(row,LastChannel)->data(Qt::EditRole).toUInt();
    baselines.push_back({table->item(row,Name)->text().toStdString(),
                         table->item(row,FringePeriod)->text().toDouble(),
                         first,last-first+1,
                         table->item(row,ChannelSum)->data(Qt::EditRole).toUInt()});
  }
  return baselines;
}

bool DataProcessorBaselinesPanel::setConfig(const std::vector<DataProcessorBaselineConfig>& baselines){
  for(const auto& baseline:baselines){
    if(QString::fromStdString(baseline.name).trimmed().isEmpty()
       ||!std::isfinite(baseline.fringePeriod)||baseline.fringePeriod<=0
       ||baseline.firstChannel>=channelCount
       ||baseline.channelCount>channelCount-baseline.firstChannel
       ||baseline.channelSum==0||baseline.channelSum>baseline.channelCount)
      return false;
  }

  const QSignalBlocker block(ui->baselines);
  ui->baselines->setRowCount(0);
  for(const auto& baseline:baselines)
    appendBaseline(baseline);
  return true;
}

void DataProcessorBaselinesPanel::appendBaseline(const DataProcessorBaselineConfig& baseline){
  auto *table=ui->baselines;
  const int row=table->rowCount();
  table->insertRow(row);
  table->setItem(row,Name,new QTableWidgetItem(QString::fromStdString(baseline.name)));
  table->setItem(row,FringePeriod,new QTableWidgetItem(periodText(baseline.fringePeriod)));

  const int first=baseline.firstChannel;
  const int last=first+baseline.channelCount-1;
  const int values[]={first,last,int(baseline.channelSum)};
  for(int col=FirstChannel;col<=ChannelSum;++col){
    auto *item=new QTableWidgetItem;
    item->setData(Qt::EditRole,values[col-FirstChannel]);
    table->setItem(row,col,item);
  }
}

void DataProcessorBaselinesPanel::addBaseline(){
  auto *table=ui->baselines;
  int number=table->rowCount()+1;
  QString name=tr("Baseline %1").arg(number);
  while(!table->findItems(name,Qt::MatchExactly).isEmpty())
    name=tr("Baseline %1").arg(++number);

  {
    const QSignalBlocker block(table);
    appendBaseline({name.toStdString(),3.34,0,channelCount,1});
    table->selectRow(table->rowCount()-1);
  }
  emit configEdited();
}

void DataProcessorBaselinesPanel::removeBaseline(){
  auto *table=ui->baselines;
  const auto rows=table->selectionModel()->selectedRows();
  if(rows.isEmpty())
    return;

  {
    const QSignalBlocker block(table);
    table->removeRow(rows.front().row());
  }
  emit configEdited();
}
