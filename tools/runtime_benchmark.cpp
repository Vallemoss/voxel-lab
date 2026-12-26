// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "BuildInfo.hpp"
#include "render/VolumeRenderer.hpp"
#include "render/HorizonRenderer.hpp"
#include "render/FeatureRenderer.hpp"
#include "render/WaterEffectRenderer.hpp"
#include "render/SceneSpace.hpp"
#include "app/Camera.hpp"
#include "app/TerrainLoading.hpp"
#include <GLFW/glfw3.h>
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string_view>
#include <charconv>
#include <thread>
namespace {
using Clock=std::chrono::steady_clock;
double ms(Clock::time_point a,Clock::time_point b){return std::chrono::duration<double,std::milli>(b-a).count();}
struct CaptureTarget {
 GLuint framebuffer=0,color=0,depth=0;
 bool initialize(int width,int height){
  glGenFramebuffers(1,&framebuffer);glBindFramebuffer(GL_FRAMEBUFFER,framebuffer);
  glGenTextures(1,&color);glBindTexture(GL_TEXTURE_2D,color);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,color,0);
  glGenRenderbuffers(1,&depth);glBindRenderbuffer(GL_RENDERBUFFER,depth);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,width,height);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
  GLenum attachment=GL_COLOR_ATTACHMENT0;glDrawBuffers(1,&attachment);
  GLint actualWidth=0,actualHeight=0;glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_WIDTH,&actualWidth);glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_HEIGHT,&actualHeight);
  return actualWidth==width&&actualHeight==height&&glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE&&glGetError()==GL_NO_ERROR;
 }
 void release(){glBindFramebuffer(GL_FRAMEBUFFER,0);glDeleteRenderbuffers(1,&depth);glDeleteTextures(1,&color);glDeleteFramebuffers(1,&framebuffer);framebuffer=color=depth=0;}
};

