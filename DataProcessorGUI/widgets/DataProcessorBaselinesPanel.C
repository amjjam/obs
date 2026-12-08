#include "DataProcessorBaselinesPanel.H"
#include "ui_DataProcessorBaselinesPanel.h"

#include <QAbstractItemView>
#include <QAbstractItemModel>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleValidator>
#include <QEvent>
#include <QFormLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLineEdit>
#include <QLocale>
#include <QPersistentModelIndex>
#include <QPushButton>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStyledItemDelegate>
#include <QStyleOptionViewItem>

#include <algorithm>
#include <cmath>
#include <limits>

namespace{
  constexpr unsigned int channelCount=256; // NL in amjFourier.H.
  enum Column{Name, FringePeriod, Band, FirstChannel, LastChannel, ChannelSum};

  struct ChannelPreset{
    const char *name;
    int first,last;
  };

  // Replace the example J, H, and K ranges once the channels are calibrated.
  constexpr std::array<ChannelPreset,4> channelPresets{{
    {QT_TRANSLATE_NOOP("DataProcessorBaselinesPanel","All"),0,channelCount-1},
    {"J",217,255},
    {"H",178,216},
    {"K",140,177}
  }};

  void setupBandSelector(QComboBox *band){
    band->setAccessibleName(DataProcessorBaselinesPanel::tr("Wavelength band"));
    band->setPlaceholderText(DataProcessorBaselinesPanel::tr("Custom"));
    for(const auto& preset:channelPresets)
      band->addItem(DataProcessorBaselinesPanel::tr(preset.name));
  }

  QString periodText(double period){
    QLocale locale=QLocale::c();
    locale.setNumberOptions(QLocale::OmitGroupSeparator);
    return locale.toString(period,'g',QLocale::FloatingPointShortest);
  }

  class PeriodValidator:public QDoubleValidator{
  public:
    explicit PeriodValidator(QObject *parent,const QPersistentModelIndex& index={}):
      QDoubleValidator(std::numeric_limits<double>::denorm_min(),
                       std::numeric_limits<double>::max(),-1,parent),index(index){
      QLocale locale=QLocale::c();
      locale.setNumberOptions(QLocale::RejectGroupSeparator);
      setLocale(locale);
    }

    void fixup(QString& input) const override{
      if(index.isValid())
        input=index.data(Qt::EditRole).toString();
    }

  private:
    QPersistentModelIndex index;
  };

  void populatePeriodPresets(QComboBox *editor,const std::array<double,3>& presets){
    const QString period=editor->currentText();
    const QSignalBlocker block(editor);
    editor->clear();
    for(double preset:presets)
      editor->addItem(periodText(preset));
    editor->addItem(DataProcessorBaselinesPanel::tr("Edit presets…"));
    editor->setCurrentIndex(-1);
    editor->setEditText(period);
    auto *view=editor->view();
    view->setMinimumWidth(view->sizeHintForColumn(0)+8);
  }

  class BaselineSelectionVisibility:public QObject{
  public:
    explicit BaselineSelectionVisibility(QTableWidget *table):table(table){
      qApp->installEventFilter(this);
      connect(qApp,&QApplication::focusChanged,this,[this](QWidget *,QWidget *current){
        updateSelection(current);
      });
    }

    bool isVisible() const {return visible;}

  protected:
    bool eventFilter(QObject *watched,QEvent *event) override{
      if(event->type()==QEvent::MouseButtonPress||event->type()==QEvent::KeyPress){
        if(auto *widget=qobject_cast<QWidget *>(watched))
          updateSelection(widget);
      }
      return false;
    }

  private:
    void updateSelection(const QWidget *widget){
      while(widget&&widget!=table)
        widget=widget->parentWidget();
      const bool show=widget==table;
      if(visible!=show){
        visible=show;
        table->viewport()->update();
      }
    }

    QTableWidget *table;
    bool visible=false;
  };

  class BaselineNameDelegate:public QStyledItemDelegate{
  public:
    explicit BaselineNameDelegate(QTableWidget *table):
      QStyledItemDelegate(table),selectionVisibility(table){}

    void paint(QPainter *painter,const QStyleOptionViewItem& option,
               const QModelIndex& index) const override{
      auto paintOption=option;
      if(!selectionVisibility.isVisible())
        paintOption.state&=~(QStyle::State_Selected|QStyle::State_HasFocus);
      QStyledItemDelegate::paint(painter,paintOption,index);
    }

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem&,
                          const QModelIndex&) const override{
      return new QLineEdit(parent);
    }

    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex& index) const override{
      const QString name=static_cast<QLineEdit *>(editor)->text();
      if(!name.trimmed().isEmpty())
        model->setData(index,name,Qt::EditRole);
    }

  private:
    BaselineSelectionVisibility selectionVisibility;
  };
}

