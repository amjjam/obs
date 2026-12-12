#include <amjArg.H>

amjArg::Help

/*============================================================================*/
help({
    "procssor [--receiver <string>] [--tracker <string>]",
    "",
    "--receiver-frames <string>",
    "  Specifies a communicator for listening for data frames. Shared memory.",
    "  <name>:<nbuffers>:<size> default is /frames:2:400000",
    "   <name> is /<text> name of the shared memory and of a semphore",
    "   <nbuffers> number of buffers",
    "   <size> size of each buffer",
    "--sender-tracker <string>",
    "  Specifies a communicator to the tracker",
    "  Default is 127.0.0.1:27001",
    "--server-commands - TCP server for sending commands",
    "  Default :27013",
    "--server-frames - TCP server for getting frames",
    "  Default :27012",
/*==========================================================================*/
  });

#include <cstring>
#include <iostream>
#include <complex>
#include <unistd.h>
#include <cstdlib>
#include <time.h>

#include <amjCom/amjComUDP.H>
#include <amjCom/amjComSHM.H>
#include <amjCom/amjComTCP.H>

#include <amjFourier.H>
#include <amjTime.H>

#include "../../protocol/include/DataProcessorProtocol.H"
#include "../../protocol/include/DataProcessorFormat.H"
namespace dpf=DataProcessorFormat;

void parse_args(int argc, char *argv[]);
//void write_to_file(amjFourier::Frame<int16_t>);

std::string receiver_frames="/frames:2:400000";
std::string sender_tracker="127.0.0.1:27001";
//std::string sender_phasorviewer="127.0.0.1:27002";
std::string server_commands_address=":27013";
std::string server_frames_address=":27012";

//std::vector<float> periods;
//std::vector<std::string> names;

//time_t t0=0;
//time_t t1;

std::atomic<StateType> state{StateType::Stop};

std::vector<amjCom::Session> server_commands_sessions;
void server_commands_session(amjCom::Server, amjCom::Session);
void server_commands_status(amjCom::Server, amjCom::Status);
void commands_receive(amjCom::Session, amjCom::Packet &);
void server_commands_session_status(amjCom::Session, amjCom::Status);

std::vector<amjCom::Session> server_frames_sessions;
void server_frames_session(amjCom::Server, amjCom::Session);
void server_frames_status(amjCom::Server, amjCom::Status);
void server_frames_session_receive(amjCom::Session S, amjCom::Packet &p);
void server_frames_session_status(amjCom::Session S, amjCom::Status s);

void simulate_frame();

// Status reporting
//#include <thread>
//#include <mutex>
//#include <atomic>
//std::mutex mutex;
//std::atomic<bool> status_running{true};
//struct DataProcessorStatus processor_status;
//void status_thread();
// Status reporting

// Raw input data
std::mutex m_rframe; // Lock when writing rframe and when reading from
		     // other thread than main thread
amjFourier::Frame<int16_t> rframe;

// Bias frame data
bool hasBias=false; // true if a bias frame is stored
//amjTime btime; // Time of the stored bias frame invalid if hasBias=false
amjFourier::Frame<double> bframe; // Stored bias frame
uint32_t nStored=0; // Number of frames in stored bias
std::mutex m_calcbias;
//amjTime tmpbtime; // Start time of bias frame being recorded
amjFourier::Frame<double> tmpbframe; // Bias frame being recorded
uint32_t nBias,iBias; // Target bias frame count, and curent bias frame number

// Difference frame - used to compute phasors
std::mutex m_dframe; // lock when writing or reading
amjFourier::Frame<float> dframe;

// Phasors calculations
std::mutex m_calcphasors;
std::vector<amjFourier::CalcPhasors> calcphasors;
//calcphasors.set_channels(150,106);
std::vector<amjInterferometry::Phasors<>> phasors;
std::vector<amjInterferometry::Phasors<>> tphasors;


// Simulated data - used for testing
amjFourier::Frame<int16_t> sframe;
int simulator_seed=0;

// For file output
// int32_t fileframes=0;
// std::string filename;
// FILE *fp=nullptr;
// char filetype=0;

