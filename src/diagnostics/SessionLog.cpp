// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "SessionLog.hpp"
#include <iomanip>
#include <algorithm>
#include <cstdint>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#include <iostream>
#include <limits>
#include <numeric>
#include <ctime>
#include <sstream>

namespace {
std::string header(){
 std::string text="frame,elapsed_s,raw_interval_s,active_interval_s,x,y,z,view,width,height,toggles,coverage,prepared,fallback,draws,triangles,light_source_reads,light_rebuilds,roof_pending,native_pending,far_pending";
 for(auto name:SessionStageNames)text+=std::string(",")+name+"_ms";
 for(auto name:SessionStaticNames)text+=std::string(",")+name;
 for(auto name:SessionMotionNames)text+=std::string(",")+name;
 for(auto name:SessionFlightNames)text+=std::string(",")+name;
 return text+"\n";
}
}
void SessionLog::fail()noexcept{
 enabled=false;buffer.clear();stallBuffer.clear();output.close();stalls.close();
 if(!warned){std::cerr<<"Session diagnostics unavailable; gameplay continues\n";warned=true;}
}
bool SessionLog::openSlot(){
 output.close();output.clear();output.open(directory/("runtime-"+std::to_string(slot)+".csv"),std::ios::binary|std::ios::trunc);
 const auto prefix=metadata+header();output<<prefix;bytes=prefix.size();
 std::ofstream latest(directory/"latest-session.txt",std::ios::trunc);latest<<"runtime-"<<slot<<".csv\n";
 return bool(output)&&bool(latest);
}
bool SessionLog::start(const std::filesystem::path& path,std::string context){
 close();try{directory=path;
 const auto now=std::chrono::system_clock::now();const auto time=std::chrono::system_clock::to_time_t(now);std::ostringstream identity;
 identity<<"# start_utc="<<std::put_time(std::gmtime(&time),"%Y-%m-%dT%H:%M:%SZ")<<"; session_id="<<std::chrono::duration_cast<std::chrono::microseconds>(now.time_since_epoch()).count()<<'\n';
 metadata=identity.str()+"# schema=voxel-session-v4\n"+context.substr(0,8192);started=std::chrono::steady_clock::now();if(!metadata.empty()&&metadata.back()!='\n')metadata+='\n';

  std::filesystem::create_directories(directory);
  auto oldest=std::filesystem::file_time_type::max();slot=0;
  for(std::size_t i=0;i<FileCount;++i){auto p=directory/("runtime-"+std::to_string(i)+".csv");if(!std::filesystem::exists(p)){slot=i;break;}auto date=std::filesystem::last_write_time(p);if(date<oldest){oldest=date;slot=i;}}
  if(!openSlot()){fail();return false;}
  auto stall=directory/"long-stalls.csv";
  stallBytes=std::filesystem::exists(stall)?std::filesystem::file_size(stall):0;
  bool compatible=true;
  if(stallBytes){std::ifstream old(stall,std::ios::binary);std::string line;compatible=false;while(std::getline(old,line)){if(line.starts_with("#"))continue;if(!line.empty()&&line.back()=='\r')line.pop_back();compatible=line+"\n"==header();break;}}
  const bool reset=!compatible||stallBytes+metadata.size()+header().size()>=StallLimit;stalls.open(stall,std::ios::binary|(reset?std::ios::trunc:std::ios::app));if(reset)stallBytes=0;
  if(!stalls){fail();return false;}
  if(!stallBytes){stalls<<header();stallBytes=header().size();if(!compatible){const std::string resetRecord="# reset=incompatible_previous_schema; previous_stall_records_discarded\n";stalls<<resetRecord;stallBytes+=resetRecord.size();}}
  stalls<<metadata;stallBytes+=metadata.size();enabled=true;seconds=0;frames=0;return true;
 }catch(...){fail();return false;}
}
void SessionLog::record(const SessionFrame& f){
 if(!enabled)return;
 try{
  std::ostringstream s;s<<std::setprecision(9)<<frames++<<','<<std::chrono::duration<double>(std::chrono::steady_clock::now()-started).count()<<','<<f.rawInterval<<','<<f.activeInterval<<','<<f.x<<','<<f.y<<','<<f.z<<','<<f.view<<','<<f.width<<','<<f.height<<','<<f.toggles<<','<<f.coverage<<','<<f.prepared<<','<<f.fallback<<','<<f.draws<<','<<f.triangles<<','<<f.lightReads<<','<<f.lightRebuilds<<','<<f.roofPending<<','<<f.nativePending<<','<<f.farPending;
  for(auto value:f.stages)s<<','<<value;
  for(auto value:f.staticLight)s<<','<<value;
  for(auto value:f.motion)s<<','<<value;
  for(auto value:f.flight)s<<','<<value;
  s<<'\n';const auto line=s.str();buffer+=line;
  // Keep stalls even when display/physics sampling rejects a long interval.
  if(f.rawInterval>=.25||std::accumulate(f.stages.begin(),f.stages.end(),0.)>=250){stallBuffer+=line;}
  seconds+=std::max(0.,f.rawInterval);
  if(buffer.size()>=BufferLimit||stallBuffer.size()>=BufferLimit||seconds>=2){flush();seconds=0;}
 }catch(...){fail();}
}
void SessionLog::flush(){
 if(!enabled)return;
 try{
  if(bytes+buffer.size()>FileLimit){slot=(slot+1)%FileCount;if(!openSlot()){fail();return;}}
  output.write(buffer.data(),std::streamsize(buffer.size()));bytes+=buffer.size();buffer.clear();
  if(stallBytes+stallBuffer.size()>StallLimit){stalls.close();stalls.clear();stalls.open(directory/"long-stalls.csv",std::ios::binary|std::ios::trunc);stalls<<metadata<<header();stallBytes=metadata.size()+header().size();}
  stalls.write(stallBuffer.data(),std::streamsize(stallBuffer.size()));stallBytes+=stallBuffer.size();stallBuffer.clear();
  output.flush();stalls.flush();if(!output||!stalls)fail();
 }catch(...){fail();}
}
void SessionLog::close(){if(enabled){flush();enabled=false;}output.close();stalls.close();}
std::string sessionExecutableIdentity(const std::filesystem::path& input){
 try{
  auto path=std::filesystem::absolute(input);
#ifdef _WIN32
  std::array<wchar_t,32768> module{};const auto length=GetModuleFileNameW(nullptr,module.data(),DWORD(module.size()));if(length&&length<module.size())path=std::filesystem::path(std::wstring(module.data(),length));
#endif
  return path.string()+"; "+sessionFileSignature(path);
 }catch(...){return "unavailable";}
}
std::string sessionFileSignature(const std::filesystem::path& path){
 try{
  std::ifstream in(path,std::ios::binary);if(!in)return "unavailable";
  std::uint64_t hash=14695981039346656037ull;std::array<char,65536> data;
  while(in){in.read(data.data(),data.size());for(std::streamsize i=0;i<in.gcount();++i){hash^=static_cast<unsigned char>(data[i]);hash*=1099511628211ull;}}
  std::ostringstream s;s<<"bytes="<<std::filesystem::file_size(path)<<"; fnv1a64="<<std::hex<<hash;return s.str();
 }catch(...){return "unavailable";}
}
