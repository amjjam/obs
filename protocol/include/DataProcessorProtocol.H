#ifndef _DATAPROCESSORPROTOCOL_H_
#define _DATAPROCESSORPROTOCOL_H_

#include <string>
#include <cstdint>

#include <amjTime.H>

#define PHASORSCOMMAND 0x01
struct PhasorsCommand{ //  
  enum class CommandType: uint8_t {Start=1,Stop=2};
  CommandType cmd;
  size_t size();
  size_t write(uint8_t *);
  size_t read(uint8_t *);
};

#define DATAPROCESSORBASELINECONFIG 0x02
struct DataProcessorBaselineConfig{
  std::string name;
  double fringePeriod; // Pixels at the shortest wavelength (camera channel 255).
  uint32_t firstChannel; // Zero-based camera channel.
  uint32_t channelCount;
  uint32_t channelSum;   // Consecutive channels per output phasor.
  size_t size();
  size_t size1();
  size_t size2();
  size_t write(uint8_t *);
  size_t read1(uint8_t *);
  size_t read2(uint8_t *);
};


#define BIASCOMMAND 0x03
struct BiasCommand{ // Also causes Phasors Stop command
  enum class CommandType: uint8_t {Start=1,Cancel=2};
  CommandType cmd;
  uint32_t nBias; // Number of bias frames to record
  size_t size();
  size_t write(uint8_t *);
  size_t read(uint8_t *);
};

#define BIASSTATUSREQUEST 0x04
struct BiasStatusRequest{
  size_t size();
  size_t write(uint8_t *);
  size_t read(uint8_t *);
};

#define BIASSTATUS 0x05
struct BiasStatus{
  uint8_t hasbias; // 0 if no bias stored
  uint32_t nframes; // number of frames in stored bias (valid if hasBias!=0)
  amjTime biastime; // time of the stored bias (valid only if hasBias!=0)
  uint8_t recording; // 0 not recording
  uint32_t recorded; // number of frames recorded in the current recording
  size_t size();
  size_t write(uint8_t *);
  size_t read(uint8_t *);
};

#define FILECOMMAND 0x06
struct FileCommand{ // Does not issue Phasors Stop command
  enum class SaveType: uint8_t {Counts=1,Frames=2,Stop=3};
  SaveType saveType;
  uint32_t nFrames; // If 0, coninue until Stop is received
  std::string filename;
  size_t size();
  size_t size1();
  size_t size2();
  size_t write(uint8_t *);
  size_t read1(uint8_t *);
  size_t read2(uint8_t *);
};

#define FILESTATUS 0x07
struct FileStatus{
  enum: uint8_t {Error=0,Writing=1,Completed=2};
  uint8_t status; // 0 error, 1 writing, 2 completed
  uint32_t nFrames; // number of frames written since start
  size_t size() const;
  size_t write(uint8_t *) const;
  size_t read(uint8_t *);
};

#define FILESTATUSREQUEST 0x08
struct FileStatusRequest{
  size_t size() const;
  size_t write(uint8_t *) const;
  size_t read(uint8_t *);
};


#define DATAPROCESSORSTATUS 0x09
struct DataProcessorStatus{
  enum class StateType: uint8_t {Stop=1,Phasors=2,Bias=3};
  amjTime t; // time of last frame, or current time if stopped
  StateType state; // State
  float fpsr; // frames per second received
  float fpst; // frames per second transmitted
  size_t size();
  size_t write(uint8_t *);
  size_t read(uint8_t *);
};

#endif

