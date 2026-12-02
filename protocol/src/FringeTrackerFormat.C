#include "FringeTrackerFormat.H"

std::format_context::iterator std::formatter<BaselineNameConfig>::format(
    const BaselineNameConfig& config,std::format_context& ctx) const{
  auto out=std::format_to(ctx.out(),"version={}, {} baselines",
                          config.version,config.names.size());
  if(detail==0)
    return out;

  out=std::format_to(out," [");
  const char* separator="";
  for(const auto& name:config.names){
    out=std::format_to(out,"{}{}",separator,name);
    separator=", ";
  }
  return std::format_to(out,"]");
}
