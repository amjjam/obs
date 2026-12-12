#ifndef BASELINESPANEL_H
#define BASELINESPANEL_H

//#include "BaselinesConfig.H"
#include "../../protocol/include/DataProcessorProtocol.H"

#include <QWidget>
#include <array>
#include <memory>

namespace Ui{
  class BaselinesPanel;
}

class BaselinesPanel:public QWidget{
  Q_OBJECT

public:
  explicit BaselinesPanel(QWidget *parent=nullptr);
  ~BaselinesPanel() override;

  BaselinesConfig config() const;
  // Returns false for an invalid row and leaves the current configuration intact.
  bool setConfig(const BaselinesConfig& config);
  int32_t get_version() const {return version;}
  
signals:
  void configEdited();

private:
  void appendBaseline(const BaselineConfig& baseline);
  void addBaseline();
  void removeBaseline();
  void editPeriodPresets();
  void notifyConfigEdited();

  std::unique_ptr<Ui::BaselinesPanel> ui;
  std::array<double,3> periodPresets{3.34,5.01,10.02};
  int32_t version=0;
};

#endif
