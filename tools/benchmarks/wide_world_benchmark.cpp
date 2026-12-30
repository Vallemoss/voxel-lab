// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "BuildInfo.hpp"
#include "render/Renderer.hpp"
#include "render/horizon/HorizonRenderer.hpp"
#include "render/SceneSpace.hpp"
#include "app/Camera.hpp"
#include "terrain/TerrainStream.hpp"
#include <GLFW/glfw3.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <chrono>
#include <iomanip>
#include <cassert>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#endif
namespace {
using Clock=std::chrono::steady_clock;
double milliseconds(Clock::time_point start){return std::chrono::duration<double,std::milli>(Clock::now()-start).count();}
std::array<std::size_t,2> memory(){
#ifdef _WIN32
 PROCESS_MEMORY_COUNTERS_EX m{};m.cb=sizeof(m);
 if(GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&m),sizeof(m)))return {m.WorkingSetSize,m.PrivateUsage};
#endif
 return {};
}
}
int main(int argc,char** argv){
 if(argc<2||argc>4||std::filesystem::exists(argv[1]))return 2;
 const std::string policy=argc>=3?argv[2]:"adaptive",profileName=argc>=4?argv[3]:"wilds";
 if(policy!="fixed4"&&policy!="adaptive")return 2;
 const auto profile=profileName=="reaches"?TerrainProfile::Reaches:profileName=="wilds"?TerrainProfile::Wilds:
     profileName=="plains"?TerrainProfile::Plains:TerrainProfile::Highlands;
 if(profileName!="reaches"&&profileName!="wilds"&&profileName!="plains"&&profileName!="highlands")return 2;
 assert(std::filesystem::create_directories(argv[1]));const std::filesystem::path root(argv[1]);
 assert(glfwInit());glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);glfwWindowHint(GLFW_DEPTH_BITS,24);
 auto* window=glfwCreateWindow(960,540,"Voxel Lab wide-world capture",nullptr,nullptr);assert(window);
 glfwMakeContextCurrent(window);assert(gladLoadGL(glfwGetProcAddress));glfwSwapInterval(0);
 int width=0,height=0;glfwGetFramebufferSize(window,&width,&height);assert(width==960&&height==540);
 std::ofstream metadata(root/"metadata.txt");
 metadata<<"revision="<<VoxelSourceRevisionAtConfigure<<"\nstate="<<VoxelSourceTreeAtConfigure<<"\nbuild="<<VoxelBuildConfiguration<<"\nrenderer="<<glGetString(GL_RENDERER)<<"\nversion="<<glGetString(GL_VERSION)<<"\nprofile="<<static_cast<unsigned>(profile)<<"\npolicy="<<policy<<"\nseed=1337\nresolution=960x540\ntextures=low16\nswap_interval=0\nscope=hidden_synchronous_gpu_query\n";
 metadata.close();assert(metadata);
 auto settings=terrainPreset(profile,1337);TerrainStream stream(settings);PlayerBody player;
 assert(resetTerrainStream(stream,player)==StreamStatus::Updated);
 CameraState camera;auto worldEye=player.feet;worldEye[1]+=48;
 auto eye=worldToRenderPoint(worldEye);camera.position={float(eye[0]),float(eye[1]),float(eye[2])};camera.yawDegrees=-45;camera.pitchDegrees=-18;
 std::ofstream loading(root/"loading.csv"),frames(root/"frames.csv"),summary(root/"summary.csv"),movement(root/"movement.csv");
 loading<<"radius,step,update_ms,generated,pending,coverage\n";
 frames<<"radius,sample,host_submit_ms,gpu_ms,synchronous_frame_ms,draws,far_tiles,triangles,near_blocks\n";
 summary<<"radius,tiles,cpu_payload_bytes,gpu_payload_bytes,working_set_bytes,private_bytes,loading_steps,loading_update_ms\n";
 movement<<"radius,shift,updates,update_ms,tiles\n";
 for(int radius:{12,20,32}){
  RendererState r;assert(initializeRenderer(r,stream.regions.active));r.horizon.source=&stream.regions;r.environment.effectsEnabled=true;r.environment.clock.phase=0.45;
  double totalLoad=0;int step=0;
  do{
   auto start=Clock::now();auto serial=r.horizon.serial;
   assert(updateHorizonRenderer(r,settings,stream.center,worldEye,radius,policy=="fixed4"?4:horizonWorkBudget(r.horizon),1.0/60));
   auto elapsed=milliseconds(start);totalLoad+=elapsed;
   loading<<radius<<','<<step++<<','<<elapsed<<','<<r.horizon.serial-serial<<','<<r.horizon.queue.size()-r.horizon.cursor<<','<<r.horizon.coverage<<'\n';
   assert(step<5000&&r.horizon.tiles.size()<=std::size_t((2*radius+1)*(2*radius+1)));
  }while(r.horizon.cursor<r.horizon.queue.size());
  assert(r.horizon.coverage==radius&&r.horizon.tiles.size()==std::size_t((2*radius+1)*(2*radius+1)));
  // Normalize fog easing after unequal loading step counts before image/timing comparison.
  r.horizonFogEnd=float((radius-2)*16);
  assert(updateHorizonRenderer(r,settings,stream.center,worldEye,radius,4,0.0));
  for(int i=0;i<120;++i){assert(updateHorizonRenderer(r,settings,stream.center,worldEye,radius,policy=="fixed4"?4:horizonWorkBudget(r.horizon),1.0/60));drawFrame(r,camera,{},width,height);glfwSwapBuffers(window);}
  GLuint query=0;glGenQueries(1,&query);
  RenderCounters counters;
  for(int sample=0;sample<240;++sample){
   auto start=Clock::now();glBeginQuery(GL_TIME_ELAPSED,query);
   auto submit=Clock::now();counters=drawFrame(r,camera,{},width,height);glEndQuery(GL_TIME_ELAPSED);
   const double host=milliseconds(submit);GLuint64 gpu=0;glGetQueryObjectui64v(query,GL_QUERY_RESULT,&gpu);
   glfwSwapBuffers(window);const double synchronous=milliseconds(start);
   frames<<radius<<','<<sample<<','<<host<<','<<double(gpu)/1e6<<','<<synchronous<<','<<counters.drawCalls<<','<<counters.horizonTilesSubmitted<<','<<submittedTriangles(counters)<<','<<counters.blocksSubmitted<<'\n';
   assert(counters.horizonTilesSubmitted>0&&glGetError()==GL_NO_ERROR);
  }
  glDeleteQueries(1,&query);
  drawFrame(r,camera,{},width,height);std::vector<unsigned char> pixels(width*height*4);
  glReadBuffer(GL_BACK);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
  std::ofstream picture(root/("view"+std::to_string(radius)+".rgba"),std::ios::binary);picture.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());picture.close();assert(picture);
  auto mem=memory();summary<<radius<<','<<r.horizon.tiles.size()<<','<<horizonPayloadBytes(r.horizon)<<','<<counters.horizonGpuBytes<<','<<mem[0]<<','<<mem[1]<<','<<step<<','<<totalLoad<<'\n';
  // Exercise cancellation and eviction at both ends of the requested window.
  for(int shift=1;shift<=4;++shift){
   auto moved=worldEye;moved[0]+=shift*16;int updates=0;double total=0;
   do{auto start=Clock::now();assert(updateHorizonRenderer(r,settings,stream.center,moved,radius,policy=="fixed4"?4:horizonWorkBudget(r.horizon),1.0/60));total+=milliseconds(start);++updates;assert(updates<5000);}while(r.horizon.cursor<r.horizon.queue.size());
   assert(r.horizon.tiles.size()==std::size_t((2*radius+1)*(2*radius+1)));
   assert(r.horizonMeshes.size()==r.horizon.tiles.size());
   movement<<radius<<','<<shift<<','<<updates<<','<<total<<','<<r.horizon.tiles.size()<<'\n';
  }
  shutdownRenderer(r);assert(r.horizonMeshes.empty()&&glGetError()==GL_NO_ERROR);
 }
 loading.close();frames.close();summary.close();movement.close();assert(loading&&frames&&summary&&movement);
 glfwDestroyWindow(window);glfwTerminate();std::cout<<"Wide-world capture passed\n";
}