// Logging
#include <amjLog.H>
#include <amjLogCom.H>
amjLogCom::Server logServer;
bool debug=false;

// Frame rate calculations
#include <chrono>
#include <thread>
std::atomic<uint64_t> rcounter{0};
std::atomic<uint64_t> tcounter{0};
std::atomic<float> rfps{0};
std::atomic<float> tfps{0};
void *frame_rate(void *);

// Version number
int32_t version=0;



int main(int argc, char *argv[]){
  parse_args(argc,argv);
  
  // Start logging
  amjLog::Config config;
  config.source="DataProcessor";
  config.application="DataProcessor";
  config.fileEnabled=true;
  config.jsonEnabled=true;
  if(debug)
    config.level=amjLog::Level::Debug;
  amjLog::configure(config);

  amjLog::info("Starting fringe tracker");

  // Start frame rate calculation thread
  pthread_t thread_frame_rate;
  if(pthread_create(&thread_frame_rate,nullptr,frame_rate,
		    nullptr)!=0){
    amjLog::critical("could not start thread_frame_rate");
    perror("could not start thread_frame_rate");
    exit(EXIT_FAILURE);
  }

  // Start communications services
  amjComEndpointSHM r(receiver_frames,"");
  amjComEndpointUDP s("",sender_tracker);
  //amjComEndpointUDP p("",sender_phasorviewer);
  
  amjCom::Server server_commands=
    amjCom::TCP::create_server(server_commands_address,
			       server_commands_session,
			       server_commands_status);
  server_commands->start();
  amjCom::Server server_frames=
    amjCom::TCP::create_server(server_frames_address,
			       server_frames_session,
			       server_frames_status);
  server_frames->start();

  // Input and output packets
  amjPacket fpacket; // For input frames
  amjPacket ppacket; // For output phasors to tracker

  for(int i=0;;i++){
    // wait for next frame
    r.receive(fpacket);
    
    if(fpacket.size()==0){
      std::cerr << "Warning: received empty packet. Skipping." << std::endl;
      continue;
    }
    
    // count received frames
    rcounter++;
    
    // Read frame from packet. Needs a lock because FrameViewer can
    // request it at any time.
    {
      std::lock_guard<std::mutex> lock(m_rframe);      
      fpacket.reset();
      rframe.read1(fpacket.read(rframe.size1()));
      rframe.read2(fpacket.read(rframe.size2()));
    }

    if(state==StateType::Stop) // Stopped, skip frame
      continue;

    {
      std::lock_guard<std::mutex> lock(m_calcbias);
      
      if(state==StateType::Bias){ // Collecting bias frames
	if(iBias==0){
	  tmpbframe=rframe;
	  //tmpbtime=amjTime::Now();
	}
	else
	  tmpbframe+=rframe;
	iBias++;
	if(iBias==nBias){
	  hasBias=true;
	  bframe=tmpbframe/nBias;
	  //btime=tmpbtime;
	  nStored=nBias;
	  state=StateType::Stop;
	}
	continue; // go back to fetch next frame
      }
    }

    // Subtract bias frame
    {
      std::lock_guard<std::mutex> lock(m_dframe);      
      if(hasBias){
	dframe=amjFourier::Frame<float>(rframe)-bframe;
      }
      else
	dframe=rframe;
    }    
    
    // Process frame
    {
      std::lock_guard<std::mutex> lock(m_calcphasors);
      phasors.resize(calcphasors.size());
      for(size_t i=0;i<calcphasors.size();++i){
	calcphasors[i](dframe,tphasors);
	phasors[i]=tphasors[0];
      }
    }
    
    // Write phasors into packet and send to tracker
    ppacket.clear();
    memcpy(ppacket.write(sizeof(int32_t)),&version,sizeof(int32_t));
    uint32_t n=phasors.size();
    memcpy(ppacket.write(sizeof(uint32_t)),&n,sizeof(uint32_t));
    for(size_t i=0;i<phasors.size();i++)
      phasors[i].write(ppacket.write(phasors[i].memsize()));
    s.send(ppacket);

    // Count transmitted phasors sets
    tcounter++;

    // This needs to be converted to a TCP link where phasors viewer
    // requests data
    // Send phasors to phasor viewer
    // t1=time(NULL);    
    // if(t1>t0){
    //   t0=t1;
    //   if(sender_phasorviewer.size()>0)
    // 	p.send(ppacket);
    // }
    
    // Write to file if open, either counts or frames
    //write_to_file(rframe);
  }
  
  return 0;
}

