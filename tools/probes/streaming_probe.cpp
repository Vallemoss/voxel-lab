// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "BuildInfo.hpp"
#include "render/streaming/VolumeRenderer.hpp"
#include "render/horizon/HorizonRenderer.hpp"
#include "render/SceneSpace.hpp"
#include "render/materials/BlockMaterials.hpp"
#include "render/vegetation/FeatureRenderer.hpp"
#include "app/Camera.hpp"
#include "terrain/TerrainStream.hpp"
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <GLFW/glfw3.h>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <cassert>
#include <iostream>
#include <string_view>
#include <thread>
namespace {
using Clock=std::chrono::steady_clock;
double ms(Clock::time_point start){return std::chrono::duration<double,std::milli>(Clock::now()-start).count();}
struct Reference {int material=0;double distance=0;GridPosition block{};};
Reference reference(const TerrainRegionSet& source,const std::array<double,3>& eye,const glm::vec3& ray){
 TerrainVisualCache cache;Chunk chunk;GridPosition previous{int(std::floor(eye[0]+.5)),int(std::floor(eye[1]+.5)),int(std::floor(eye[2]+.5))};
 for(double t=.01;t<220;t+=.025){
  GridPosition p{int(std::floor(eye[0]+ray.x*t+.5)),int(std::floor(eye[1]+ray.y*t+.5)),int(std::floor(eye[2]+ray.z*t+.5))};
  if(samePosition(previous,p))continue;
  auto address=splitBlockPosition(p);
  if(!readTerrainVisualChunk(source,address.chunk,chunk,&cache))return {-1,t,p};
  auto type=getChunkBlock(chunk,address.local.x,address.local.y,address.local.z);
  if(isOpaqueFullCube(type)){
   unsigned n=p.x>previous.x?1:p.x<previous.x?0:p.y>previous.y?3:p.y<previous.y?2:p.z>previous.z?5:4;
   return {int(blockFaceLayer(type,n))+1,t,p};
  }
  previous=p;
 }
 return {};
}
void pose(CameraState& camera,const std::array<double,3>& eye,float pitch,float yaw=0){
 auto p=worldToRenderPoint(eye);camera.position={float(p[0]),float(p[1]),float(p[2])};camera.pitchDegrees=pitch;camera.yawDegrees=yaw;
}
struct Result {int expected=0,actual=0;double distance=0,error=0,gpu=0;RenderCounters counters;bool native=false;};
Result measure(RendererState& r,CameraState& camera,const TerrainRegionSet& source,const std::array<double,3>& eye,GLuint query,int pixelX=160,int pixelY=90){
 auto forward=cameraForward(camera);
 auto projection=glm::perspectiveRH_NO(glm::radians(r.verticalFovDegrees),320.f/180.f,r.nearPlane,r.farPlane);
 auto inverse=glm::inverse(projection*glm::lookAtRH(camera.position,camera.position+forward,camera.worldUp));
 float px=((pixelX+.5f)/320)*2-1,py=((pixelY+.5f)/180)*2-1;
 auto far=inverse*glm::vec4(px,py,1,1);auto ray=glm::normalize(glm::vec3(far)/far.w-camera.position);
 auto truth=reference(source,eye,ray);
 glBeginQuery(GL_TIME_ELAPSED,query);auto counters=drawFrame(r,camera,{},320,180);glEndQuery(GL_TIME_ELAPSED);
 GLuint64 gpu=0;glGetQueryObjectui64v(query,GL_QUERY_RESULT,&gpu);
 std::array<unsigned char,4> pixel{};float depth=1;
 glReadPixels(pixelX,pixelY,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel.data());glReadPixels(pixelX,pixelY,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);
 auto point=inverse*glm::vec4(px,py,depth*2-1,1);double distance=glm::length(glm::vec3(point)/point.w-camera.position);
 auto key=splitBlockPosition(truth.block).chunk;
 assert(glGetError()==GL_NO_ERROR);
 return {truth.material,int(pixel[0]),truth.distance,std::abs(distance-truth.distance),double(gpu)/1e6,counters,r.volumeColumns.contains({key.x,key.z})};
}
bool correct(const Result& r){return r.expected>0&&r.actual==r.expected&&r.error<=(r.native?.1:8.1);}
void settle(RendererState& r,const TerrainRegionSet& source,GridPosition center,const std::array<double,3>& eye){
 for(int i=0;i<128;++i){assert(updateVolumeRenderer(r,source,center,eye,64));if(volumeWindowReady(r,center))break;}
 assert(volumeWindowReady(r,center));
 for(int i=0;i<5000;++i){assert(updateHorizonRenderer(r,source.settings,center,eye,12,64));if(r.horizon.cursor==r.horizon.queue.size())break;}
 assert(r.horizon.coverage==12);
}
void frame(const std::filesystem::path& path,RendererState& r,CameraState& camera){
 r.debugMaterialOutput=false;drawFrame(r,camera,{},320,180);std::vector<unsigned char> pixels(320*180*4);
 glReadPixels(0,0,320,180,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());std::ofstream file(path,std::ios::binary);file.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());assert(file);r.debugMaterialOutput=true;
}
}
int main(int argc,char** argv){
 if((argc!=2&&argc!=3)||std::filesystem::exists(argv[1]))return 2;
 bool live=argc==3&&std::string_view(argv[2])=="--live",require=live||(argc==3&&std::string_view(argv[2])=="--require-correct");if(argc==3&&!require)return 2;
 const std::filesystem::path root(argv[1]);assert(std::filesystem::create_directories(root));
 assert(glfwInit());glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);glfwWindowHint(GLFW_DEPTH_BITS,24);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 auto* window=glfwCreateWindow(320,180,"Streaming depth and material acceptance",nullptr,nullptr);assert(window);glfwMakeContextCurrent(window);assert(gladLoadGL(glfwGetProcAddress));glfwSwapInterval(0);
 TerrainSettings settings{1337,0,0,TerrainProfile::Reaches};TerrainRegionSet source(settings);
 for(int y:{-3,-2})for(int z:{-1,0})for(int x:{-1,0})assert(activateTerrainRegion(source,{x,y,z})==TerrainRegionStatus::Generated);
 for(int y=-95;y<=-33;++y)for(int z=-32;z<32;++z)for(int x=-32;x<32;++x)assert(setBlock(source.active,x,y,z,BlockType::Air));
 for(int y:{-3,-2})for(int z:{-1,0})for(int x:{1,2,3})source.inactive.emplace(RegionKey{x,y,z},Region{{x,y,z}});
 RendererState r;r.exactRadiusChunks=4;assert(initializeRenderer(r,source.active));r.debugMaterialOutput=true;r.horizon.source=&source;
 CameraState camera;GLuint query;glGenQueries(1,&query);
 int mismatches=0,poses=0,coverageFailures=0,farDifferences=0;
 std::ofstream rows(root/"rays.csv");rows<<"x,y,pitch,reference_material,gpu_material,reference_distance,distance_error,native,load_ms,gpu_ms,draws,triangles,columns\n";
 for(double x:{0.,15.,24.,31.})for(double y:{-80.,-64.})for(float pitch:{30.f,60.f,89.99f}){
  std::array<double,3> eye{x,y,0};auto start=Clock::now();settle(r,source,{0,-3,0},eye);double load=ms(start);pose(camera,eye,pitch);
  auto result=measure(r,camera,source,eye,query);assert(result.expected==4);mismatches+=!correct(result);++poses;
  rows<<x<<','<<y<<','<<pitch<<','<<result.expected<<','<<result.actual<<','<<result.distance<<','<<result.error<<','<<result.native<<','<<load<<','<<result.gpu<<','<<result.counters.drawCalls<<','<<submittedTriangles(result.counters)<<','<<r.volumeColumns.size()<<'\n';
  for(int py:{30,90,150})for(int px:{40,160,280}){
   auto probe=measure(r,camera,source,eye,query,px,py);
   if(probe.native){mismatches+=!correct(probe);++poses;}else farDifferences+=!correct(probe);
  }
 }
 frame(root/"cave.rgba",r,camera);
 std::ofstream route(root/"route.csv");route<<"frame,x,update_ms,coverage_ready,ray_ok,gpu_ms,columns\n";
 if(live){
  settle(r,source,{0,-3,0},{0,-64,0});
  r.asyncHorizonEnabled=true;
  for(int i=0;i<=360;++i){
   std::array<double,3> eye{i/6.0,-64,0};auto start=Clock::now();assert(updateVolumeRenderer(r,source,{0,-3,0},eye,NativeLiveSliceBudget,NativeLiveBudgetMilliseconds));assert(updateHorizonRenderer(r,settings,{0,-3,0},eye,12,4));double update=ms(start);
   auto chunk=splitBlockPosition({int(std::floor(eye[0]+.5)),-64,0}).chunk;bool ready=true;
   for(int z=-1;z<=1;++z)for(int x=-1;x<=1;++x)ready&=r.volumeColumns.contains({chunk.x+x,chunk.z+z});
   coverageFailures+=!ready;
   if(i%8==0){pose(camera,eye,60);auto result=measure(r,camera,source,eye,query);mismatches+=!correct(result);++poses;route<<i<<','<<eye[0]<<','<<update<<','<<ready<<','<<correct(result)<<','<<result.gpu<<','<<r.volumeColumns.size()<<'\n';}
  }
 }
 shutdownRenderer(r);
 // A far voxel immediately outside a known-Air window must retain its boundary face.
 RendererState fallback;assert(initializeRenderer(fallback,source.active));fallback.debugMaterialOutput=true;fallback.horizon.source=&source;
 for(int i=0;i<5000;++i){assert(updateHorizonRenderer(fallback,settings,{0,-3,0},{0,-64,0},12,64));if(fallback.horizon.cursor==fallback.horizon.queue.size())break;}
 pose(camera,{0,-64,0},89.99f);auto boundary=measure(fallback,camera,source,{0,-64,0},query);mismatches+=!correct(boundary);++poses;
 frame(root/"boundary.rgba",fallback,camera);
 if(live){
  auto& region=source.inactive.at({2,-2,0});
  assert(setRegionBlock(region,70,-40,2,BlockType::Stone));invalidateHorizon(fallback.horizon,{70,-40,2});
  fallback.asyncHorizonEnabled=true;assert(updateHorizonRenderer(fallback,settings,{0,-3,0},{0,-64,0},12,4));
  assert(setRegionBlock(region,70,-39,2,BlockType::Stone));invalidateHorizon(fallback.horizon,{70,-39,2});
  for(int frame=0;frame<10000;++frame){
   assert(updateHorizonRenderer(fallback,settings,{0,-3,0},{0,-64,0},12,4));
   if(fallback.horizon.cursor==fallback.horizon.queue.size()&&fallback.horizon.dirty.empty()&&fallback.horizonWorker->outstanding()==0)break;
   std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  assert(fallback.horizon.cursor==fallback.horizon.queue.size()&&fallback.horizon.dirty.empty());
  assert(fallback.horizonStaleJobs>=1);
  auto expected=buildCaveHorizonMesh(settings,4,0,&source);const auto& actual=fallback.horizon.tiles.at({4,0}).mesh;
  assert(actual.indices==expected.indices&&actual.vertices.size()==expected.vertices.size());
  for(std::size_t i=0;i<expected.vertices.size();++i){auto a=actual.vertices[i],b=expected.vertices[i];assert(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.flags==b.flags);}
  assert(fallback.horizonMeshes.at({4,0}).serial==fallback.horizon.tiles.at({4,0}).serial&&glGetError()==GL_NO_ERROR);
  std::cout<<"ASYNC_EDIT_PUBLICATION stale_results="<<fallback.horizonStaleJobs<<" current_tile="<<fallback.horizon.tiles.at({4,0}).serial<<'\n';
 }
 shutdownRenderer(fallback);
 TerrainStream terrain(terrainPreset(TerrainProfile::Natural,1337));PlayerBody body;assert(resetTerrainStream(terrain,body)==StreamStatus::Updated);
 RendererState surface;surface.exactRadiusChunks=4;assert(initializeRenderer(surface,terrain.regions.active));surface.horizon.source=&terrain.regions;surface.debugMaterialOutput=true;
 for(int x:{-32,-16,0,15,16,31,32,48}){
  int height=0;assert(sampleTerrainHeight(terrain.regions.settings,x,0,height));std::array<double,3> eye{double(x),height+3.,0};
  settle(surface,terrain.regions,terrain.center,eye);pose(camera,eye,-89.99f);auto result=measure(surface,camera,terrain.regions,eye,query);mismatches+=!correct(result);++poses;
 }
 frame(root/"surface.rgba",surface,camera);
 int scenicHeight=0;assert(sampleTerrainHeight(terrain.regions.settings,0,0,scenicHeight));
 std::array<double,3> scenicEye{0,scenicHeight+2.,0};
 settle(surface,terrain.regions,terrain.center,scenicEye);pose(camera,scenicEye,-8,45);
 surface.vegetationMode=VegetationQuality::Volumetric;surface.environment.effectsEnabled=true;
 assert(updateSurfaceFeatures(surface,terrain.regions,scenicEye));
 std::size_t nearPlants=0,farPlants=0;for(auto& g:surface.plants[0])farPlants+=g.instanceCount;for(auto& g:surface.plants[1])nearPlants+=g.instanceCount;
 assert(farPlants>nearPlants&&nearPlants>0);frame(root/"vegetation.rgba",surface,camera);shutdownRenderer(surface);
 std::ofstream metadata(root/"metadata.txt");metadata<<"revision="<<VoxelSourceRevisionAtConfigure<<"\nstate="<<VoxelSourceTreeAtConfigure<<"\nbuild="<<VoxelBuildConfiguration<<"\nrenderer="<<glGetString(GL_RENDERER)<<"\nnear_plant_instances="<<nearPlants<<"\nflat_plant_instances="<<farPlants<<"\nposes="<<poses<<"\nray_mismatches="<<mismatches<<"\ncoverage_failures="<<coverageFailures<<"\nfar_lod_differences="<<farDifferences<<"\nmode="<<(live?"live":"settled")<<"\nscope=source ray versus unbiased default renderer; native exact and distant coarse tolerances are distinct; effects disabled\n";
 rows.close();route.close();metadata.close();assert(rows&&route&&metadata);
 glDeleteQueries(1,&query);glfwDestroyWindow(window);glfwTerminate();std::cout<<"STREAMING_ACCEPTANCE poses="<<poses<<" failures="<<mismatches<<" coverage_failures="<<coverageFailures<<" far_lod_differences="<<farDifferences<<'\n';return require&&(mismatches||coverageFailures)?1:0;
}
