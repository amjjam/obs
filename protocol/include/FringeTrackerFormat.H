#ifndef FRINGETRACKERFORMAT_H
#define FRINGETRACKERFORMAT_H

#include <format>

#include "FringeTrackerProtocol.H"

template<>
struct std::formatter<BaselineNameConfig>{
  // {} and {:0} show the summary. {:1} also lists the names.
  constexpr auto parse(std::format_parse_context& ctx){
    auto it=ctx.begin();
    if(it==ctx.end()||*it=='}')
      return it;
    if(*it!='0'&&*it!='1')
      throw std::format_error("Expected baseline detail level 0 or 1");
    detail=*it++-'0';
    if(it!=ctx.end()&&*it!='}')
      throw std::format_error("Expected a single baseline detail digit");
    return it;
  }

  std::format_context::iterator format(const BaselineNameConfig& config,
                                       std::format_context& ctx) const;

private:
  int detail=0;
};

#endif
