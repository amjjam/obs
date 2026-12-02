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
  // Borrows the phasors. Keep the vector alive while using the view.
  template<typename T>
  struct PhasorBaselines{
    std::int32_t version;
    const std::vector<amjInterferometry::Phasors<T>>& phasors;
  };

  template<typename T>
  PhasorBaselines<T> baselines(std::int32_t pversion,
                              const std::vector<amjInterferometry::Phasors<T>>& phasors){
    return {pversion,phasors};
  }

  template<typename T>
  std::string format(const PhasorBaselines<T>& current,int level=0){
    auto text=std::format("version={}, {} baselines",current.version,current.phasors.size());
    if(level>0){
      text+=" [";
      const char* separator="";
      for(const auto& phasor:current.phasors){
        std::format_to(std::back_inserter(text),"{}{}",separator,phasor.name());
        separator=", ";
      }
      text+=']';
    }
    return text;
  }

  // Diffs always show changed names, including at level 0.
  template<typename T,typename U>
  std::string format(const PhasorBaselines<T>& current,
                     const PhasorBaselines<U>& older,int=0){
    std::string text;
    auto append=[&text](const std::string& field){
      if(!text.empty())
        text+=", ";
      text+=field;
    };

    if(older.version!=current.version)
      append(std::format("version={} -> {}",older.version,current.version));

    const auto count=current.phasors.size();
    const auto oldCount=older.phasors.size();
    if(oldCount!=count)
      append(std::format("names.size={} -> {}",oldCount,count));
    for(std::size_t i=0;i<std::min(count,oldCount);i++){
      const auto& name=current.phasors[i].name();
      const auto& oldName=older.phasors[i].name();
      if(oldName!=name)
        append(std::format("names[{}]=\"{}\" -> \"{}\"",i,oldName,name));
    }
    for(std::size_t i=count;i<oldCount;i++)
      append(std::format("names[{}] removed \"{}\"",i,older.phasors[i].name()));
    for(std::size_t i=oldCount;i<count;i++)
      append(std::format("names[{}] added \"{}\"",i,current.phasors[i].name()));

    if(text.empty())
      return "unchanged";
    return text;
  }

  template<typename T>
  std::string formatBaselines(std::int32_t pversion,
                              const std::vector<amjInterferometry::Phasors<T>>& phasors,
                              int level=0){
    return FringeTrackerFormat::format(baselines(pversion,phasors),level);
  }

  template<typename T,typename U>
  std::string formatBaselines(std::int32_t pversion,
                              const std::vector<amjInterferometry::Phasors<T>>& phasors,
                              std::int32_t oldVersion,
                              const std::vector<amjInterferometry::Phasors<U>>& oldPhasors,
                              int level=0){
    return FringeTrackerFormat::format(baselines(pversion,phasors),
                                      baselines(oldVersion,oldPhasors),level);
  }
}

template<typename T>
struct std::formatter<FringeTrackerFormat::PhasorBaselines<T>>{
  constexpr auto parse(std::format_parse_context& ctx){
    auto it=ctx.begin();
    if(it==ctx.end()||*it=='}')
      return it;
    if(*it!='0'&&*it!='1')
      throw std::format_error("Expected detail level 0 or 1");
    level=*it++-'0';
    if(it!=ctx.end()&&*it!='}')
      throw std::format_error("Expected a single detail digit");
    return it;
  }

  std::format_context::iterator format(const FringeTrackerFormat::PhasorBaselines<T>& current,
                                       std::format_context& ctx) const{
    return std::format_to(ctx.out(),"{}",FringeTrackerFormat::format(current,level));
  }

private:
  int level=0;
};

#endif
