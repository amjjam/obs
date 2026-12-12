#include "../include/DataProcessorProtocol.H"

#include <stdexcept>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <format>

size_t PhasorsCommand::size(){
  return sizeof(uint8_t)+sizeof(uint8_t);
}

size_t PhasorsCommand::write(uint8_t *pp){
  uint8_t *p=pp;
  uint8_t t=PHASORSCOMMAND;
  memcpy(p,&t,sizeof(uint8_t)); p+=sizeof(uint8_t);
  memcpy(p,&cmd,sizeof(uint8_t)); p+=sizeof(uint8_t);
  return p-pp;
}

size_t PhasorsCommand::read(uint8_t *pp){
  uint8_t *p=pp;
  uint8_t t;
  memcpy(&t,p,sizeof(uint8_t)); p+=sizeof(uint8_t);
  if(t!=PHASORSCOMMAND)
    throw std::runtime_error
      (std::format("Invalid sync byte for struct PhasorsCommand. "
		   "Expected 0x{:02X}, got 0x{:02X}",PHASORSCOMMAND,t));
  memcpy(&cmd,p,sizeof(uint8_t)); p+=sizeof(uint8_t);
  return p-pp;
}

size_t BaselineConfig::size() { return size1() + size2(); }

size_t BaselineConfig::size1(){
  return sizeof(uint8_t)+sizeof(double)+3*sizeof(uint32_t)+sizeof(uint32_t);
}

size_t BaselineConfig::size2(){
  return name.size();
}

size_t BaselineConfig::write(uint8_t *pp){
  uint8_t *p=pp;
  uint8_t t=BASELINECONFIG;
  memcpy(p,&t,sizeof(uint8_t)); p+=sizeof(uint8_t);
  memcpy(p,&fringePeriod,sizeof(double)); p+=sizeof(double);
  memcpy(p,&firstChannel,sizeof(uint32_t)); p+=sizeof(uint32_t);
  memcpy(p,&channelCount,sizeof(uint32_t));p+=sizeof(uint32_t);
  memcpy(p,&channelSum,sizeof(uint32_t)); p+=sizeof(uint32_t);
  uint32_t n=name.size();
  memcpy(p,&n,sizeof(uint32_t)); p+=sizeof(uint32_t);
  memcpy(p,&name[0],sizeof(uint8_t)*name.size());p+=sizeof(uint8_t)*name.size();
  
  return p-pp;
}

size_t BaselineConfig::read1(uint8_t *pp) {
  uint8_t *p=pp;
  uint8_t t;
  memcpy(&t,p,sizeof(uint8_t)); p+=sizeof(uint8_t);
  if(t!=BASELINECONFIG)
    throw std::runtime_error
      (std::format("Invalid sync byte for struct DataProcessorBaselineConfig. "
		   "Expected 0x{:02X}, got 0x{:02X}",
		   BASELINECONFIG,t));
  memcpy(&fringePeriod,p,sizeof(double)); p+=sizeof(double);
  memcpy(&firstChannel,p,sizeof(uint32_t)); p+=sizeof(uint32_t);
  memcpy(&channelCount,p,sizeof(uint32_t)); p+=sizeof(uint32_t);
  memcpy(&channelSum,p,sizeof(uint32_t)); p+=sizeof(uint32_t);
  uint32_t n;
  memcpy(&n,p,sizeof(uint32_t)); p+=sizeof(uint32_t);
  name.resize(n);
  return p-pp;
}

size_t BaselineConfig::read2(uint8_t *pp) {
  uint8_t *p=pp;
  memcpy(&name[0],p,sizeof(uint8_t)*name.size());p+=sizeof(uint8_t)*name.size();
  return p-pp;
}

std::size_t BaselinesConfig::size() const{
  return size1()+size2();
}

std::size_t BaselinesConfig::size1() const{
  return sizeof(uint8_t)+sizeof(int32_t)+sizeof(uint32_t);
}

std::size_t BaselinesConfig::size2() const{
  if(receivedPayloadBytes)
    return *receivedPayloadBytes;

  const std::size_t rowBytes=sizeof(double)+4*sizeof(uint32_t);
  const std::size_t maxPayloadBytes=std::min<std::size_t>(
    std::numeric_limits<uint32_t>::max(),
    std::numeric_limits<std::size_t>::max()-size1());
  std::size_t bytes=0;
  for(const auto& row:baselines){
    if(maxPayloadBytes-bytes<rowBytes
       ||row.name.size()>maxPayloadBytes-bytes-rowBytes)
      throw std::length_error("BaselinesConfig payload is too large");
    bytes+=rowBytes+row.name.size();
  }
  return bytes;
}

