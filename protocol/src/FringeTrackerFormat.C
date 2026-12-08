#include "../include/FringeTrackerFormat.H"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <string_view>
#include <type_traits>
#include <vector>

namespace{

std::string_view enumName(FringeTrackerCommand::CommandType value){
  using Type=FringeTrackerCommand::CommandType;
  switch(value){
  case Type::Start: return "Start";
  case Type::Stop: return "Stop";
  }
  return "Unknown";
}

std::string_view enumName(PhasorsAverageConfig::AverageType value){
  using Type=PhasorsAverageConfig::AverageType;
  switch(value){
  case Type::None: return "None";
  case Type::Boxcar: return "Boxcar";
  case Type::LeakyBox: return "LeakyBox";
  }
  return "Unknown";
}

std::string_view enumName(CalcPowerSpectrumConfig::CalcType value){
  using Type=CalcPowerSpectrumConfig::CalcType;
  switch(value){
  case Type::FFT: return "FFT";
  case Type::DFT: return "DFT";
  }
  return "Unknown";
}

std::string_view enumName(PowerSpectrumAverageConfig::AverageType value){
  using Type=PowerSpectrumAverageConfig::AverageType;
  switch(value){
  case Type::Boxcar: return "Boxcar";
  case Type::LeakyBox: return "LeakyBox";
  }
  return "Unknown";
}

std::string_view enumName(PowerSpectrumSmoothingConfig::SmoothingType value){
  using Type=PowerSpectrumSmoothingConfig::SmoothingType;
  switch(value){
  case Type::None: return "None";
  case Type::Boxcar: return "Boxcar";
  case Type::Gaussian: return "Gaussian";
  }
  return "Unknown";
}

std::string_view enumName(DelayFilterConfig::FilterType value){
  using Type=DelayFilterConfig::FilterType;
  switch(value){
  case Type::None: return "None";
  case Type::Boxcar: return "Boxcar";
  case Type::LeakyBox: return "LeakyBox";
  case Type::Median: return "Median";
  }
  return "Unknown";
}

template<typename T>
std::string valueText(const T& value){
  if constexpr(std::is_enum_v<T>)
    return std::format("{} ({})",enumName(value),static_cast<int>(value));
  else if constexpr(std::is_same_v<T,std::string>)
    return std::format("\"{}\"",value);
  else
    return std::format("{}",value);
}

struct Fields{
  std::string text;

  void append(const std::string& field){
    if(!text.empty())
      text+=", ";
    text+=field;
  }

  template<typename T>
  void add(std::string_view name,const T& value,const T* older){
    if(!older)
      append(std::format("{}={}",name,valueText(value)));
    else if(*older!=value)
      append(std::format("{}={} -> {}",name,valueText(*older),valueText(value)));
  }

