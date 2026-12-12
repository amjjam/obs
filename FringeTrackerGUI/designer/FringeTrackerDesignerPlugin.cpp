#include <QtUiPlugin/customwidget.h>
#include <QIcon>
#include <QList>
#include <QObject>
#include <QString>

#include "FringeTrackerPanels.H"

class FringeTrackerDesignerWidget:public QObject,public QDesignerCustomWidgetInterface{
  Q_OBJECT
  Q_INTERFACES(QDesignerCustomWidgetInterface)

public:
  using Factory=QWidget*(*)(QWidget*);

  FringeTrackerDesignerWidget(const char *className,const char *objectName,Factory factory,QObject *parent):
    QObject(parent),className(QString::fromLatin1(className)),
    defaultObjectName(QString::fromLatin1(objectName)),factory(factory){}

  QString name() const override {return className;}
  QString group() const override {return QStringLiteral("Fringe Tracker");}
  QString includeFile() const override {return QStringLiteral("FringeTrackerPanels.H");}
  QString toolTip() const override {return {};}
  QString whatsThis() const override {return {};}
  QIcon icon() const override {return {};}
  bool isContainer() const override {return false;}
  bool isInitialized() const override {return true;}
  QWidget *createWidget(QWidget *parent) override {return factory(parent);}

  QString domXml() const override{
    return QStringLiteral("<ui language=\"c++\"><widget class=\"%1\" name=\"%2\"/></ui>")
      .arg(className,defaultObjectName);
  }

private:
  QString className;
  QString defaultObjectName;
  Factory factory;
};

namespace {
template<typename Panel>
QDesignerCustomWidgetInterface *registerPanel(const char *className,const char *objectName,
                                               QObject *parent){
  return new FringeTrackerDesignerWidget(className,objectName,[](QWidget *widgetParent)->QWidget*{
    return new Panel(widgetParent);
  },parent);
}
}

class FringeTrackerDesignerPlugin:public QObject,public QDesignerCustomWidgetCollectionInterface{
  Q_OBJECT
  Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QDesignerCustomWidgetCollectionInterface")
  Q_INTERFACES(QDesignerCustomWidgetCollectionInterface)

public:
  explicit FringeTrackerDesignerPlugin(QObject *parent=nullptr):QObject(parent),
    panels{
      registerPanel<FringeTrackerCommandPanel>("FringeTrackerCommandPanel","fringeTrackerCommandPanel",this),
      registerPanel<PhasorsAveragePanel>("PhasorsAveragePanel","phasorsAveragePanel",this),
      registerPanel<CalcPowerSpectrumPanel>("CalcPowerSpectrumPanel","calcPowerSpectrumPanel",this),
      registerPanel<PowerSpectrumAveragePanel>("PowerSpectrumAveragePanel","powerSpectrumAveragePanel",this),
      registerPanel<PowerSpectrumSmoothPanel>("PowerSpectrumSmoothPanel","powerSpectrumSmoothPanel",this),
      registerPanel<AnalyzePowerSpectrumPanel>("AnalyzePowerSpectrumPanel","analyzePowerSpectrumPanel",this),
      registerPanel<DelayFilterPanel>("DelayFilterPanel","delayFilterPanel",this),
      registerPanel<StateMachinesPanel>("StateMachinesPanel","stateMachinesPanel",this),
      registerPanel<SnrSlidersPanel>("SnrSlidersPanel","snrSlidersPanel",this),
      registerPanel<OutputPanel>("OutputPanel","outputPanel",this)
    }{}

  QList<QDesignerCustomWidgetInterface*> customWidgets() const override {return panels;}

private:
  QList<QDesignerCustomWidgetInterface*> panels;
};

#include "FringeTrackerDesignerPlugin.moc"
