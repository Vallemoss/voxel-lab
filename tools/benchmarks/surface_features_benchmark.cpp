// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "BuildInfo.hpp"
#include "render/streaming/VolumeRenderer.hpp"
#include "render/vegetation/FeatureRenderer.hpp"
#include "render/water/WaterEffectRenderer.hpp"
#include "render/SceneSpace.hpp"
#include "app/Camera.hpp"
#include "terrain/TerrainStream.hpp"
#include <GLFW/glfw3.h>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <cassert>
#include <iostream>
#include <cstring>
namespace {
using Clock=std::chrono::steady_clock;
double ms(Clock::time_point start){return std::chrono::duration<double,std::milli>(Clock::now()-start).count();}
std::vector<unsigned char> pixels(){std::vector<unsigned char> result(960*540*4);glReadBuffer(GL_BACK);glReadPixels(0,0,960,540,GL_RGBA,GL_UNSIGNED_BYTE,result.data());return result;}
void save(const std::filesystem::path& file,const std::vector<unsigned char>& p){std::ofstream out(file,std::ios::binary);out.write(reinterpret_cast<const char*>(p.data()),p.size());assert(out);}
}
int main(int argc,char** argv){
 if((argc!=2&&argc!=3)||std::filesystem::exists(argv[1]))return 2;
 const bool smoke=argc==3&&std::string_view(argv[2])=="--smoke";if(argc==3&&!smoke)return 2;
 const std::filesystem::path root(argv[1]);assert(std::filesystem::create_directories(root));
 assert(glfwInit());glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 auto* window=glfwCreateWindow(960,540,"Surface feature integration benchmark",nullptr,nullptr);assert(window);glfwMakeContextCurrent(window);assert(gladLoadGL(glfwGetProcAddress));glfwSwapInterval(0);
 TerrainStream stream(TerrainSettings{1337,0,0,TerrainProfile::Reaches});PlayerBody player;assert(resetTerrainStream(stream,player)==StreamStatus::Updated);auto& world=stream.regions.active;
 for(int z=-3;z<=3;++z)for(int x=4;x<=10;++x)assert(setBlock(world,x,0,z,BlockType::Water));
 for(int y=1;y<=6;++y)assert(setBlock(world,7,y,0,BlockType::Water));
 for(int z=-3;z<=3;++z)for(int x=-10;x<=-5;++x)assert(setBlock(world,x,0,z,BlockType::Lava));
 // Controlled material fixtures and an unmodified grassy support surface.
 for(auto [x,type]:std::array<std::pair<int,BlockType>,3>{{{-3,BlockType::Stone},{-2,BlockType::Cobblestone},{-1,BlockType::OakPlanks}}})assert(setBlock(world,x,1,-5,type));
 const std::array<double,3> eye{14,10,18};auto renderEye=worldToRenderPoint(eye);CameraState camera;camera.position={float(renderEye[0]),float(renderEye[1]),float(renderEye[2])};
 auto target=worldToRenderPoint({0,1,0});auto direction=glm::normalize(glm::vec3(target[0],target[1],target[2])-camera.position);camera.yawDegrees=glm::degrees(std::atan2(direction.z,direction.x));camera.pitchDegrees=glm::degrees(std::asin(direction.y));
 GLuint query;glGenQueries(1,&query);
 std::ofstream metadata(root/"metadata.txt");metadata<<"revision="<<VoxelSourceRevisionAtConfigure<<"\nstate="<<VoxelSourceTreeAtConfigure<<"\nbuild="<<VoxelBuildConfiguration<<"\nrenderer="<<glGetString(GL_RENDERER)<<"\nresolution=960x540\nswap_interval=0\nscope=hidden_serialized_gpu_queries\nfixture=flat Reaches 1337 with water/lava, waterfall and plants\n";
 std::ofstream rows(root/"frames.csv");rows<<"tier,vegetation,sample,host_ms,gpu_ms,draws,triangles,plant_instances,impact_instances\n";
 for(auto tier:{TextureQuality::Low,TextureQuality::Medium,TextureQuality::High}){
  RendererState r;r.textureQuality=tier;r.environment.effectsEnabled=true;r.environment.fogEnabled=false;r.environment.skyEnabled=true;r.environment.clock.running=false;r.environment.clock.phase=.45;
  auto started=Clock::now();assert(initializeRenderer(r,world));
  for(int n=0;n<32&&!volumeWindowReady(r,stream.center);++n)assert(updateVolumeRenderer(r,stream.regions,stream.center,eye,64));
  assert(volumeWindowReady(r,stream.center));metadata<<textureQualityName(tier)<<"_construction_ms="<<ms(started)<<'\n';
  r.vegetationMode=VegetationQuality::Volumetric;assert(updateSurfaceFeatures(r,stream.regions,eye));assert(updateWaterEffects(r,world,eye));assert(r.waterFx[0].instanceCount==1);
  std::size_t plants=0;for(auto& g:r.plants[1])plants+=g.instanceCount;assert(plants>0);
  std::vector<unsigned char> previous;
  for(unsigned mode=0;mode<3;++mode){
   r.vegetationMode=VegetationQuality(mode);r.animationSeconds=0;
   for(int i=0;i<(smoke?2:32);++i){drawFrame(r,camera,{},960,540);glfwSwapBuffers(window);}
   for(int i=0;i<(smoke?2:96);++i){
    r.animationSeconds=i/60.0;glBeginQuery(GL_TIME_ELAPSED,query);auto start=Clock::now();auto counters=drawFrame(r,camera,{},960,540);glEndQuery(GL_TIME_ELAPSED);auto host=ms(start);GLuint64 gpu=0;glGetQueryObjectui64v(query,GL_QUERY_RESULT,&gpu);
    rows<<textureQualityName(tier)<<','<<mode<<','<<i<<','<<host<<','<<double(gpu)/1e6<<','<<counters.drawCalls<<','<<submittedTriangles(counters)<<','<<(mode?plants:0)<<','<<r.waterFx[0].instanceCount<<'\n';
    glfwSwapBuffers(window);assert(glGetError()==GL_NO_ERROR);
   }
   r.animationSeconds=0;drawFrame(r,camera,{},960,540);auto current=pixels();save(root/(std::string(textureQualityName(tier))+"-"+std::to_string(mode)+".rgba"),current);
   if(!previous.empty())assert(previous!=current);
   previous=current;
  }
  drawFrame(r,camera,{},960,540);auto withEffects=pixels();
  r.waterEffectsReady=false;drawFrame(r,camera,{},960,540);assert(withEffects!=pixels());r.waterEffectsReady=true;
  r.vegetationMode=VegetationQuality::Off;r.debugMaterialOutput=true;drawFrame(r,camera,{},960,540);auto ids=pixels();bool water=false,lava=false;
  for(std::size_t i=0;i<ids.size();i+=4){water|=ids[i]==15&&ids[i+1]==0;lava|=ids[i]==16&&ids[i+1]==0;}assert(water&&lava);
  r.debugMaterialOutput=false;r.animationSeconds=0;drawFrame(r,camera,{},960,540);auto first=pixels();r.animationSeconds=.5;drawFrame(r,camera,{},960,540);assert(first!=pixels());
  assert(glGetError()==GL_NO_ERROR);shutdownRenderer(r);assert(glGetError()==GL_NO_ERROR);
 }
 glDeleteQueries(1,&query);rows.close();metadata.close();assert(rows&&metadata);glfwDestroyWindow(window);glfwTerminate();
 std::cout<<"Surface integration passed: tiers, 3D/flat/off, liquids, foam, animation and material IDs\n";
}
