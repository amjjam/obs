#ifndef DATASTREAMERPROTOCOL_H
#define DATASTREAMERPROTOCOL_H

#include <cstdint>

namespace DataStreamerProtocol{

enum class Command: std::uint32_t{
  Start=1,
  Stop=2,
  StatisticsRequest=3,
  StatisticsReply=4
};

}

#endif