DataProcessorBaselinesPanel::DataProcessorBaselinesPanel(QWidget *parent):
  QWidget(parent),ui(std::make_unique<Ui::DataProcessorBaselinesPanel>()){
  ui->setupUi(this);
  auto *table=ui->baselines;
  table->setItemDelegateForColumn(Name,new BaselineNameDelegate(table));
  auto *header=table->horizontalHeader();
  header->setSectionResizeMode(QHeaderView::Fixed);

  QComboBox periodSizer(table);
  periodSizer.setEditable(true);
  periodSizer.setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
  periodSizer.setMinimumContentsLength(5);
  const int gridWidth=table->showGrid()?1:0;
  const int nameMinimum=periodSizer.sizeHint().width()+gridWidth;
  periodSizer.setSizeAdjustPolicy(QComboBox::AdjustToContents);
  periodSizer.setMinimumContentsLength(0);
  periodSizer.addItem(QStringLiteral("10.02"));
  const int periodMinimum=periodSizer.sizeHint().width()+gridWidth;
  header->resizeSection(FringePeriod,std::max(int(std::lround(0.6*nameMinimum)),periodMinimum));

  // Measure the editors before any rows are loaded.
  QComboBox bandSizer(table);
  setupBandSelector(&bandSizer);
  QSpinBox channelSizer(table);
  channelSizer.setRange(0,channelCount);
  int otherWidth=header->sectionSize(FringePeriod);
  for(int col=Band;col<=ChannelSum;++col){
    const int editorWidth=col==Band?bandSizer.sizeHint().width():channelSizer.sizeHint().width();
    header->resizeSection(col,std::max(header->sectionSizeHint(col),editorWidth+gridWidth));
    otherWidth+=header->sectionSize(col);
  }

  const auto margins=layout()->contentsMargins();
  const int tableFrame=2*table->frameWidth();
  const int rowHeight=table->verticalHeader()->defaultSectionSize();
  table->setMinimumHeight(header->sizeHint().height()+2*rowHeight+tableFrame);
  // Leave room for the vertical scrollbar when more rows are added.
  const int scrollbarWidth=table->verticalScrollBar()->sizeHint().width();
  setMinimumWidth(nameMinimum+otherWidth+tableFrame+scrollbarWidth
                  +margins.left()+margins.right());

  const auto fitName=[header,nameMinimum,otherWidth]{
    header->resizeSection(Name,std::max(nameMinimum,header->viewport()->width()-otherWidth));
  };
  connect(header,&QHeaderView::geometriesChanged,this,fitName);
  fitName();

  ui->baselines->horizontalHeaderItem(FringePeriod)->setToolTip(
    tr("Period in pixels at the shortest wavelength (camera channel 255)"));
  ui->baselines->horizontalHeaderItem(Band)->setToolTip(
    tr("Fill First and Last from a preset. J, H, and K use example ranges."));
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

  auto *periodItem=new QTableWidgetItem(periodText(baseline.fringePeriod));
  periodItem->setFlags(periodItem->flags()&~Qt::ItemIsEditable);
  periodItem->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);
  table->setItem(row,FringePeriod,periodItem);
  const QPersistentModelIndex periodIndex(table->model()->index(row,FringePeriod));
  auto *periodEditor=new QComboBox(table);
  periodEditor->setEditable(true);
  periodEditor->setInsertPolicy(QComboBox::NoInsert);
  periodEditor->setCompleter(nullptr);
  periodEditor->lineEdit()->setAlignment(Qt::AlignRight);
  periodEditor->setAccessibleName(tr("Fringe period"));
  periodEditor->setValidator(new PeriodValidator(periodEditor,periodIndex));
  populatePeriodPresets(periodEditor,periodPresets);
  periodEditor->setEditText(periodItem->text());
  table->setCellWidget(row,FringePeriod,periodEditor);

  const auto commitPeriod=[table,periodEditor,periodIndex](const QString& text){
    if(!periodIndex.isValid())
      return;
    bool ok;
    const double period=text.toDouble(&ok);
    if(ok&&std::isfinite(period)&&period>0){
      const QString formatted=periodText(period);
      periodEditor->setEditText(formatted);
      table->model()->setData(periodIndex,formatted,Qt::EditRole);
    }
  };
  connect(periodEditor->lineEdit(),&QLineEdit::editingFinished,periodEditor,
          [periodEditor,commitPeriod]{commitPeriod(periodEditor->currentText());});
  connect(periodEditor,&QComboBox::activated,periodEditor,
          [this,periodEditor,periodIndex,commitPeriod](int entry){
    if(entry<int(periodPresets.size())){
      commitPeriod(periodEditor->itemText(entry));
    }else{
      periodEditor->setCurrentIndex(-1);
      periodEditor->setEditText(periodIndex.data(Qt::EditRole).toString());
      editPeriodPresets();
    }
  });

  auto *band=new QComboBox(table);
  setupBandSelector(band);
  table->setCellWidget(row,Band,band);

  const int firstChannel=baseline.firstChannel;
  const int lastChannel=firstChannel+baseline.channelCount-1;
  const int values[]={firstChannel,lastChannel,int(baseline.channelSum)};
  const std::array<QSpinBox *,3> editors{new QSpinBox(table),new QSpinBox(table),
                                       new QSpinBox(table)};
  const auto syncChannels=[editors,band]{
    const auto [firstEditor,lastEditor,sumEditor]=editors;
    const int first=firstEditor->value();
    const int last=lastEditor->value();
    firstEditor->setMaximum(last-sumEditor->value()+1);
    lastEditor->setRange(first+sumEditor->value()-1,channelCount-1);
    sumEditor->setRange(1,last-first+1);
    const auto preset=std::find_if(channelPresets.begin(),channelPresets.end(),
                                   [first,last](const ChannelPreset& p){
      return p.first==first&&p.last==last;
    });
    band->setCurrentIndex(preset==channelPresets.end()?-1:int(preset-channelPresets.begin()));
  };
  for(int col=FirstChannel;col<=ChannelSum;++col){
    const int offset=col-FirstChannel;
    auto *item=new QTableWidgetItem;
    item->setFlags(item->flags()&~Qt::ItemIsEditable);
    item->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);
    item->setData(Qt::EditRole,values[offset]);
    table->setItem(row,col,item);

    auto *editor=editors[offset];
    editor->setRange(0,channelCount);
    editor->setValue(values[offset]);
    editor->setKeyboardTracking(false);
    editor->setAlignment(Qt::AlignRight);
    editor->setAccessibleName(table->horizontalHeaderItem(col)->text());
    table->setCellWidget(row,col,editor);

    const QPersistentModelIndex index(table->model()->index(row,col));
    connect(editor,&QSpinBox::valueChanged,editor,[table,index,syncChannels](int value){
      if(!index.isValid())
        return;
      syncChannels();
      table->model()->setData(index,value,Qt::EditRole);
    });
  }
  syncChannels();

  const QPersistentModelIndex bandIndex(table->model()->index(row,Band));
  connect(band,&QComboBox::activated,band,[this,table,bandIndex,editors,syncChannels](int entry){
    if(!bandIndex.isValid())
      return;
    const auto& preset=channelPresets[entry];
    if(editors[0]->value()==preset.first&&editors[1]->value()==preset.last)
      return;
    const int sum=std::min(editors[2]->value(),preset.last-preset.first+1);
    const int presetValues[]={preset.first,preset.last,sum};
    {
      const QSignalBlocker blockTable(table);
      for(int col=FirstChannel;col<=ChannelSum;++col){
        const int offset=col-FirstChannel;
        auto *editor=editors[offset];
        const QSignalBlocker blockEditor(editor);
        editor->setRange(0,channelCount);
        editor->setValue(presetValues[offset]);
        table->item(bandIndex.row(),col)->setData(Qt::EditRole,presetValues[offset]);
      }
      syncChannels();
    }
    emit configEdited();
  });
}