  void group(std::string_view name,const std::string& fields){
    if(!fields.empty())
      append(std::format("{}{{{}}}",name,fields));
  }
};

template<typename T>
std::string listText(const std::vector<T>& values){
  std::string text=" [";
  const char* separator="";
  for(const auto& value:values){
    std::format_to(std::back_inserter(text),"{}{}",separator,value);
    separator=", ";
  }
  text+=']';
  return text;
}

template<typename T>
void addList(Fields& fields,std::string_view name,const std::vector<T>& values,
             const std::vector<T>* older,int level){
  const auto count=values.size();
  if(!older){
    auto text=std::format("{}.size={}",name,count);
    if(level>0)
      text+=listText(values);
    fields.append(text);
    return;
  }

  const auto oldCount=older->size();
  fields.add(std::format("{}.size",name),count,&oldCount);
  for(std::size_t i=0;i<std::min(count,oldCount);i++)
    if((*older)[i]!=values[i])
      fields.add(std::format("{}[{}]",name,i),values[i],&(*older)[i]);
  for(std::size_t i=count;i<oldCount;i++)
    fields.append(std::format("{}[{}] removed {}",name,i,valueText((*older)[i])));
  for(std::size_t i=oldCount;i<count;i++)
    fields.append(std::format("{}[{}] added {}",name,i,valueText(values[i])));
}

std::string describe(const FringeTrackerCommand& config,const FringeTrackerCommand* older,int){
  Fields fields;
  using CommandType=FringeTrackerCommand::CommandType;
  const auto cmd=static_cast<CommandType>(config.cmd);
  const auto oldCmd=older?static_cast<CommandType>(older->cmd):cmd;
  fields.add("cmd",cmd,older?&oldCmd:nullptr);
  return fields.text;
}

std::string describe(const PhasorsAverageConfig& config,const PhasorsAverageConfig* older,int){
  Fields fields;
  fields.add("avgType",config.avgType,older?&older->avgType:nullptr);
  fields.add("tavg",config.tavg,older?&older->tavg:nullptr);
  fields.add("stride",config.stride,older?&older->stride:nullptr);
  return fields.text;
}

std::string describe(const CalcPowerSpectrumConfig& config,const CalcPowerSpectrumConfig* older,int){
  Fields fields;
  fields.add("calcType",config.calcType,older?&older->calcType:nullptr);
  fields.add("dftMin",config.dftMin,older?&older->dftMin:nullptr);
  fields.add("dftMax",config.dftMax,older?&older->dftMax:nullptr);
  fields.add("dftStep",config.dftStep,older?&older->dftStep:nullptr);
  fields.add("nOver",config.nOver,older?&older->nOver:nullptr);
  return fields.text;
}

std::string describe(const PowerSpectrumAverageConfig& config,const PowerSpectrumAverageConfig* older,int){
  Fields fields;
  fields.add("avgType",config.avgType,older?&older->avgType:nullptr);
  fields.add("tavg",config.tavg,older?&older->tavg:nullptr);
  return fields.text;
}

std::string describe(const PowerSpectrumSmoothingConfig& config,const PowerSpectrumSmoothingConfig* older,int){
  Fields fields;
  fields.add("smoothType",config.smoothType,older?&older->smoothType:nullptr);
  fields.add("width",config.width,older?&older->width:nullptr);
  return fields.text;
}

std::string describe(const AnalyzePowerSpectrumConfig& config,const AnalyzePowerSpectrumConfig* older,int){
  Fields fields;
  fields.add("width",config.width,older?&older->width:nullptr);
  return fields.text;
}

std::string describe(const DelayFilterConfig& config,const DelayFilterConfig* older,int){
  Fields fields;
  fields.add("filteringType",config.filteringType,older?&older->filteringType:nullptr);
  fields.add("tfilter",config.tfilter,older?&older->tfilter:nullptr);
  fields.add("stride",config.stride,older?&older->stride:nullptr);
  return fields.text;
}

std::string describe(const DelayMachineConfig& config,const DelayMachineConfig* older,int level){
  Fields fields;
  fields.group("cp",describe(config.cp,older?&older->cp:nullptr,level));
  fields.group("pa",describe(config.pa,older?&older->pa:nullptr,level));
  fields.group("ps",describe(config.ps,older?&older->ps:nullptr,level));
  fields.group("ap",describe(config.ap,older?&older->ap:nullptr,level));
  fields.group("df",describe(config.df,older?&older->df:nullptr,level));
  fields.add("version",config.version,older?&older->version:nullptr);
  fields.add("stride",config.stride,older?&older->stride:nullptr);
  return fields.text;
}

std::string describe(const BaselineNameConfig& config,const BaselineNameConfig* older,int level){
  if(!older){
    auto text=std::format("version={}, {} baselines",config.version,config.names.size());
    if(level>0)
      text+=listText(config.names);
    return text;
  }

  Fields fields;
  fields.add("version",config.version,older?&older->version:nullptr);
  addList(fields,"names",config.names,&older->names,level);
  return fields.text;
}

std::string describe(const StateMachinesConfig::BaselineConfig& config,const StateMachinesConfig::BaselineConfig* older,int){
  Fields fields;
  fields.add("SNRFound",config.SNRFound,older?&older->SNRFound:nullptr);
  fields.add("SNRLost",config.SNRLost,older?&older->SNRLost:nullptr);
  fields.add("TFound",config.TFound,older?&older->TFound:nullptr);
  fields.add("TLost",config.TLost,older?&older->TLost:nullptr);
  fields.add("track",config.track,older?&older->track:nullptr);
  return fields.text;
}

std::string describe(const StateMachinesConfig::SearchConfig& config,const StateMachinesConfig::SearchConfig* older,int){
  Fields fields;
  fields.add("hold",config.hold,older?&older->hold:nullptr);
  fields.add("Amin",config.Amin,older?&older->Amin:nullptr);
  fields.add("Amax",config.Amax,older?&older->Amax:nullptr);
  fields.add("step",config.step,older?&older->step:nullptr);
  fields.add("factor",config.factor,older?&older->factor:nullptr);
  return fields.text;
}

std::string describe(const StateMachinesConfig& config,const StateMachinesConfig* older,int level){
  Fields fields;
  fields.add("version",config.version,older?&older->version:nullptr);
  const auto count=config.bc.size();
  const auto oldCount=older?older->bc.size():0;
  fields.add("bc.size",count,older?&oldCount:nullptr);
  const auto entries=(older||level>0)?std::max(count,oldCount):0;
  for(std::size_t i=0;i<entries;i++){
    auto label=std::format("bc[{}]",i);
    if(i>=count)
      fields.append(std::format("{} removed {{{}}}",label,describe(older->bc[i],nullptr,level)));
    else if(older&&i>=oldCount)
      fields.append(std::format("{} added {{{}}}",label,describe(config.bc[i],nullptr,level)));
    else
      fields.group(label,describe(config.bc[i],older?&older->bc[i]:nullptr,level));
  }
  fields.group("sc",describe(config.sc,older?&older->sc:nullptr,level));
  fields.add("stride",config.stride,older?&older->stride:nullptr);
  return fields.text;
}

std::string describe(const Baseline2DelaylineLinearConfig& config,
                     const Baseline2DelaylineLinearConfig* older,int level){
  Fields fields;
  fields.add("version",config.version,older?&older->version:nullptr);
  addList(fields,"index",config.index,older?&older->index:nullptr,level);
  return fields.text;
}

std::string describe(const OutputConfig& config,const OutputConfig* older,int){
  Fields fields;
  fields.add("Max",config.Max,older?&older->Max:nullptr);
  fields.add("Gain",config.Gain,older?&older->Gain:nullptr);
  fields.add("stride",config.stride,older?&older->stride:nullptr);
  return fields.text;
}

template<typename Config>
std::string describeChanges(const Config& config,const Config& older,int level){
  auto text=describe(config,&older,level);
  if(text.empty())
    text="unchanged";
  return text;
}

}

