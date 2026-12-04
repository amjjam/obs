#ifndef DATAPROCESSORBASELINESPANEL_H
#define DATAPROCESSORBASELINESPANEL_H

#include "DataProcessorBaselineConfig.H"

#include <QWidget>
#include <memory>
#include <vector>

namespace Ui{
  class DataProcessorBaselinesPanel;
}

class DataProcessorBaselinesPanel:public QWidget{
  Q_OBJECT

public:
  explicit DataProcessorBaselinesPanel(QWidget *parent=nullptr);
  ~DataProcessorBaselinesPanel() override;

  std::vector<DataProcessorBaselineConfig> config() const;
  // Returns false for an invalid row and leaves the current configuration intact.
  bool setConfig(const std::vector<DataProcessorBaselineConfig>& baselines);

signals:
  void configEdited();

private:
  void appendBaseline(const DataProcessorBaselineConfig& baseline);
  void addBaseline();
  void removeBaseline();

  std::unique_ptr<Ui::DataProcessorBaselinesPanel> ui;
};

#endif
