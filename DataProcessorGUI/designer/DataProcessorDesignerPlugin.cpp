#include <QtUiPlugin/customwidget.h>
#include <QIcon>
#include <QObject>
#include <QSize>
#include <QString>

#include "BiasRecordingPanel.H"
#include "DataProcessorBaselinesPanel.H"
#include "FileRecordingPanel.H"
#include "PhasorsCommandPanel.H"

class DataProcessorWidgetPlugin:public QObject,public QDesignerCustomWidgetInterface{
  Q_OBJECT
  Q_INTERFACES(QDesignerCustomWidgetInterface)

public:
  DataProcessorWidgetPlugin(const QString& name,const QString& objectName,
                            const QString& description,QSize size,
                            QWidget *(*factory)(QWidget *),QObject *parent)
    :QObject(parent),className(name),widgetName(objectName),description(description),
     size(size),factory(factory){}

  QString name() const override {return className;}
  QString group() const override {return QStringLiteral("Data Processor");}
  QString includeFile() const override {return className+QStringLiteral(".H");}
  QString toolTip() const override {return description;}
  QString whatsThis() const override {return description;}
  QIcon icon() const override {return {};}
  bool isContainer() const override {return false;}
  bool isInitialized() const override {return true;}

  QWidget *createWidget(QWidget *parent) override {return factory(parent);}

  QString domXml() const override{
    return QStringLiteral("<ui language=\"c++\">"
                          "<widget class=\"%1\" name=\"%2\">"
                          "<property name=\"geometry\"><rect>"
                          "<x>0</x><y>0</y><width>%3</width><height>%4</height>"
                          "</rect></property></widget>"
                          "</ui>").arg(className,widgetName).arg(size.width()).arg(size.height());
  }

private:
  QString className;
  QString widgetName;
  QString description;
  QSize size;
  QWidget *(*factory)(QWidget *);
};

class DataProcessorDesignerPlugin:public QObject,public QDesignerCustomWidgetCollectionInterface{
  Q_OBJECT
  Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QDesignerCustomWidgetCollectionInterface")
  Q_INTERFACES(QDesignerCustomWidgetCollectionInterface)

public:
  DataProcessorDesignerPlugin(){
    widgets.append(new DataProcessorWidgetPlugin(
      QStringLiteral("DataProcessorBaselinesPanel"),QStringLiteral("dataProcessorBaselinesPanel"),
      tr("Select baselines for DataProcessor"),QSize(560,220),
      [](QWidget *parent)->QWidget* {return new DataProcessorBaselinesPanel(parent);},this));
    widgets.append(new DataProcessorWidgetPlugin(
      QStringLiteral("BiasRecordingPanel"),QStringLiteral("biasRecordingPanel"),
      tr("Record a bias frame and display its status"),QSize(360,110),
      [](QWidget *parent)->QWidget* {return new BiasRecordingPanel(parent);},this));
    widgets.append(new DataProcessorWidgetPlugin(
      QStringLiteral("PhasorsCommandPanel"),QStringLiteral("phasorsCommandPanel"),
      tr("Start or stop phasor processing"),QSize(320,32),
      [](QWidget *parent)->QWidget* {return new PhasorsCommandPanel(parent);},this));
    widgets.append(new DataProcessorWidgetPlugin(
      QStringLiteral("FileRecordingPanel"),QStringLiteral("fileRecordingPanel"),
      tr("Record counts or frames to a file and display progress"),QSize(400,140),
      [](QWidget *parent)->QWidget* {return new FileRecordingPanel(parent);},this));
  }

  QList<QDesignerCustomWidgetInterface*> customWidgets() const override {return widgets;}

private:
  QList<QDesignerCustomWidgetInterface*> widgets;
};

#include "DataProcessorDesignerPlugin.moc"
