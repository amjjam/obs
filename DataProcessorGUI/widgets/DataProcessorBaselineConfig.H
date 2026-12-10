#ifndef DATAPROCESSORBASELINECONFIG_H
#define DATAPROCESSORBASELINECONFIG_H

#include <string>

struct DataProcessorBaselineConfig{
  std::string name;
  double fringePeriod;       // Pixels at the shortest wavelength (camera channel 255).
  unsigned int firstChannel; // Zero-based camera channel.
  unsigned int channelCount;
  unsigned int channelSum;   // Consecutive channels per output phasor.
};

#endif