namespace FringeTrackerFormat{

std::string format(const FringeTrackerCommand& config,int level){
  return describe(config,static_cast<const FringeTrackerCommand*>(nullptr),level);
}

std::string format(const FringeTrackerCommand& config,const FringeTrackerCommand& older,int level){
  return describeChanges(config,older,level);
}

std::string format(const PhasorsAverageConfig& config,int level){
  return describe(config,static_cast<const PhasorsAverageConfig*>(nullptr),level);
}

std::string format(const PhasorsAverageConfig& config,const PhasorsAverageConfig& older,int level){
  return describeChanges(config,older,level);
}

std::string format(const CalcPowerSpectrumConfig& config,int level){
  return describe(config,static_cast<const CalcPowerSpectrumConfig*>(nullptr),level);
}

std::string format(const CalcPowerSpectrumConfig& config,const CalcPowerSpectrumConfig& older,int level){
  return describeChanges(config,older,level);
}

std::string format(const PowerSpectrumAverageConfig& config,int level){
  return describe(config,static_cast<const PowerSpectrumAverageConfig*>(nullptr),level);
}

std::string format(const PowerSpectrumAverageConfig& config,const PowerSpectrumAverageConfig& older,int level){
  return describeChanges(config,older,level);
}

std::string format(const PowerSpectrumSmoothingConfig& config,int level){
  return describe(config,static_cast<const PowerSpectrumSmoothingConfig*>(nullptr),level);
}

std::string format(const PowerSpectrumSmoothingConfig& config,const PowerSpectrumSmoothingConfig& older,int level){
  return describeChanges(config,older,level);
}

std::string format(const AnalyzePowerSpectrumConfig& config,int level){
  return describe(config,static_cast<const AnalyzePowerSpectrumConfig*>(nullptr),level);
}

std::string format(const AnalyzePowerSpectrumConfig& config,const AnalyzePowerSpectrumConfig& older,int level){
  return describeChanges(config,older,level);
}

std::string format(const DelayFilterConfig& config,int level){
  return describe(config,static_cast<const DelayFilterConfig*>(nullptr),level);
}

std::string format(const DelayFilterConfig& config,const DelayFilterConfig& older,int level){
  return describeChanges(config,older,level);
}

std::string format(const DelayMachineConfig& config,int level){
  return describe(config,static_cast<const DelayMachineConfig*>(nullptr),level);
}

std::string format(const DelayMachineConfig& config,const DelayMachineConfig& older,int level){
  return describeChanges(config,older,level);
}

std::string format(const BaselineNameConfig& config,int level){
  return describe(config,static_cast<const BaselineNameConfig*>(nullptr),level);
}

std::string format(const BaselineNameConfig& config,const BaselineNameConfig& older,int level){
  return describeChanges(config,older,level);
}

std::string format(const StateMachinesConfig::BaselineConfig& config,int level){
  return describe(config,static_cast<const StateMachinesConfig::BaselineConfig*>(nullptr),level);
}

std::string format(const StateMachinesConfig::BaselineConfig& config,const StateMachinesConfig::BaselineConfig& older,int level){
  return describeChanges(config,older,level);
}

std::string format(const StateMachinesConfig::SearchConfig& config,int level){
  return describe(config,static_cast<const StateMachinesConfig::SearchConfig*>(nullptr),level);
}

std::string format(const StateMachinesConfig::SearchConfig& config,const StateMachinesConfig::SearchConfig& older,int level){
  return describeChanges(config,older,level);
}

std::string format(const StateMachinesConfig& config,int level){
  return describe(config,static_cast<const StateMachinesConfig*>(nullptr),level);
}

std::string format(const StateMachinesConfig& config,const StateMachinesConfig& older,int level){
  return describeChanges(config,older,level);
}

std::string format(const Baseline2DelaylineLinearConfig& config,int level){
  return describe(config,static_cast<const Baseline2DelaylineLinearConfig*>(nullptr),level);
}

std::string format(const Baseline2DelaylineLinearConfig& config,const Baseline2DelaylineLinearConfig& older,int level){
  return describeChanges(config,older,level);
}

std::string format(const OutputConfig& config,int level){
  return describe(config,static_cast<const OutputConfig*>(nullptr),level);
}

std::string format(const OutputConfig& config,const OutputConfig& older,int level){
  return describeChanges(config,older,level);
}

}
