#ifndef PHASORSFORMAT_H
#define PHASORSFORMAT_H

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <format>
#include <iterator>
#include <string>
#include <vector>

namespace amjInterferometry{
  template<typename T>
  class Phasors;
}

namespace FringeTrackerFormat{
  template<typename T>
  std::string format(std::int32_t pversion,
                     const std::vector<amjInterferometry::Phasors<T>>& phasors,
                     int level=0){
    auto text=std::format("version={}, {} baselines",pversion,phasors.size());
    if(level>0){
      text+=" [";
      const char* separator="";
      for(const auto& phasor:phasors){
        std::format_to(std::back_inserter(text),"{}{}",separator,phasor.name());
        separator=", ";
      }
      text+=']';
    }
    return text;
  }

  // Diffs always show changed names, including at level 0.
  template<typename T,typename U>
  std::string format(std::int32_t pversion,
                     const std::vector<amjInterferometry::Phasors<T>>& phasors,
                     std::int32_t oldVersion,
                     const std::vector<amjInterferometry::Phasors<U>>& oldPhasors,
                     int=0){
    std::string text;
    auto append=[&text](const std::string& field){
      if(!text.empty())
        text+=", ";
      text+=field;
    };

    if(oldVersion!=pversion)
      append(std::format("version={} -> {}",oldVersion,pversion));

    const auto count=phasors.size();
    const auto oldCount=oldPhasors.size();
    if(oldCount!=count)
      append(std::format("names.size={} -> {}",oldCount,count));
    for(std::size_t i=0;i<std::min(count,oldCount);i++){
      const auto& name=phasors[i].name();
      const auto& oldName=oldPhasors[i].name();
      if(oldName!=name)
        append(std::format("names[{}]=\"{}\" -> \"{}\"",i,oldName,name));
    }
    for(std::size_t i=count;i<oldCount;i++)
      append(std::format("names[{}] removed \"{}\"",i,oldPhasors[i].name()));
    for(std::size_t i=oldCount;i<count;i++)
      append(std::format("names[{}] added \"{}\"",i,phasors[i].name()));

    if(text.empty())
      return "unchanged";
    return text;
  }

  template<typename T>
  std::string formatBaselines(std::int32_t pversion,
                              const std::vector<amjInterferometry::Phasors<T>>& phasors,
                              int level=0){
    return FringeTrackerFormat::format(pversion,phasors,level);
  }

  template<typename T,typename U>
  std::string formatBaselines(std::int32_t pversion,
                              const std::vector<amjInterferometry::Phasors<T>>& phasors,
                              std::int32_t oldVersion,
                              const std::vector<amjInterferometry::Phasors<U>>& oldPhasors,
                              int level=0){
    return FringeTrackerFormat::format(pversion,phasors,oldVersion,oldPhasors,level);
  }
}

#endif