std::size_t BaselinesConfig::write(uint8_t *pp) const{
  if(receivedPayloadBytes)
    throw std::logic_error("Complete BaselinesConfig::read2() before writing");

  uint8_t *p=pp;
  const uint8_t t=BASELINESCONFIG;
  const auto payloadBytes=static_cast<uint32_t>(size2());
  std::memcpy(p,&t,sizeof(uint8_t)); p+=sizeof(uint8_t);
  std::memcpy(p,&version,sizeof(int32_t)); p+=sizeof(int32_t);
  std::memcpy(p,&payloadBytes,sizeof(uint32_t)); p+=sizeof(uint32_t);
  for(const auto& row:baselines){
    const auto nameBytes=static_cast<uint32_t>(row.name.size());
    std::memcpy(p,&nameBytes,sizeof(uint32_t)); p+=sizeof(uint32_t);
    std::memcpy(p,row.name.data(),nameBytes); p+=nameBytes;
    std::memcpy(p,&row.fringePeriod,sizeof(double)); p+=sizeof(double);
    std::memcpy(p,&row.firstChannel,sizeof(uint32_t)); p+=sizeof(uint32_t);
    std::memcpy(p,&row.channelCount,sizeof(uint32_t)); p+=sizeof(uint32_t);
    std::memcpy(p,&row.channelSum,sizeof(uint32_t)); p+=sizeof(uint32_t);
  }
  return p-pp;
}

std::size_t BaselinesConfig::read1(const uint8_t *pp){
  if(!pp)
    throw std::runtime_error("Invalid BaselinesConfig header");

  const uint8_t *p=pp;
  uint8_t t;
  std::memcpy(&t,p,sizeof(uint8_t)); p+=sizeof(uint8_t);
  if(t!=BASELINESCONFIG)
    throw std::runtime_error("Invalid BaselinesConfig header");
  int32_t nextVersion;
  uint32_t payloadBytes;
  std::memcpy(&nextVersion,p,sizeof(int32_t)); p+=sizeof(int32_t);
  std::memcpy(&payloadBytes,p,sizeof(uint32_t)); p+=sizeof(uint32_t);
  if(payloadBytes>std::numeric_limits<std::size_t>::max()-size1())
    throw std::length_error("BaselinesConfig payload is too large");
  version=nextVersion;
  receivedPayloadBytes=payloadBytes;
  return p-pp;
}

std::size_t BaselinesConfig::read2(const uint8_t *p){
  if(!receivedPayloadBytes)
    throw std::logic_error("Call BaselinesConfig::read1() before read2()");

  const std::size_t payloadBytes=*receivedPayloadBytes;
  if(payloadBytes!=0&&!p)
    throw std::runtime_error("Missing BaselinesConfig payload");

  const std::size_t rowBytes=sizeof(double)+4*sizeof(uint32_t);
  std::vector<BaselineConfig> rows;
  std::size_t remaining=payloadBytes;
  while(remaining!=0){
    if(remaining<rowBytes)
      throw std::runtime_error("Incomplete BaselinesConfig row");
    uint32_t nameBytes;
    std::memcpy(&nameBytes,p,sizeof(uint32_t)); p+=sizeof(uint32_t);
    if(nameBytes>remaining-rowBytes)
      throw std::runtime_error("Invalid BaselinesConfig name length");

    auto& row=rows.emplace_back();
    row.name.assign(reinterpret_cast<const char *>(p),nameBytes);
    p+=nameBytes;
    std::memcpy(&row.fringePeriod,p,sizeof(double)); p+=sizeof(double);
    std::memcpy(&row.firstChannel,p,sizeof(uint32_t)); p+=sizeof(uint32_t);
    std::memcpy(&row.channelCount,p,sizeof(uint32_t)); p+=sizeof(uint32_t);
    std::memcpy(&row.channelSum,p,sizeof(uint32_t)); p+=sizeof(uint32_t);
    remaining-=rowBytes+nameBytes;
  }
  baselines.swap(rows);
  receivedPayloadBytes.reset();
  return payloadBytes;
}

size_t BiasCommand::size(){
  return sizeof(uint8_t)+sizeof(uint8_t)+sizeof(uint32_t);
}

