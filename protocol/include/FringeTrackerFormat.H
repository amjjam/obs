#ifndef FRINGETRACKERFORMAT_H
#define FRINGETRACKERFORMAT_H

#include <format>
#include <string>

#include "FringeTrackerProtocol.H"

namespace FringeTrackerFormat{
  // A positive level expands baseline lists and index mappings.
  // The overload with an older config shows changes from older to current.
  std::string format(const FringeTrackerCommand& config,int level=0);
  std::string format(const FringeTrackerCommand& config,const FringeTrackerCommand& older,int level=0);

  std::string format(const PhasorsAverageConfig& config,int level=0);
  std::string format(const PhasorsAverageConfig& config,const PhasorsAverageConfig& older,int level=0);

  std::string format(const CalcPowerSpectrumConfig& config,int level=0);
  std::string format(const CalcPowerSpectrumConfig& config,const CalcPowerSpectrumConfig& older,int level=0);

  std::string format(const PowerSpectrumAverageConfig& config,int level=0);
  std::string format(const PowerSpectrumAverageConfig& config,const PowerSpectrumAverageConfig& older,int level=0);

  std::string format(const PowerSpectrumSmoothingConfig& config,int level=0);
  std::string format(const PowerSpectrumSmoothingConfig& config,const PowerSpectrumSmoothingConfig& older,int level=0);

  std::string format(const AnalyzePowerSpectrumConfig& config,int level=0);
  std::string format(const AnalyzePowerSpectrumConfig& config,const AnalyzePowerSpectrumConfig& older,int level=0);

  std::string format(const DelayFilterConfig& config,int level=0);
  std::string format(const DelayFilterConfig& config,const DelayFilterConfig& older,int level=0);

  std::string format(const DelayMachineConfig& config,int level=0);
  std::string format(const DelayMachineConfig& config,const DelayMachineConfig& older,int level=0);

  std::string format(const BaselineNameConfig& config,int level=0);
  std::string format(const BaselineNameConfig& config,const BaselineNameConfig& older,int level=0);

  std::string format(const StateMachinesConfig::BaselineConfig& config,int level=0);
  std::string format(const StateMachinesConfig::BaselineConfig& config,const StateMachinesConfig::BaselineConfig& older,int level=0);

  std::string format(const StateMachinesConfig::SearchConfig& config,int level=0);
  std::string format(const StateMachinesConfig::SearchConfig& config,const StateMachinesConfig::SearchConfig& older,int level=0);

  std::string format(const StateMachinesConfig& config,int level=0);
  std::string format(const StateMachinesConfig& config,const StateMachinesConfig& older,int level=0);

  std::string format(const Baseline2DelaylineLinearConfig& config,int level=0);
  std::string format(const Baseline2DelaylineLinearConfig& config,const Baseline2DelaylineLinearConfig& older,int level=0);

  std::string format(const OutputConfig& config,int level=0);
  std::string format(const OutputConfig& config,const OutputConfig& older,int level=0);

  namespace detail{
    template<typename Config>
    struct Formatter{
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

      std::format_context::iterator format(const Config& config,
                                           std::format_context& ctx) const{
        return std::format_to(ctx.out(),"{}",FringeTrackerFormat::format(config,level));
      }

    private:
      int level=0;
    };
  }
}

// Protocol formatters follow the declaration order in FringeTrackerProtocol.H.
template<>
struct std::formatter<FringeTrackerCommand>
  :FringeTrackerFormat::detail::Formatter<FringeTrackerCommand>{};

template<>
struct std::formatter<PhasorsAverageConfig>
  :FringeTrackerFormat::detail::Formatter<PhasorsAverageConfig>{};

template<>
struct std::formatter<CalcPowerSpectrumConfig>
  :FringeTrackerFormat::detail::Formatter<CalcPowerSpectrumConfig>{};

template<>
struct std::formatter<PowerSpectrumAverageConfig>
  :FringeTrackerFormat::detail::Formatter<PowerSpectrumAverageConfig>{};

template<>
struct std::formatter<PowerSpectrumSmoothingConfig>
  :FringeTrackerFormat::detail::Formatter<PowerSpectrumSmoothingConfig>{};

template<>
struct std::formatter<AnalyzePowerSpectrumConfig>
  :FringeTrackerFormat::detail::Formatter<AnalyzePowerSpectrumConfig>{};

template<>
struct std::formatter<DelayFilterConfig>
  :FringeTrackerFormat::detail::Formatter<DelayFilterConfig>{};

template<>
struct std::formatter<DelayMachineConfig>
  :FringeTrackerFormat::detail::Formatter<DelayMachineConfig>{};

template<>
struct std::formatter<BaselineNameConfig>
  :FringeTrackerFormat::detail::Formatter<BaselineNameConfig>{};

template<>
struct std::formatter<StateMachinesConfig::BaselineConfig>
  :FringeTrackerFormat::detail::Formatter<StateMachinesConfig::BaselineConfig>{};

template<>
struct std::formatter<StateMachinesConfig::SearchConfig>
  :FringeTrackerFormat::detail::Formatter<StateMachinesConfig::SearchConfig>{};

template<>
struct std::formatter<StateMachinesConfig>
  :FringeTrackerFormat::detail::Formatter<StateMachinesConfig>{};

template<>
struct std::formatter<Baseline2DelaylineLinearConfig>
  :FringeTrackerFormat::detail::Formatter<Baseline2DelaylineLinearConfig>{};

template<>
struct std::formatter<OutputConfig>
  :FringeTrackerFormat::detail::Formatter<OutputConfig>{};

#endif