void *frame_rate(void *){
  using Clock=std::chrono::steady_clock;
  constexpr auto period=std::chrono::seconds(1);

  uint64_t old_rcounter=tcounter,old_tcounter=tcounter;

  for(auto next=Clock::now()+period;;next+=period){
    std::this_thread::sleep_until(next);

    rfps=static_cast<float>(rcounter-old_rcounter);
    tfps=static_cast<float>(tcounter-old_tcounter);
    old_rcounter=rcounter;
    old_tcounter=tcounter;
  }
  return nullptr;
}

void parse_args(int argc, char *argv[]){
  
  for(int i=1;i<argc;i++){
    if(strcmp(argv[i],"--receiver-frames")==0){
      i++;
      receiver_frames=argv[i];
    }
    else if(strcmp(argv[i],"--sender-tracker")==0){
      i++;
      sender_tracker=argv[i];
    }
    else if(strcmp(argv[i],"--server-commands")==0){
      i++;
      server_commands_address=argv[i];
    }
    else if(strcmp(argv[i],"--server-frames")==0){
      i++;
      server_frames_address=argv[i];
    }
    else{
      std::cerr << "unknown parameter: " << argv[i] << std::endl;
      abort();
    }
  }
}

// void write_to_file(amjFourier::Frame<int16_t>){
//   std::lock_guard<std::mutex> lock(m_rframe); // maybe don't need since it runs on main thread
//   if(fp){
//     uint8_t buffer[20];
//     rframe.time().write(buffer);
//     fwrite(buffer,1,rframe.time().size(),fp);
//     uint32_t wL=rframe.wL(),wF=rframe.wF(),iL,iF;
//     if(filetype=='C'){ // Write counts to file
//       uint32_t counts=0;
//       for(iL=0;iL<wL;iL++)
// 	for(iF=0;iF<wF;iF++)
// 	  counts+=rframe[iL][iF];
//       fwrite(&counts,sizeof(uint32_t),1,fp);
//     }
//     else if(filetype=='F'){ // Write frames to file
//       fwrite(&wL,sizeof(uint32_t),1,fp);
//       fwrite(&wF,sizeof(uint32_t),1,fp);
//       for(iL=0;iL<wL;iL++)
// 	fwrite(&rframe[iL][0],sizeof(uint16_t),wF,fp);
//     }
//     fileframes++;
//   }
// }

void server_commands_session(amjCom::Server server, amjCom::Session S){
  amjLog::info(std::format("commands_session: new_session: server={}, "
			   "session={}",static_cast<void *>(server.get()),
			   static_cast<void *>(S.get())));
  std::cout << "new server commands session" << std::endl;
  S->start([&](amjCom::Session S, amjCom::Packet &p){
    commands_receive(S,p);},
    [&](amjCom::Session S, amjCom::Status s){
      server_commands_session_status(S,s);});
  server_commands_sessions.push_back(S);
    std::string message="commands_session: active sessions: [";
  for(size_t i=0;i<server_commands_sessions.size();i++){
    message+=std::format("{}",static_cast<void*>(server_commands_sessions[i].get()));
    if(i<server_commands_sessions.size()-1)
      message+=",";
  }
  message+="]";
  amjLog::info(message);

}

void server_commands_status(amjCom::Server server, amjCom::Status s){
  std::string message=std::format("server_commands {}: ",
				  static_cast<void *>(server.get()));
  if(s.error())
    amjLog::warn(message+"error: "+s.errormessage());
  if(s.state())
    amjLog::info(message+"sate: "+s.statedescription());
}

void send_update(amjCom::Session s);
void exec_phasorscommand(PhasorsCommand &);
void exec_baselinesconfig(BaselinesConfig &);

