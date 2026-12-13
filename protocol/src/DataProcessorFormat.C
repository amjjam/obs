#include "../include/DataProcessorFormat.H"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <string_view>
#include <type_traits>

namespace{

std::string_view enumName(PhasorsCommand::CommandType value){
  using Type=PhasorsCommand::CommandType;
  switch(value){
  case Type::Start: return "Start";
  case Type::Stop: return "Stop";
  }
  return "Unknown";
}

std::string_view enumName(BiasCommand::CommandType value){
  using Type=BiasCommand::CommandType;
  switch(value){
  case Type::Start: return "Start";
  case Type::Cancel: return "Cancel";
  }
  return "Unknown";
}

std::string_view enumName(FileCommand::SaveType value){
  using Type=FileCommand::SaveType;
  switch(value){
  case Type::Counts: return "Counts";
  case Type::Frames: return "Frames";
  case Type::Stop: return "Stop";
  }
  return "Unknown";
}

std::string_view enumName(decltype(FileStatus::Error) value){
  switch(value){
  case FileStatus::Error: return "Error";
  case FileStatus::Writing: return "Writing";
  case FileStatus::Completed: return "Completed";
  }
  return "Unknown";
}

std::string_view enumName(StateType value){
  using Type=StateType;
  switch(value){
  case Type::Stop: return "Stop";
  case Type::Phasors: return "Phasors";
  case Type::Bias: return "Bias";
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

std::string valueText(const amjTime& t){
  return std::format("{:04}-{:02}-{:02}T{:02}:{:02}:{:02}.{:09}Z",
                     t.yr(),t.mo(),t.dy(),t.hr(),t.mn(),t.se(),t.ns());
}

template<typename T>
bool sameValue(const T& value,const T& older){
  return value==older;
}

bool sameValue(const amjTime& value,const amjTime& older){
  const auto& t=value.toTimespec();
  const auto& old=older.toTimespec();
  return t.tv_sec==old.tv_sec&&t.tv_nsec==old.tv_nsec;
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
    else if(!sameValue(value,*older))
      append(std::format("{}={} -> {}",name,valueText(*older),valueText(value)));
  }

  template<typename T>
  void addOptional(std::string_view name,const T* value,const T* older,bool comparing){
    if(value&&(!comparing||older))
      add(name,*value,older);
    else if(value)
      append(std::format("{}=N/A -> {}",name,valueText(*value)));
    else if(older)
      append(std::format("{}={} -> N/A",name,valueText(*older)));
  }
};

std::string describe(const PhasorsCommand& packet,const PhasorsCommand* older){
  Fields fields;
  fields.add("cmd",packet.cmd,older?&older->cmd:nullptr);
  return fields.text;
}

std::string describe(const BaselineConfig& config,const BaselineConfig* older){
  Fields fields;
  fields.add("name",config.name,older?&older->name:nullptr);
  fields.add("fringePeriod",config.fringePeriod,older?&older->fringePeriod:nullptr);
  fields.add("firstChannel",config.firstChannel,older?&older->firstChannel:nullptr);
  fields.add("channelCount",config.channelCount,older?&older->channelCount:nullptr);
  fields.add("channelSum",config.channelSum,older?&older->channelSum:nullptr);
  return fields.text;
}

void addBaselineChanges(Fields& fields,const std::vector<BaselineConfig>& baselines,
                        const std::vector<BaselineConfig>& older){
  const auto count=baselines.size();
  const auto oldCount=older.size();
  fields.add("baselines.size",count,&oldCount);
  for(std::size_t i=0;i<std::min(count,oldCount);i++){
    const auto changes=describe(baselines[i],&older[i]);
    if(!changes.empty())
      fields.append(std::format("baselines[{}]{{{}}}",i,changes));
  }
  for(std::size_t i=count;i<oldCount;i++)
    fields.append(std::format("baselines[{}] removed {{{}}}",i,describe(older[i],nullptr)));
  for(std::size_t i=oldCount;i<count;i++)
    fields.append(std::format("baselines[{}] added {{{}}}",i,describe(baselines[i],nullptr)));
}

std::string describe(const BiasCommand& packet,const BiasCommand* older){
  Fields fields;
  fields.add("cmd",packet.cmd,older?&older->cmd:nullptr);
  fields.add("nBias",packet.nBias,older?&older->nBias:nullptr);
  return fields.text;
}

std::string describe(const BiasStatus& packet,const BiasStatus* older){
  Fields fields;
  const bool oldHasBias=older&&older->hasbias;
  const bool oldRecording=older&&older->recording;
  fields.add("hasbias",packet.hasbias,older?&older->hasbias:nullptr);
  fields.addOptional("nframes",packet.hasbias?&packet.nframes:nullptr,
                     oldHasBias?&older->nframes:nullptr,older!=nullptr);
  fields.addOptional("biastime",packet.hasbias?&packet.biastime:nullptr,
                     oldHasBias?&older->biastime:nullptr,older!=nullptr);
  fields.add("recording",packet.recording,older?&older->recording:nullptr);
  fields.addOptional("recordingtime",packet.recording?&packet.recordingtime:nullptr,
                     oldRecording?&older->recordingtime:nullptr,older!=nullptr);
  fields.addOptional("nrecorded",packet.recording?&packet.nrecorded:nullptr,
                     oldRecording?&older->nrecorded:nullptr,older!=nullptr);
  return fields.text;
}

std::string describe(const FileCommand& packet,const FileCommand* older){
  Fields fields;
  fields.add("saveType",packet.saveType,older?&older->saveType:nullptr);
  fields.add("nFrames",packet.nFrames,older?&older->nFrames:nullptr);
  fields.add("filename",packet.filename,older?&older->filename:nullptr);
  return fields.text;
}

std::string describe(const FileStatus& packet,const FileStatus* older){
  Fields fields;
  using StatusType=decltype(FileStatus::Error);
  const auto status=static_cast<StatusType>(packet.status);
  const auto oldStatus=older?static_cast<StatusType>(older->status):status;
  fields.add("status",status,older?&oldStatus:nullptr);
  fields.add("nFrames",packet.nFrames,older?&older->nFrames:nullptr);
  return fields.text;
}

std::string describe(const DataProcessorStatus& packet,const DataProcessorStatus* older){
  Fields fields;
  fields.add("t",packet.t,older?&older->t:nullptr);
  fields.add("state",packet.state,older?&older->state:nullptr);
  fields.add("fpsr",packet.fpsr,older?&older->fpsr:nullptr);
  fields.add("fpst",packet.fpst,older?&older->fpst:nullptr);
  return fields.text;
}

template<typename Packet>
std::string describeChanges(const Packet& packet,const Packet& older){
  auto text=describe(packet,&older);
  if(text.empty())
    text="unchanged";
  return text;
}

}

namespace DataProcessorFormat{

std::string format(const PhasorsCommand& packet,int){
  return describe(packet,nullptr);
}

std::string format(const PhasorsCommand& packet,const PhasorsCommand& older,int){
  return describeChanges(packet,older);
}

std::string format(const BaselineConfig& config,int){
  return describe(config,nullptr);
}

std::string format(const BaselineConfig& config,const BaselineConfig& older,int){
  return describeChanges(config,older);
}

std::string format(const std::vector<BaselineConfig>& baselines,int level){
  const auto count=baselines.size();
  auto text=std::format("{} baseline{}",count,count==1?"":"s");
  if(level>0){
    text+=" [";
    const char* separator="";
    for(const auto& config:baselines){
      std::format_to(std::back_inserter(text),"{}{{{}}}",separator,format(config,level));
      separator=", ";
    }
    text+=']';
  }
  return text;
}

std::string format(const std::vector<BaselineConfig>& baselines,
                   const std::vector<BaselineConfig>& older,int){
  Fields fields;
  addBaselineChanges(fields,baselines,older);
  if(fields.text.empty())
    return "unchanged";
  return fields.text;
}

std::string format(const BaselinesConfig& config,int level){
  return std::format("version={}, {}",config.version,format(config.baselines,level));
}

std::string format(const BaselinesConfig& config,const BaselinesConfig& older,int){
  Fields fields;
  fields.add("version",config.version,&older.version);
  addBaselineChanges(fields,config.baselines,older.baselines);
  if(fields.text.empty())
    return "unchanged";
  return fields.text;
}

std::string format(const BiasCommand& packet,int){
  return describe(packet,nullptr);
}

std::string format(const BiasCommand& packet,const BiasCommand& older,int){
  return describeChanges(packet,older);
}

std::string format(const BiasStatusRequest&,int){
  return "BiasStatusRequest";
}

std::string format(const BiasStatusRequest&,const BiasStatusRequest&,int){
  return "unchanged";
}

std::string format(const BiasStatus& packet,int){
  return describe(packet,nullptr);
}

std::string format(const BiasStatus& packet,const BiasStatus& older,int){
  return describeChanges(packet,older);
}

std::string format(const FileCommand& packet,int){
  return describe(packet,nullptr);
}

std::string format(const FileCommand& packet,const FileCommand& older,int){
  return describeChanges(packet,older);
}

std::string format(const FileStatus& packet,int){
  return describe(packet,nullptr);
}

std::string format(const FileStatus& packet,const FileStatus& older,int){
  return describeChanges(packet,older);
}

std::string format(const FileStatusRequest&,int){
  return "FileStatusRequest";
}

std::string format(const FileStatusRequest&,const FileStatusRequest&,int){
  return "unchanged";
}

std::string format(const DataProcessorStatus& packet,int){
  return describe(packet,nullptr);
}

std::string format(const DataProcessorStatus& packet,const DataProcessorStatus& older,int){
  return describeChanges(packet,older);
}

}
