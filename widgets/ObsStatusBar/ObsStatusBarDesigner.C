#include "ObsStatusBar.H"

#include <QDesignerContainerExtension>
#include <QDesignerFormEditorInterface>
#include <QExtensionFactory>
#include <QExtensionManager>
#include <QtUiPlugin/customwidget.h>

class StatusBarContainerExtension : public QObject, public QDesignerContainerExtension{
  Q_OBJECT
  Q_INTERFACES(QDesignerContainerExtension)

public:
  StatusBarContainerExtension(ObsStatusBar *bar,QObject *parent)
    :QObject(parent),bar(bar){}

  int count() const override{return bar->contents()?1:0;}
  int currentIndex() const override{return count()?0:-1;}
  void setCurrentIndex(int) override{}
  QWidget *widget(int index) const override{return index==0?bar->contents():nullptr;}
  bool canAddWidget() const override{return false;}
  bool canRemove(int) const override{return false;}
  void addWidget(QWidget *widget) override{bar->setContents(widget);}
  void insertWidget(int,QWidget *widget) override{addWidget(widget);}
  void remove(int index) override{
    // Designer retains the removed widget for undo.
    if(index==0)
      bar->takeContents();
  }

private:
  ObsStatusBar *bar;
};

class StatusBarExtensionFactory : public QExtensionFactory{
public:
  using QExtensionFactory::QExtensionFactory;

protected:
  QObject *createExtension(QObject *object,const QString &id,QObject *parent) const override{
    if(id==Q_TYPEID(QDesignerContainerExtension))
      if(auto *bar=qobject_cast<ObsStatusBar *>(object))
        return new StatusBarContainerExtension(bar,parent);
    return nullptr;
  }
};

class ObsStatusBarDesigner : public QObject, public QDesignerCustomWidgetInterface{
  Q_OBJECT
  Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QDesignerCustomWidgetInterface")
  Q_INTERFACES(QDesignerCustomWidgetInterface)

public:
  QString name() const override{return QStringLiteral("ObsStatusBar");}
  QString group() const override{return QStringLiteral("obs");}
  QString toolTip() const override{return QStringLiteral("Two-row obs status bar");}
  QString whatsThis() const override{return toolTip();}
  QString includeFile() const override{return QStringLiteral("ObsStatusBar.H");}
  QIcon icon() const override{return {};}
  bool isContainer() const override{return true;}
  QWidget *createWidget(QWidget *parent) override{return new ObsStatusBar(parent);}
  bool isInitialized() const override{return initialized;}

  void initialize(QDesignerFormEditorInterface *editor) override{
    if(initialized)
      return;
    auto *manager=editor->extensionManager();
    manager->registerExtensions(new StatusBarExtensionFactory(manager),
                                Q_TYPEID(QDesignerContainerExtension));
    initialized=true;
  }

  QString domXml() const override{
    return QString::fromLatin1(R"xml(
<ui language="c++">
 <widget class="ObsStatusBar" name="obsStatusBar">
  <property name="geometry">
   <rect><x>0</x><y>0</y><width>420</width><height>48</height></rect>
  </property>
  <widget class="QWidget" name="statusContents">
   <layout class="QHBoxLayout" name="statusLayout">
    <property name="leftMargin"><number>0</number></property>
    <property name="topMargin"><number>0</number></property>
    <property name="rightMargin"><number>0</number></property>
    <property name="bottomMargin"><number>0</number></property>
    <item>
     <spacer name="statusSpacer">
      <property name="orientation"><enum>Qt::Horizontal</enum></property>
      <property name="sizeHint" stdset="0">
       <size><width>1</width><height>1</height></size>
      </property>
     </spacer>
    </item>
   </layout>
  </widget>
 </widget>
 <customwidgets>
  <customwidget>
   <class>ObsStatusBar</class>
   <extends>QStatusBar</extends>
   <header>ObsStatusBar.H</header>
   <addpagemethod>setContents</addpagemethod>
   <container>1</container>
  </customwidget>
 </customwidgets>
</ui>
)xml");
  }

private:
  bool initialized=false;
};

#include "ObsStatusBarDesigner.moc"
