#ifndef FRINGETRACKERPANELS_H
#define FRINGETRACKERPANELS_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <QStringList>
#include <QWidget>

#include "FringeTrackerProtocol.H"

QT_BEGIN_NAMESPACE
namespace Ui {
class FringeTrackerCommandPanel;
class PhasorsAveragePanel;
class CalcPowerSpectrumPanel;
class PowerSpectrumAveragePanel;
class PowerSpectrumSmoothPanel;
class AnalyzePowerSpectrumPanel;
class DelayFilterPanel;
class StateMachinesPanel;
class SnrSlidersPanel;
class OutputPanel;
}
class QButtonGroup;
QT_END_NAMESPACE

namespace FringeTrackerWidgets {
#ifdef FRINGETRACKER_SMOOTH_CONFIG
using SmoothingConfig=FRINGETRACKER_SMOOTH_CONFIG;
#else
using SmoothingConfig=PowerSpectrumSmoothingConfig;
#endif
}

class FringeTrackerCommandPanel:public QWidget{
  Q_OBJECT

public:
  explicit FringeTrackerCommandPanel(QWidget *parent=nullptr);
  ~FringeTrackerCommandPanel() override;
  FringeTrackerCommand config() const;
  void setConfig(const FringeTrackerCommand& cfg);

signals:
  void configEdited();
  void commandRequested(FringeTrackerCommand::CommandType command);

private:
  void requestCommand(FringeTrackerCommand::CommandType command);

  std::unique_ptr<Ui::FringeTrackerCommandPanel> ui;
  FringeTrackerCommand loadedConfig{static_cast<uint8_t>(FringeTrackerCommand::CommandType::Stop)};
};

class PhasorsAveragePanel:public QWidget{
  Q_OBJECT

public:
  explicit PhasorsAveragePanel(QWidget *parent=nullptr);
  ~PhasorsAveragePanel() override;
  PhasorsAverageConfig config() const;
  void setConfig(const PhasorsAverageConfig& cfg);

signals:
  void configEdited();

private:
  std::unique_ptr<Ui::PhasorsAveragePanel> ui;
  PhasorsAverageConfig loadedConfig{};
};

class CalcPowerSpectrumPanel:public QWidget{
  Q_OBJECT

public:
  explicit CalcPowerSpectrumPanel(QWidget *parent=nullptr);
  ~CalcPowerSpectrumPanel() override;
  CalcPowerSpectrumConfig config() const;
  void setConfig(const CalcPowerSpectrumConfig& cfg);

signals:
  void configEdited();

private:
  void controlsEdited();

  std::unique_ptr<Ui::CalcPowerSpectrumPanel> ui;
  CalcPowerSpectrumConfig loadedConfig{};
};

class PowerSpectrumAveragePanel:public QWidget{
  Q_OBJECT

public:
  explicit PowerSpectrumAveragePanel(QWidget *parent=nullptr);
  ~PowerSpectrumAveragePanel() override;
  PowerSpectrumAverageConfig config() const;
  void setConfig(const PowerSpectrumAverageConfig& cfg);

signals:
  void configEdited();

private:
  std::unique_ptr<Ui::PowerSpectrumAveragePanel> ui;
  PowerSpectrumAverageConfig loadedConfig{};
};

class PowerSpectrumSmoothPanel:public QWidget{
  Q_OBJECT

public:
  explicit PowerSpectrumSmoothPanel(QWidget *parent=nullptr);
  ~PowerSpectrumSmoothPanel() override;
  FringeTrackerWidgets::SmoothingConfig config() const;
  void setConfig(const FringeTrackerWidgets::SmoothingConfig& cfg);

signals:
  void configEdited();

private:
  std::unique_ptr<Ui::PowerSpectrumSmoothPanel> ui;
  FringeTrackerWidgets::SmoothingConfig loadedConfig{};
};

class AnalyzePowerSpectrumPanel:public QWidget{
  Q_OBJECT

public:
  explicit AnalyzePowerSpectrumPanel(QWidget *parent=nullptr);
  ~AnalyzePowerSpectrumPanel() override;
  AnalyzePowerSpectrumConfig config() const;
  void setConfig(const AnalyzePowerSpectrumConfig& cfg);

signals:
  void configEdited();

private:
  std::unique_ptr<Ui::AnalyzePowerSpectrumPanel> ui;
  AnalyzePowerSpectrumConfig loadedConfig{};
};

class DelayFilterPanel:public QWidget{
  Q_OBJECT

public:
  explicit DelayFilterPanel(QWidget *parent=nullptr);
  ~DelayFilterPanel() override;
  DelayFilterConfig config() const;
  void setConfig(const DelayFilterConfig& cfg);

signals:
  void configEdited();

private:
  std::unique_ptr<Ui::DelayFilterPanel> ui;
  DelayFilterConfig loadedConfig{};
};

class StateMachinesPanel:public QWidget{
  Q_OBJECT

public:
  explicit StateMachinesPanel(QWidget *parent=nullptr);
  ~StateMachinesPanel() override;
  static constexpr StateMachinesConfig::BaselineConfig defaultBaseline{
    .SNRFound=10,.SNRLost=5,.TFound=3,.TLost=10,.track=1
  };
  StateMachinesConfig config() const;
  void setConfig(const StateMachinesConfig& cfg);
  void config(const BaselineNameConfig& cfg);

public slots:
  void setSelectedSnrFound(double value);
  void setSelectedSnrLost(double value);
  void setSnrMouseEditActive(bool active);
  void publishSelectedSnr();

signals:
  void configEdited();
  void selectedSnrChanged(const QString& name,bool editable,double found,double lost);

private:
  void refreshBaselines();
  void changeSnr(int row,int column,double value,bool fromSlider);

  std::unique_ptr<Ui::StateMachinesPanel> ui;
  QButtonGroup *baselineSelection;
  QStringList baselineNames;
  int32_t baselineVersion=-1;
  StateMachinesConfig loadedConfig{};
  bool snrMouseEditActive=false;
  bool snrMouseEditChanged=false;
};

class SnrSlidersPanel:public QWidget{
  Q_OBJECT

public:
  explicit SnrSlidersPanel(QWidget *parent=nullptr);
  ~SnrSlidersPanel() override;

public slots:
  void setSelectedBaseline(const QString& name,bool editable,double found,double lost);

signals:
  void snrFoundEdited(double value);
  void snrLostEdited(double value);
  void mouseEditActiveChanged(bool active);

protected:
  bool eventFilter(QObject *watched,QEvent *event) override;

private:
  void editSnrRange();
  void editSnr(bool found,int position);
  void resizeReadouts();
  void syncSliderPositions();

  std::unique_ptr<Ui::SnrSlidersPanel> ui;
  QString noBaselineText;
  double minimumSnr=1;
  double maximumSnr=100;
  double selectedFound=0;
  double selectedLost=0;
  QObject *activeMouseSlider=nullptr;
  Qt::MouseButton activeMouseButton=Qt::NoButton;
};

class OutputPanel:public QWidget{
  Q_OBJECT

public:
  explicit OutputPanel(QWidget *parent=nullptr);
  ~OutputPanel() override;
  OutputConfig config() const;
  void setConfig(const OutputConfig& cfg);

signals:
  void configEdited();

private:
  std::unique_ptr<Ui::OutputPanel> ui;
  OutputConfig loadedConfig{};
};

#endif
