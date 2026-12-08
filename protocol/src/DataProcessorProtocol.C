#include "../include/DataProcessorProtocol.H"

#include <stdexcept>
#include <cstring>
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
  return sizeof(uint8_t)+sizeof(uint8_t)+sizeof(uint32_t)
    +biastime.size()+sizeof(uint8_t)+sizeof(uint32_t);
}

size_t BiasStatus::write(uint8_t *pp){
  uint8_t *p=pp;
  uint8_t t=BIASSTATUS;
  memcpy(p,&t,sizeof(uint8_t)); p+=sizeof(uint8_t);
  memcpy(p,&hasbias,sizeof(uint8_t)); p+=sizeof(uint8_t);
  memcpy(p,&nframes,sizeof(uint32_t)); p+=sizeof(uint32_t);
  biastime.write(p); p+=biastime.size();
  memcpy(p,&recording,sizeof(uint8_t)); p+=sizeof(uint8_t);
  memcpy(p,&recorded,sizeof(uint32_t)); p+=sizeof(uint32_t);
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
  memcpy(&nframes,p,sizeof(uint32_t)); p+=sizeof(uint32_t);
  biastime.read(p); p+=biastime.size();
  memcpy(&recording,p,sizeof(uint8_t)); p+=sizeof(uint8_t);
  memcpy(&recorded,p,sizeof(uint32_t)); p+=sizeof(uint32_t);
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

size_t DataProcessorStatus::size(){
  return sizeof(uint8_t)+t.size()+sizeof(uint8_t)+sizeof(uint8_t)
    +sizeof(uint32_t)+biastime.size()+sizeof(float)+sizeof(uint32_t);
}

size_t DataProcessorStatus::write(uint8_t *pp){
  uint8_t *p=pp;
  uint8_t tt=DATAPROCESSORSTATUS;
  memcpy(p,&tt,sizeof(uint8_t)); p+=sizeof(uint8_t);
  t.write(p); p+=t.size();
  memcpy(p,&state,sizeof(uint8_t)); p+=sizeof(uint8_t);
  memcpy(p,&hasbias,sizeof(uint8_t)); p+=sizeof(uint8_t);
  memcpy(p,&nbias,sizeof(uint32_t)); p+=sizeof(uint32_t);
  biastime.write(p); p+=biastime.size();
  memcpy(p,&fileframes,sizeof(uint32_t)); p+=sizeof(uint32_t);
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
  memcpy(&state,p,sizeof(uint8_t)); p+=sizeof(uint8_t);
  memcpy(&hasbias,p,sizeof(uint8_t)); p+=sizeof(uint8_t);
  memcpy(&nbias,p,sizeof(uint32_t)); p+=sizeof(uint32_t);
  biastime.read(p); p+=biastime.size();
  memcpy(&fps,p,sizeof(float)); p+=sizeof(float);
  memcpy(&fileframes,p,sizeof(uint32_t)); p+=sizeof(uint32_t);
  return p-pp;
}
