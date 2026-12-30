// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.
#include "BuildInfo.hpp"
#include "render/Renderer.hpp"
#include "render/horizon/HorizonRenderer.hpp"
#include "render/streaming/VolumeRenderer.hpp"
#include "render/vegetation/FeatureRenderer.hpp"
#include "render/water/WaterEffectRenderer.hpp"
#include "render/lighting/LocalLighting.hpp"
#include "render/SceneSpace.hpp"
#include "app/Camera.hpp"
#include "terrain/GeologyFields.hpp"
#include "terrain/Drainage.hpp"
#include <GLFW/glfw3.h>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <cmath>
#include <string_view>
#include <charconv>
// Fixed, fully prepared geology scenes. GPU times are scoped draw observations,
// not interactive FPS; the synchronous query readback is outside the draw scope.
int main(int argc,char** argv){
 if((argc!=4&&argc!=5)||std::filesystem::exists(argv[1]))return 2;
 const bool refined=argc==5&&std::string_view(argv[4])=="geology-v2";if(argc==5&&!refined)return 2;
 const std::string_view scene=argv[2];int radius=0;std::string_view text=argv[3];
 auto parsed=std::from_chars(text.data(),text.data()+text.size(),radius);
 const bool spring=scene=="spring" && argc==4;
 if((!spring&&scene!="basin"&&scene!="ridge")||parsed.ec!=std::errc{}||parsed.ptr!=text.data()+text.size()||(radius!=12&&radius!=32))return 2;
 constexpr int width=1920,height=1080;constexpr std::uint32_t seed=1337;
 const auto settings=terrainPreset(spring?TerrainProfile::GeologyV5:refined?TerrainProfile::GeologyV2:TerrainProfile::Geology,seed);std::array<double,3> target{};
 std::array<double,3> springEye{};
 if(spring){
  const drainage::Network net(seed);
  const int z=net.streams[0].start;
  const double x=net.center(0,z), water=drainage::level(z);
  auto point=[&](double u,double y,double v){
   for(unsigned i=0;i<net.rotation;++i){double tmp=u;u=-v;v=tmp;}
   return std::array<double,3>{u,y,v};
  };
  target=point(x+2*std::sin(net.streams[0].phase),water+1,z-8);
  springEye=point(x+1,water+3,z+1);
 }else if(scene=="basin"){
  bool found=false;for(int z=0;z<8&&!found;++z)for(int x=0;x<8;++x){auto n=watershedNode(seed,x,z);if(n.terminal){target={double(n.x),double(n.waterY)+2,double(n.z)};found=true;break;}}assert(found);
 }else{
  int best=-1000;for(int z=-1024;z<=1024;z+=32)for(int x=-1024;x<=1024;x+=32){auto f=sampleGeologyFields(settings,x,z);if(f.height>best){best=f.height;target={double(x),double(f.height)+2,double(z)};}}
 }
 std::array<double,3> eye=scene=="basin"?std::array<double,3>{target[0]+32,target[1]+128,target[2]+32}:std::array<double,3>{target[0]+88,target[1]+64,target[2]+104};
 if(spring)eye=springEye;
 int ground=0;assert(sampleTerrainHeight(settings,int(eye[0]),int(eye[2]),ground));eye[1]=std::max(eye[1],double(ground)+(spring?2:24));
 TerrainRegionSet regions(settings);const auto address=splitChunkPosition(splitBlockPosition({int(std::floor(eye[0]+.5)),ground,int(std::floor(eye[2]+.5))}).chunk).region;
 GridPosition center{address.x,splitChunkPosition(splitBlockPosition({0,ground-16,0}).chunk).region.y,address.z};
 for(int z=center.z-1;z<=center.z;++z)for(int x=center.x-1;x<=center.x;++x)for(int y=center.y;y<=center.y+1;++y)assert(activateTerrainRegion(regions,{x,y,z})==TerrainRegionStatus::Generated);
 assert(glfwInit());glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 auto* window=glfwCreateWindow(320,180,"Geology scene probe",nullptr,nullptr);assert(window);glfwMakeContextCurrent(window);assert(gladLoadGL(glfwGetProcAddress));glfwSwapInterval(0);
 GLuint fbo=0,color=0,depth=0;glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);glGenTextures(1,&color);glBindTexture(GL_TEXTURE_2D,color);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,color,0);glGenRenderbuffers(1,&depth);glBindRenderbuffer(GL_RENDERBUFFER,depth);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,width,height);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);assert(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 GLint actualWidth=0,actualHeight=0;glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_WIDTH,&actualWidth);glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_HEIGHT,&actualHeight);assert(actualWidth==width&&actualHeight==height);
 RendererState r;r.exactRadiusChunks=4;r.vegetationMode=VegetationQuality::Volumetric;r.asyncHorizonEnabled=false;r.environment.effectsEnabled=true;r.environment.clock.phase=.45;
 assert(initializeRenderer(r,regions.active));r.horizon.source=&regions;r.horizon.exactVoxels=spring;
 for(int i=0;i<1024&&!volumeWindowReady(r,center);++i){assert(updateVolumeRenderer(r,regions,center,eye,64));}
 assert(volumeWindowReady(r,center));
 for(int i=0;i<10000;++i){assert(updateHorizonRenderer(r,settings,center,eye,radius,64,1));if(r.horizonCoverage.presented==radius)break;}assert(r.horizonCoverage.presented==radius);
 assert(updateSurfaceFeatures(r,regions,eye));assert(updateWaterEffects(r,regions.active,eye));LocalLighting light;assert(light.update(r,regions.active,&regions,eye,false,true));
 CameraState camera;const auto renderEye=worldToRenderPoint(eye);camera.position={float(renderEye[0]),float(renderEye[1]),float(renderEye[2])};const glm::vec3 direction=glm::normalize(glm::vec3(float(target[0]-eye[0]),float(target[1]-eye[1]),float(target[2]-eye[2])));camera.yawDegrees=glm::degrees(std::atan2(direction.z,direction.x));camera.pitchDegrees=glm::degrees(std::asin(direction.y));
 const std::filesystem::path root(argv[1]);assert(std::filesystem::create_directories(root));std::ofstream csv(root/"gpu.csv");csv<<"mode,sample,gpu_draw_ms,draws,triangles,presented\n";GLuint query=0;glGenQueries(1,&query);
 for(int mode=0;mode<3;++mode){const char* label=mode==0?"day_fog_off":mode==1?"day_fog_on":"night_fog_on";r.environment.fogEnabled=mode!=0;r.environment.clock.phase=mode==2?0:.45;
  for(int frame=0;frame<14;++frame){glBeginQuery(GL_TIME_ELAPSED,query);const auto counts=drawFrame(r,camera,{},width,height);glEndQuery(GL_TIME_ELAPSED);GLuint64 ns=0;glGetQueryObjectui64v(query,GL_QUERY_RESULT,&ns);assert(counts.drawCalls>0);if(frame>=2)csv<<label<<','<<frame-2<<','<<double(ns)/1e6<<','<<counts.drawCalls<<','<<submittedTriangles(counts)<<','<<counts.horizonCoverageChunks<<'\n';}
  std::vector<unsigned char> pixels(width*height*4);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());std::ofstream out(root/(std::string(label)+".rgba"),std::ios::binary);out.write(reinterpret_cast<char*>(pixels.data()),pixels.size());assert(out&&glGetError()==GL_NO_ERROR);
 }
 std::ofstream meta(root/"metadata.txt");meta<<"revision="<<VoxelSourceRevisionAtConfigure<<"\nstate="<<VoxelSourceTreeAtConfigure<<"\nbuild="<<VoxelBuildConfiguration<<"\nworld="<<terrainName(settings.profile)<<"\nprofile="<<unsigned(settings.profile)<<"\nseed="<<seed<<"\nscene="<<scene<<"\nradius="<<radius<<"\nwidth="<<width<<"\nheight="<<height<<"\nrender_target=offscreen_rgba8_depth24\nrow_origin=bottom_left\nrenderer="<<glGetString(GL_RENDERER)<<"\ndriver="<<glGetString(GL_VERSION)<<"\neye="<<eye[0]<<','<<eye[1]<<','<<eye[2]<<"\ntarget="<<target[0]<<','<<target[1]<<','<<target[2]<<"\nfog_policy=resident_compatible_v2\npresented="<<r.horizonCoverage.presented<<"\nscope=fully prepared static geology scenes; synchronous loading roof, no events or movement; existing Low artwork; GPU draw observations exclude world preparation, CPU update and readback; no hotbar, statistics or player physics\n";
 glDeleteQueries(1,&query);light.release();shutdownRenderer(r);glDeleteFramebuffers(1,&fbo);glDeleteTextures(1,&color);glDeleteRenderbuffers(1,&depth);glfwDestroyWindow(window);glfwTerminate();std::cout<<terrainName(settings.profile)<<" "<<scene<<" radius"<<radius<<" actual1920x1080 passed\n";
}