size_t BiasCommand::write(uint8_t *pp){
  uint8_t *p=pp;
  uint8_t t=BIASCOMMAND;
  memcpy(p,&t,sizeof(uint8_t)); p+=sizeof(uint8_t);
  memcpy(p,&cmd,sizeof(uint8_t)); p+=sizeof(uint8_t);
  memcpy(p,&nBias,sizeof(uint32_t)); p+=sizeof(uint32_t);
  return p-pp;
}

size_t BiasCommand::read(uint8_t *pp){
  uint8_t *p=pp;
  uint8_t t;
  memcpy(&t,p,sizeof(uint8_t)); p+=sizeof(uint8_t);
  if(t!=BIASCOMMAND)
    throw std::runtime_error
      (std::format("Invalid sync byte for struct BiasCommand. "
		   "Expected 0x{:02X}, got 0x{:02X}",BIASCOMMAND,t));
  memcpy(&cmd,p,sizeof(uint8_t)); p+=sizeof(uint8_t);
  memcpy(&nBias,p,sizeof(uint32_t)); p+=sizeof(uint32_t);
  return p-pp;
}

size_t BiasStatusRequest::size(){
  return sizeof(uint8_t);
}

size_t BiasStatusRequest::write(uint8_t *pp){
  uint8_t *p=pp;
  uint8_t t=BIASSTATUSREQUEST;
  memcpy(p,&t,sizeof(uint8_t)); p+=sizeof(uint8_t);
  return p-pp;
}

size_t BiasStatusRequest::read(uint8_t *pp){
  uint8_t *p=pp;
  uint8_t t;
  memcpy(&t,p,sizeof(uint8_t)); p+=sizeof(uint8_t);
  if(t!=BIASSTATUSREQUEST)
    throw std::runtime_error
      (std::format("Invalid sync byte for struct BiasStatusRequest. "
		   "Expected 0x{:02X}, got 0x{:02X}",BIASSTATUSREQUEST,t));
  return p-pp;
}

size_t BiasStatus::size(){
  return sizeof(uint8_t)+sizeof(uint8_t)+biastime.size()+sizeof(uint32_t)
    +sizeof(uint8_t)+recordingtime.size()+sizeof(uint32_t);
}

size_t BiasStatus::write(uint8_t *pp){
  uint8_t *p=pp;
  uint8_t t=BIASSTATUS;
  memcpy(p,&t,sizeof(uint8_t)); p+=sizeof(uint8_t);
  memcpy(p,&hasbias,sizeof(uint8_t)); p+=sizeof(uint8_t);
  p+=biastime.write(p);
  memcpy(p,&nframes,sizeof(uint32_t)); p+=sizeof(uint32_t);
  memcpy(p,&recording,sizeof(uint8_t)); p+=sizeof(uint8_t);
  p+=recordingtime.write(p);
  memcpy(p,&nrecorded,sizeof(uint32_t)); p+=sizeof(uint32_t);
  return p-pp;
}

size_t BiasStatus::read(uint8_t *pp){
  uint8_t *p=pp;
  uint8_t t;
  memcpy(&t,p,sizeof(uint8_t)); p+=sizeof(uint8_t);
  if(t!=BIASSTATUS)
    throw std::runtime_error
      (std::format("Invalid sync byte for struct BiasStatus. "
		   "Expected 0x{:02X}, got 0x{:02X}",BIASSTATUS,t));
  memcpy(&hasbias,p,sizeof(uint8_t)); p+=sizeof(uint8_t);
  p+=biastime.read(p);
  memcpy(&nframes,p,sizeof(uint32_t)); p+=sizeof(uint32_t);
  memcpy(&recording,p,sizeof(uint8_t)); p+=sizeof(uint8_t);
  p+=recordingtime.read(p);
  memcpy(&nrecorded,p,sizeof(uint32_t)); p+=sizeof(uint32_t);
  return p-pp;
}

size_t FileCommand::size(){
  return size1()+size2();
}

size_t FileCommand::size1(){
  return sizeof(uint8_t)+sizeof(uint8_t)+sizeof(uint32_t)+sizeof(uint32_t);
}

size_t FileCommand::size2(){
  return filename.size();
}

size_t FileCommand::write(uint8_t *pp){
  uint8_t *p=pp;
  uint8_t t=FILECOMMAND;
  memcpy(p,&t,sizeof(uint8_t)); p+=sizeof(uint8_t);
  memcpy(p,&saveType,sizeof(uint8_t)); p+=sizeof(uint8_t);
  memcpy(p,&nFrames,sizeof(uint32_t)); p+=sizeof(uint32_t);
  uint32_t n=filename.size();
  memcpy(p,&n,sizeof(uint32_t)); p+=sizeof(uint32_t);
  memcpy(p,&filename[0],filename.size()); p+=filename.size();
  return p-pp;
}