void commands_receive(amjCom::Session s, amjCom::Packet &p){
  try{
    if(logServer.receive(s,p))
      return;
  }
  catch(const std::exception &e){
    amjLog::warn(std::format("Log request: {}",e.what())); 
    std::cerr << "Log request: " << e.what() << '\n';
    return;
  }
  
  char c=p.read(1)[0];
  switch(c){
  case 'U': // Update request
    send_update(s);
    break; 
  case 'P':{ // Phasors command
    PhasorsCommand c;
    c.read(p.read(c.size()));
    exec_phasorscommand(c);
    break;
  }
  case 'C':{ // Baselinesconfig
    BaselinesConfig c;
    c.read1(p.read(c.size1()));
    c.read2(p.read(c.size2()));
    exec_baselinesconfig(c);
    break;
  }
  case 'B':{ // Bias frames
    char d=p.read(1)[0];
    switch(d){
    case 'C':{ // Bias command
      BiasCommand c;
      c.read(p.read(c.size()));
      switch(c.cmd){
      case BiasCommand::CommandType::Start:{ // Start or restart bias calculation
	std::lock_guard<std::mutex> lock(m_calcbias);
	state=StateType::Bias;
	iBias=0;
	nBias=c.nBias;
	break;
      }
      case BiasCommand::CommandType::Cancel:{
	std::lock_guard<std::mutex> lock(m_calcbias);
	if(state==StateType::Bias) // Cancel only goes to Stop from Bias
	  state=StateType::Stop;
	break;
      }
      }
    }
    case 'U':{ // Bias status request
      BiasStatus b;
      {
	std::lock_guard<std::mutex> lock(m_calcbias);
	b.hasbias=hasBias;
	b.biastime=bframe.time();
	b.nframes=nStored;
	b.recording=(state==StateType::Bias);
	b.recordingtime=tmpbframe.time();
	b.nrecorded=iBias+1;
      }
      std::string str=std::format("BiasStatus: {}",dpf::format(b));
      amjCom::Packet p;
      write(p,'B');
      b.write(p.write(b.size()));
      if(!s)
	amjLog::warn("Cannot send reply: no session. "+str);
      else if(!s->send(p))
	amjLog::warn("Failed to send reply. "+str);
      else
	amjLog::debug("Reply sent. "+str);
      break;
    }
    }
    break;
  }
  case 'F':{ // File writing
    char d=p.read(1)[0];
    switch(d){
    case 'C':{ // File command
      break;
    }
    case 'U':{ // File status request
    }
    }
    break;
  }
  default:{
    amjLog::warn
      (std::format("server_commands_session_receive: unrecognized command: "
		   "0x{:02X}",c));
  }
  }
}

void send_update(amjCom::Session S){
  DataProcessorStatus s;
  {
    std::lock_guard<std::mutex> lock(m_rframe);
    s.t=rframe.time();
  }
  s.version=version;
  s.state=state;
  s.fpsr=rfps;
  s.fpst=tfps;

  amjCom::Packet p;
  write(p,'U');
  s.write(p.write(s.size()));
  if(!S->send(p))
    amjLog::warn("could not queue DataProcessor reply: session disconnected");
}

void exec_phasorscommand(PhasorsCommand &c){
  switch(c.cmd){
  case PhasorsCommand::CommandType::Start:
    state=StateType::Phasors;
    break;
  case PhasorsCommand::CommandType::Stop:
    state=StateType::Stop;
    break;
  default:
    amjLog::warn(std::format("unrecognized PhasorsCommand command type: "
			     "0x{:02X}",static_cast<uint8_t>(c.cmd)));
  }
}

void exec_baselinesconfig(BaselinesConfig &c){
  std::lock_guard<std::mutex> lock(m_calcphasors);
  version=c.version;
  calcphasors.resize(c.baselines.size());
  for(size_t i=0;i<c.baselines.size();i++){
    calcphasors[i].set_channels(c.baselines[i].firstChannel,
				c.baselines[i].channelCount);
    calcphasors[i].set_periods({c.baselines[i].fringePeriod});
    calcphasors[i].set_names({c.baselines[i].name});
    calcphasors[i].set_channel_sum(c.baselines[i].channelSum);
  }
}

