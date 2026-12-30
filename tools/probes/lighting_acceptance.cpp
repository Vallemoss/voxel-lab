// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.
// Common external harness: linked to clean historical/current engine objects.
#include "render/Renderer.hpp"
#if __has_include("render/lighting/LocalLighting.hpp")
#include "render/lighting/LocalLighting.hpp"
#include "render/torch/TorchRenderer.hpp"
#else
// The same comparison fixture also targets the pre-3.191 renderer layout.
#include "render/LocalLighting.hpp"
#include "render/TorchRenderer.hpp"
#endif
#include "render/SceneSpace.hpp"
#include "app/Camera.hpp"
#include <GLFW/glfw3.h>
#include <chrono>
#include <fstream>
#include <filesystem>
#include <iostream>
using Clock=std::chrono::steady_clock;
int main(int argc,char** argv){
 if(argc!=2||std::filesystem::exists(argv[1]))return 2;
 const std::filesystem::path output(argv[1]);std::filesystem::create_directories(output);
 if(!glfwInit())return 3;
 glfwWindowHint(GLFW_VISIBLE,0);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 auto* window=glfwCreateWindow(960,540,"Lighting acceptance",nullptr,nullptr);if(!window)return 4;glfwMakeContextCurrent(window);if(!gladLoadGL(glfwGetProcAddress))return 5;glfwSwapInterval(0);
 std::ofstream metadata(output/"environment.txt");metadata<<"renderer="<<glGetString(GL_RENDERER)<<"\ndriver="<<glGetString(GL_VERSION)<<"\nresolution=960x540\nfov=45\nphase=.5\nseed=1337\nvsync=0\nGPUscope=blocking elapsed query excludes CPUfield; effects modes include torch pass\n";
 std::ofstream cpu(output/"cpu.csv");cpu<<"residency,mode,sample,host_ms,column_reads,rebuilds\n";
 TerrainRegionSet terrain(terrainPreset(TerrainProfile::Natural,1337));int height=0;sampleTerrainHeight(terrain.settings,0,0,height);RendererState passive;
 for(bool resident:{false,true}){
  if(resident){int cy=splitChunkPosition(splitBlockPosition({0,height+2,0}).chunk).region.y;for(int y=cy-1;y<=cy;++y)for(int z=-1;z<=0;++z)for(int x=-1;x<=0;++x)if(activateTerrainRegion(terrain,{x,y,z})!=TerrainRegionStatus::Generated)return 6;}
  for(const char* mode:{"cold","full","column","move","held","idle"}){
   LocalLighting light;std::array<double,3> eye{0,double(height+2),0};
   if(std::string(mode)!="cold"&&!light.update(passive,terrain.active,&terrain,eye,true,true))return 7;
   for(int i=0;i<(std::string(mode)=="cold"?3:32);++i){
    const auto reads=light.columnReads,rebuilds=light.rebuilds;
    const std::string name(mode);if(name=="cold")light.invalidateAll();if(name=="full")light.invalidateAll();if(name=="column")light.invalidate({0,height,0});if(name=="move")eye[0]=(i%2)*4.;if(name=="held")eye[0]=(i%2)*1.;
    const auto begin=Clock::now();if(!light.update(passive,terrain.active,&terrain,eye,true,name=="cold"||name=="full"||name=="column"))return 8;
    cpu<<(resident?"resident":"unallocated")<<','<<mode<<','<<i<<','<<std::chrono::duration<double,std::milli>(Clock::now()-begin).count()<<','<<light.columnReads-reads<<','<<light.rebuilds-rebuilds<<'\n';
    if(name=="cold")light.release();
   }light.release();
  }
 }
 TerrainRegionSet fixture;auto& world=fixture.active;ensureRegion(world,{0,0,0});for(int y=2;y<=10;++y)for(int z=4;z<=12;++z)for(int x=4;x<=12;++x)if(y==2||y==10||x==4||x==12||z==4||z==12)setBlock(world,x,y,z,BlockType::Stone);
 RendererState r;r.environment.effectsEnabled=true;r.environment.skyEnabled=false;r.environment.fogEnabled=false;r.environment.clock.phase=.5;
#ifdef ACCEPTANCE_CURRENT
 r.environment.caveVisibility=0;
#endif
 if(!initializeRenderer(r,world))return 9;
 CameraState camera;auto eye=worldToRenderPoint({8,5,9});camera.position={eye[0],eye[1],eye[2]};camera.yawDegrees=-100;camera.pitchDegrees=-8;
 LocalLighting light;if(!light.update(r,world,&fixture,{8,5,9},false,true))return 10;TorchRenderer torches;if(!torches.initialize())return 11;
 std::ofstream gpu(output/"gpu.csv");gpu<<"mode,sample,gpu_ms,host_ms,draws,triangles,smoke_particles,smoke_sources\n";GLuint query=0;glGenQueries(1,&query);
 for(int mode=0;mode<6;++mode){
  const char* names[]{"terrain_legacy","terrain_occluded","terrain_transition","effects_held","effects_one","effects_many"};
  for(int z=5;z<=8;++z)for(int x=5;x<=8;++x)setBlock(world,x,3,z,mode==5||(mode==4&&x==5&&z==5)?BlockType::Torch:BlockType::Air);
  if(!torches.rebuild(world))return 12;
  r.occlusionReady=mode!=0;
#ifdef ACCEPTANCE_CURRENT
  r.previousLightTexture=r.localLightTexture;r.previousLightMinimum=r.localLightMinimum;r.skyTransition=mode==2?.5f:1;
#endif
  for(int sample=-16;sample<160;++sample){glBeginQuery(GL_TIME_ELAPSED,query);const auto begin=Clock::now();auto counters=drawFrame(r,camera,{},960,540);if(mode>=3)torches.draw(camera,960,540,mode==3,2.1,counters,&r);glEndQuery(GL_TIME_ELAPSED);const double host=std::chrono::duration<double,std::milli>(Clock::now()-begin).count();GLuint64 ns=0;glGetQueryObjectui64v(query,GL_QUERY_RESULT,&ns);
   unsigned particles=0,sources=0;
#ifdef ACCEPTANCE_CURRENT
   particles=torches.lastSmokeParticles();sources=torches.lastSmokeSources();
#endif
   if(sample>=0)gpu<<names[mode]<<','<<sample<<','<<double(ns)/1e6<<','<<host<<','<<counters.drawCalls<<','<<submittedTriangles(counters)<<','<<particles<<','<<sources<<'\n';
  }
 }
 glDeleteQueries(1,&query);torches.release();light.release();shutdownRenderer(r);int error=glGetError();glfwDestroyWindow(window);glfwTerminate();return error?13:0;
}