void DataProcessorBaselinesPanel::editPeriodPresets(){
  auto *dialog=new QDialog(this);
  dialog->setAttribute(Qt::WA_DeleteOnClose);
  dialog->setWindowTitle(tr("Edit fringe period presets"));
  auto *form=new QFormLayout(dialog);
  std::array<QLineEdit *,3> fields;
  for(std::size_t i=0;i<fields.size();i++){
    fields[i]=new QLineEdit(periodText(periodPresets[i]),dialog);
    fields[i]->setValidator(new PeriodValidator(fields[i]));
    form->addRow(tr("Preset %1 (px)").arg(int(i)+1),fields[i]);
  }

  auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,dialog);
  form->addRow(buttons);
  auto *ok=buttons->button(QDialogButtonBox::Ok);
  const auto updateOk=[fields,ok]{
    ok->setEnabled(std::all_of(fields.begin(),fields.end(),
                               [](QLineEdit *field){return field->hasAcceptableInput();}));
  };
  for(auto *field:fields)
    connect(field,&QLineEdit::textChanged,dialog,updateOk);
  updateOk();
  connect(buttons,&QDialogButtonBox::accepted,dialog,&QDialog::accept);
  connect(buttons,&QDialogButtonBox::rejected,dialog,&QDialog::reject);
  connect(dialog,&QDialog::accepted,this,[this,fields]{
    for(std::size_t i=0;i<fields.size();i++)
      periodPresets[i]=fields[i]->text().toDouble();
    auto *table=ui->baselines;
    for(int row=0;row<table->rowCount();row++)
      populatePeriodPresets(static_cast<QComboBox *>(table->cellWidget(row,FringePeriod)),
                            periodPresets);
  });
  fields.front()->selectAll();
  dialog->open();
}

void DataProcessorBaselinesPanel::addBaseline(){
  auto *table=ui->baselines;
  int number=table->rowCount()+1;
  QString name=tr("Baseline %1").arg(number);
  while(!table->findItems(name,Qt::MatchExactly).isEmpty())
    name=tr("Baseline %1").arg(++number);

  {
    const QSignalBlocker block(table);
    const auto& all=channelPresets.front();
    appendBaseline({name.toStdString(),3.34,static_cast<unsigned int>(all.first),
                    static_cast<unsigned int>(all.last-all.first+1),1});
    table->selectionModel()->clear();
    table->scrollToItem(table->item(table->rowCount()-1,Name));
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