struct Row {double frame,loading,volume,horizon,plants,water,draw,swap,gpu=-1;RenderCounters counters;std::size_t columns,farPending;double workerBuild=0;std::size_t workerJobs=0,staleJobs=0;};
struct Query {GLuint name=0;int row=-1;bool pending=false;};
}
int main(int argc,char** argv){
 if(argc<2||std::filesystem::exists(argv[1]))return 2;
 int radius=12,width=960,height=540,frames=480,plants=2,speed=8;bool moving=true,asyncHorizon=true,paced=false;
 for(int i=2;i<argc;++i){
  std::string_view arg=argv[i];if(arg=="--pace60"){paced=true;continue;}if(arg=="--static"){moving=false;continue;}if(arg=="--sync-horizon"){asyncHorizon=false;continue;}
  if(++i==argc)return 2;
  int value=0;std::string_view text=argv[i];auto parsed=std::from_chars(text.data(),text.data()+text.size(),value);if(parsed.ec!=std::errc{}||parsed.ptr!=text.data()+text.size())return 2;
  if(arg=="--speed")speed=value;else if(arg=="--radius")radius=value;else if(arg=="--width")width=value;else if(arg=="--height")height=value;else if(arg=="--frames")frames=value;else if(arg=="--plants")plants=value;else return 2;
 }
 if(speed<1||speed>16||!validViewDistance(radius)||width<320||width>3840||height<180||height>2160||frames<1||frames>3600||plants<0||plants>2)return 2;
 const std::filesystem::path root(argv[1]);assert(std::filesystem::create_directories(root));
 assert(glfwInit());glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 auto* window=glfwCreateWindow(320,180,"Natural runtime component capture",nullptr,nullptr);assert(window);glfwMakeContextCurrent(window);assert(gladLoadGL(glfwGetProcAddress));glfwSwapInterval(0);
 CaptureTarget target;assert(target.initialize(width,height));
 TerrainStream stream(terrainPreset(TerrainProfile::Natural,1337));PlayerBody body;assert(resetTerrainStream(stream,body)==StreamStatus::Updated);
 RendererState r;r.exactRadiusChunks=4;r.vegetationMode=VegetationQuality(plants);r.environment.effectsEnabled=true;assert(initializeRenderer(r,stream.regions.active));r.horizon.source=&stream.regions;
 TerrainLoading loading;CameraState camera;camera.yawDegrees=0;camera.pitchDegrees=-12;
 auto eyeAt=[&](double x){int y=0;for(int dz=-1;dz<=1;++dz)for(int dx=-1;dx<=1;++dx){int top=0;assert(sampleTerrainHeight(stream.regions.settings,int(std::floor(x+.5))+dx,dz,top));y=std::max(y,top);}return std::array<double,3>{x,y+3.,0};};
 const auto startEye=eyeAt(0);
 for(int i=0;i<128&&!volumeWindowReady(r,stream.center);++i)assert(updateVolumeRenderer(r,stream.regions,stream.center,startEye,64));
 assert(volumeWindowReady(r,stream.center));
 for(int i=0;i<20000;++i){assert(updateHorizonRenderer(r,stream.regions.settings,stream.center,startEye,radius,64));if(r.horizon.cursor==r.horizon.queue.size())break;}
 assert(r.horizon.coverage==radius);
 r.asyncHorizonEnabled=asyncHorizon;
 std::array<Query,8> queries{};for(auto& q:queries)glGenQueries(1,&q.name);
 std::vector<Row> rows;rows.reserve(frames);
 auto collect=[&](bool blocking){for(auto& q:queries)if(q.pending){
  GLuint available=GL_FALSE;if(!blocking)glGetQueryObjectuiv(q.name,GL_QUERY_RESULT_AVAILABLE,&available);
  if(blocking||available){GLuint64 ns=0;glGetQueryObjectui64v(q.name,GL_QUERY_RESULT,&ns);if(q.row>=0)rows.at(q.row).gpu=double(ns)/1e6;q.pending=false;}
 }};
 for(int f=-32;f<frames;++f){
  glfwPollEvents();collect(false);auto a=Clock::now();
  double x=moving&&f>=0?double(f)/60*speed:0;auto eye=eyeAt(x);body.feet={eye[0],eye[1]-body.eyeHeight,eye[2]};
  auto status=advanceTerrainLoading(loading,stream,r,body);if(status!=StreamStatus::Stable&&status!=StreamStatus::Preparing&&status!=StreamStatus::Ready&&status!=StreamStatus::Updated)std::cerr<<"ROUTE_STATUS "<<int(status)<<" frame "<<f<<" x "<<x<<" y "<<eye[1]<<"\n";assert(status==StreamStatus::Stable||status==StreamStatus::Preparing||status==StreamStatus::Ready||status==StreamStatus::Updated);
  auto b=Clock::now();assert(updateVolumeRenderer(r,stream.regions,stream.center,eye,NativeLiveSliceBudget,NativeLiveBudgetMilliseconds));auto c=Clock::now();const auto workerStart=r.horizonWorkerBuildMilliseconds;const auto jobsStart=r.horizonCompletedJobs;const auto staleStart=r.horizonStaleJobs;
  assert(updateHorizonRenderer(r,stream.regions.settings,stream.center,eye,radius,horizonWorkBudget(r.horizon,loading.job.has_value()),1./60));auto d=Clock::now();
  assert(updateSurfaceFeatures(r,stream.regions,eye));auto e=Clock::now();assert(updateWaterEffects(r,stream.regions.active,eye));auto g=Clock::now();
  auto render=worldToRenderPoint(eye);camera.position={float(render[0]),float(render[1]),float(render[2])};r.animationSeconds=(f+32)/60.;
  Query* ticket=nullptr;for(auto& q:queries)if(!q.pending){ticket=&q;break;}
  if(ticket)glBeginQuery(GL_TIME_ELAPSED,ticket->name);
  auto counts=drawFrame(r,camera,{},width,height);
  if(ticket){glEndQuery(GL_TIME_ELAPSED);ticket->pending=true;ticket->row=f<0?-1:int(rows.size());}
  auto h=Clock::now();glfwSwapBuffers(window);auto end=Clock::now();
  if(f>=0){rows.push_back({ms(a,end),ms(a,b),ms(b,c),ms(c,d),ms(d,e),ms(e,g),ms(g,h),ms(h,end),-1,counts,r.volumeColumns.size(),r.horizon.queue.size()-r.horizon.cursor});rows.back().workerBuild=r.horizonWorkerBuildMilliseconds-workerStart;rows.back().workerJobs=r.horizonCompletedJobs-jobsStart;rows.back().staleJobs=r.horizonStaleJobs-staleStart;}
  assert(glGetError()==GL_NO_ERROR);
  if(paced)std::this_thread::sleep_until(a+std::chrono::microseconds(16667));
 }
 collect(true);for(auto& q:queries)glDeleteQueries(1,&q.name);
 std::ofstream csv(root/"frames.csv");csv<<"frame,frame_ms,loading_ms,volume_ms,horizon_ms,plants_ms,water_ms,draw_ms,swap_ms,gpu_ms,draws,triangles,columns,far_pending,worker_build_ms,worker_jobs,stale_jobs\n";
 for(std::size_t i=0;i<rows.size();++i){auto& x=rows[i];csv<<i<<','<<x.frame<<','<<x.loading<<','<<x.volume<<','<<x.horizon<<','<<x.plants<<','<<x.water<<','<<x.draw<<','<<x.swap<<',';if(x.gpu>=0)csv<<x.gpu;csv<<','<<x.counters.drawCalls<<','<<submittedTriangles(x.counters)<<','<<x.columns<<','<<x.farPending<<','<<x.workerBuild<<','<<x.workerJobs<<','<<x.staleJobs<<'\n';}
 std::ofstream meta(root/"metadata.txt");meta<<"revision="<<VoxelSourceRevisionAtConfigure<<"\nstate="<<VoxelSourceTreeAtConfigure<<"\nbuild="<<VoxelBuildConfiguration<<"\nrenderer="<<glGetString(GL_RENDERER)<<"\nrender_target=offscreen_rgba8_depth24\nwindow=320x180\nwidth="<<width<<"\nheight="<<height<<"\nradius="<<radius<<"\npaced="<<paced<<"\nasync_horizon="<<asyncHorizon<<"\nplants="<<plants<<"\nframes="<<frames<<"\nmoving="<<moving<<"\nroute_speed="<<speed<<"\nscope=offscreen natural camera survey; all visual updates and physical streaming; no player physics or overlay; asynchronous GPU queries; requested swap 0\n";
 loading.cancel();shutdownRenderer(r);target.release();glfwDestroyWindow(window);glfwTerminate();std::cout<<"RUNTIME_CAPTURE "<<frames<<" frames radius="<<radius<<" moving="<<moving<<'\n';
}