size_t FileCommand::read1(uint8_t *pp){
  uint8_t *p=pp;
  uint8_t t;
  memcpy(&t,p,sizeof(uint8_t)); p+=sizeof(uint8_t);
  if(t!=FILECOMMAND)
    throw std::runtime_error
      (std::format("Invalid sync byte for struct FileCommand. "
		   "Expected 0x{:02X}, got 0x{:02X}",FILECOMMAND,t));
  memcpy(&saveType,p,sizeof(uint8_t)); p+=sizeof(uint8_t);
  memcpy(&nFrames,p,sizeof(uint32_t)); p+=sizeof(uint32_t);
  uint32_t n;
  memcpy(&n,p,sizeof(uint32_t)); p+=sizeof(uint32_t);
  filename.resize(n);
  return p-pp;
}

size_t FileCommand::read2(uint8_t *pp){
  uint8_t *p=pp;
  memcpy(&filename[0],p,filename.size()); p+=filename.size();
  return p-pp;
}

size_t FileStatus::size() const{
  return sizeof(uint8_t)+sizeof(status)+sizeof(nFrames);
}

size_t FileStatus::write(uint8_t *pp) const{
  uint8_t *p=pp;
  const uint8_t t=FILESTATUS;
  memcpy(p,&t,sizeof(t)); p+=sizeof(t);
  memcpy(p,&status,sizeof(status)); p+=sizeof(status);
  memcpy(p,&nFrames,sizeof(nFrames)); p+=sizeof(nFrames);
  return p-pp;
}

size_t FileStatus::read(uint8_t *pp){
  uint8_t *p=pp;
  const uint8_t t=*p++;
  if(t!=FILESTATUS)
    throw std::runtime_error
      (std::format("Invalid sync byte for struct FileStatus. "
                   "Expected 0x{:02X}, got 0x{:02X}",FILESTATUS,t));
  memcpy(&status,p,sizeof(status)); p+=sizeof(status);
  memcpy(&nFrames,p,sizeof(nFrames)); p+=sizeof(nFrames);
  return p-pp;
}

size_t FileStatusRequest::size() const{
  return sizeof(uint8_t);
}

size_t FileStatusRequest::write(uint8_t *p) const{
  *p=FILESTATUSREQUEST;
  return size();
}

size_t FileStatusRequest::read(uint8_t *p){
  if(*p!=FILESTATUSREQUEST)
    throw std::runtime_error
      (std::format("Invalid sync byte for struct FileStatusRequest. "
                   "Expected 0x{:02X}, got 0x{:02X}",FILESTATUSREQUEST,*p));
  return size();
}


size_t DataProcessorStatus::size(){
  return sizeof(uint8_t)+t.size()+sizeof(int32_t)+sizeof(uint8_t)
    +sizeof(float)+sizeof(float);
}

size_t DataProcessorStatus::write(uint8_t *pp){
  uint8_t *p=pp;
  uint8_t tt=DATAPROCESSORSTATUS;
  memcpy(p,&tt,sizeof(uint8_t)); p+=sizeof(uint8_t);
  t.write(p); p+=t.size();
  memcpy(p,&version,sizeof(int32_t)); p+=sizeof(int32_t);
  memcpy(p,&state,sizeof(uint8_t)); p+=sizeof(uint8_t);
  memcpy(p,&fpsr,sizeof(float)); p+=sizeof(float);
  memcpy(p,&fpst,sizeof(float)); p+=sizeof(float);
  return p-pp;
}

size_t DataProcessorStatus::read(uint8_t *pp){
  uint8_t *p=pp;
  uint8_t tt;
  memcpy(&tt,p,sizeof(uint8_t)); p+=sizeof(uint8_t);
  if(tt!=DATAPROCESSORSTATUS)
    throw std::runtime_error
      (std::format("Invalid sync byte for struct DataProcessorStatus. "
		   "Expected 0x{:02X}, got 0x{:02X}",DATAPROCESSORSTATUS,tt));
  t.read(p); p+=t.size();
  memcpy(&version,p,sizeof(int32_t)); p+=sizeof(int32_t);
  memcpy(&state,p,sizeof(uint8_t)); p+=sizeof(uint8_t);
  memcpy(&fpsr,p,sizeof(float)); p+=sizeof(float);
  memcpy(&fpst,p,sizeof(float)); p+=sizeof(float);
  return p-pp;
}
