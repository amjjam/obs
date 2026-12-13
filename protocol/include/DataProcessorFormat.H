#ifndef DATAPROCESSORFORMAT_H
#define DATAPROCESSORFORMAT_H

#include <format>
#include <string>
#include <vector>

#include "DataProcessorProtocol.H"

namespace DataProcessorFormat{
  // Level 1 expands baseline rows in a collection. Individual records show all valid fields at either level.
  // The overload with an older packet shows changes from older to current.
  std::string format(const PhasorsCommand& packet,int level=0);
  std::string format(const PhasorsCommand& packet,const PhasorsCommand& older,int level=0);

  std::string format(const BaselineConfig& config,int level=0);
  std::string format(const BaselineConfig& config,const BaselineConfig& older,int level=0);

  std::string format(const std::vector<BaselineConfig>& baselines,int level=0);
  std::string format(const std::vector<BaselineConfig>& baselines,
                     const std::vector<BaselineConfig>& older,int level=0);

  std::string format(const BaselinesConfig& config,int level=0);
  std::string format(const BaselinesConfig& config,const BaselinesConfig& older,int level=0);

  std::string format(const BiasCommand& packet,int level=0);
  std::string format(const BiasCommand& packet,const BiasCommand& older,int level=0);

  std::string format(const BiasStatusRequest& packet,int level=0);
  std::string format(const BiasStatusRequest& packet,const BiasStatusRequest& older,int level=0);

  std::string format(const BiasStatus& packet,int level=0);
  std::string format(const BiasStatus& packet,const BiasStatus& older,int level=0);

  std::string format(const FileCommand& packet,int level=0);
  std::string format(const FileCommand& packet,const FileCommand& older,int level=0);

  std::string format(const FileStatus& packet,int level=0);
  std::string format(const FileStatus& packet,const FileStatus& older,int level=0);

  std::string format(const FileStatusRequest& packet,int level=0);
  std::string format(const FileStatusRequest& packet,const FileStatusRequest& older,int level=0);

  std::string format(const DataProcessorStatus& packet,int level=0);
  std::string format(const DataProcessorStatus& packet,const DataProcessorStatus& older,int level=0);

  namespace detail{
    template<typename Packet>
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

      std::format_context::iterator format(const Packet& packet,
                                           std::format_context& ctx) const{
        return std::format_to(ctx.out(),"{}",DataProcessorFormat::format(packet,level));
      }

    private:
      int level=0;
    };
  }
}

template<>
struct std::formatter<PhasorsCommand>
  :DataProcessorFormat::detail::Formatter<PhasorsCommand>{};

template<>
struct std::formatter<BaselineConfig>
  :DataProcessorFormat::detail::Formatter<BaselineConfig>{};

template<>
struct std::formatter<std::vector<BaselineConfig>>
  :DataProcessorFormat::detail::Formatter<std::vector<BaselineConfig>>{};

template<>
struct std::formatter<BaselinesConfig>
  :DataProcessorFormat::detail::Formatter<BaselinesConfig>{};

template<>
struct std::formatter<BiasCommand>
  :DataProcessorFormat::detail::Formatter<BiasCommand>{};

template<>
struct std::formatter<BiasStatusRequest>
  :DataProcessorFormat::detail::Formatter<BiasStatusRequest>{};

template<>
struct std::formatter<BiasStatus>
  :DataProcessorFormat::detail::Formatter<BiasStatus>{};

template<>
struct std::formatter<FileCommand>
  :DataProcessorFormat::detail::Formatter<FileCommand>{};

template<>
struct std::formatter<FileStatus>
  :DataProcessorFormat::detail::Formatter<FileStatus>{};

template<>
struct std::formatter<FileStatusRequest>
  :DataProcessorFormat::detail::Formatter<FileStatusRequest>{};

template<>
struct std::formatter<DataProcessorStatus>
  :DataProcessorFormat::detail::Formatter<DataProcessorStatus>{};

#endif