void server_commands_session_status(amjCom::Session, amjCom::Status s){
  if(s.error()){
    std::cout << "DataProcessor: server_commands: Error: "
	      << s.errormessage() << std::endl;
  }
  
  if(s.state())
    std::cout << "DataProcessor: server_commands: State: "
	      << s.statedescription() << std::endl;
}

void server_frames_session(amjCom::Server, amjCom::Session S){
  std::cout << "new frames session" << std::endl;
  S->drop_pending(true);
  //std::static_pointer_cast<amjCom::TCP::_Session>(S)->drop_pending(true);
  S->start([&](amjCom::Session S, amjCom::Packet &p){
    server_frames_session_receive(S,p);},
    [&](amjCom::Session S, amjCom::Status s){
      server_frames_session_status(S,s);});
  server_frames_sessions.push_back(S); 
}

void server_frames_status(amjCom::Server, amjCom::Status s){
  if(s.error()!=amjCom::Error::NoError){
    std::cout << "DataProcessor: server_frames: Error: "
	      << s.errormessage() << std::endl;
    exit(1);
  }
  
  if(s.state()!=amjCom::State::NoState)
    std::cout << "DataProcessor: server_frames: State: "
	      << s.statedescription() << std::endl;
}

void server_frames_session_receive(amjCom::Session S, amjCom::Packet &p){
  if(p.size()!=1){
    std::cout << "server_frames: receive: error: size=" << p.size()
	      << ", expected size=1. Ignoring." << std::endl;
    return;
  }

  char c=p.data()[0];
  amjCom::Packet q;
  memcpy(q.write(1),&c,1);
  amjFourier::Frame<float> tframe;
  
  if(c=='D')
    tframe=dframe;
  // {
  //   amjFourier::Frame<float> tframe(dframe);
  //   tframe.write(q.write(tframe.size()));
  //   S->send(q);
  // }
  else if(c=='R')
    tframe=rframe;
  //   {
  //   amjFourier::Frame<float> tframe(rframe);
  //   //std::cout << "rframe.size()=" << rframe.size() << ", tframe.size()=" << tframe.size() << std::endl;
  //   tframe.write(q.write(tframe.size()));
  //   S->send(q);
  // }
  else if(c=='T'){
    simulate_frame();
    tframe=sframe;
    // amjFourier::Frame<float> tframe(sframe);
    // ///std::cout << "T: " << tframe.wL() << ", " << tframe.wF() << std::endl;
    // /*std::cout <<*/ tframe.write(q.write(tframe.size())); /*<< std::endl;*/
    // S->send(q);
  }
  else if(c=='B')
    tframe=bframe;
    // {
    // amjFourier::Frame<float> tframe(bframe);
    // tframe.write(q.write(tframe.size()));
    // S->send(q);
  //}
  else{
    std::cout << "server_frames: receive: error: command="
	      << p.data()[0] << " is not recognized. Ignoring" << std::endl;
    return;
  }
  tframe.write(q.write(tframe.size()));
  S->send(q);

  // std::cout << "sent frame: size=" << q.size() << std::endl;
  // for(unsigned int i=0;i<q.size()&&i<25;i++)
  //   printf("%02x ",q.data()[i]);
  // printf("\n");
}


void server_frames_session_status(amjCom::Session S, amjCom::Status s){
  std::cout << "server_frames_session_status:" << std::endl;
  std::cout << "state=" << s.statedescription() << std::endl;
  std::cout << "error=" << s.errormessage() << std::endl;
}

#define SIMULATED_L 256
#define SIMULATED_F 320
#define SIMULATED_PERIOD 100
void simulate_frame(){
  sframe.resize(SIMULATED_L,SIMULATED_F);
  sframe.L0(0);
  sframe.F0(0);
  sframe.nL(SIMULATED_L);
  sframe.nF(SIMULATED_F);
  sframe.time(amjTime::Now());
  
  for(int iL=0;iL<SIMULATED_L;iL++)
    for(int iF=0;iF<SIMULATED_F;iF++)
      sframe[iL][iF]=2000+1000*
	sin(2*M_PI*((double)iF+
		    (double)iL/2*sin(2*M_PI*(double)simulator_seed/100)
		    -(double)SIMULATED_F/2)/(double)SIMULATED_PERIOD);
  simulator_seed++;
}
