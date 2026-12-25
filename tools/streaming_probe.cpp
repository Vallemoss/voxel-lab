// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "BuildInfo.hpp"
#include "render/VolumeRenderer.hpp"
#include "render/HorizonRenderer.hpp"
#include "render/SceneSpace.hpp"
#include "render/BlockMaterials.hpp"
#include "app/Camera.hpp"
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <GLFW/glfw3.h>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <cassert>
#include <iostream>
#include <string_view>
namespace {
using Clock=std::chrono::steady_clock;
double ms(Clock::time_point start){return std::chrono::duration<double,std::milli>(Clock::now()-start).count();}
int referenceMaterial(const TerrainRegionSet& source,const std::array<double,3>& eye,const glm::vec3& ray,double& distance){
 TerrainVisualCache cache;Chunk chunk;GridPosition previous{INT32_MIN,INT32_MIN,INT32_MIN};
 for(double t=.01;t<220;t+=.025){
  GridPosition p{int(std::floor(eye[0]+ray.x*t+.5)),int(std::floor(eye[1]+ray.y*t+.5)),int(std::floor(eye[2]+ray.z*t+.5))};
  if(samePosition(previous,p))continue;
  previous=p;auto address=splitBlockPosition(p);
  if(!readTerrainVisualChunk(source,address.chunk,chunk,&cache))return -1;
  auto type=getChunkBlock(chunk,address.local.x,address.local.y,address.local.z);
  if(isOpaqueFullCube(type)){distance=t;return int(blockFaceLayer(type,3))+1;}
 }
 return 0;
}
}
int main(int argc,char** argv){
 if((argc!=2&&argc!=3)||std::filesystem::exists(argv[1]))return 2;
 bool require=argc==3&&std::string_view(argv[2])=="--require-correct";if(argc==3&&!require)return 2;
 const std::filesystem::path root(argv[1]);assert(std::filesystem::create_directories(root));
 assert(glfwInit());glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 auto* window=glfwCreateWindow(320,180,"Streaming material oracle",nullptr,nullptr);assert(window);glfwMakeContextCurrent(window);assert(gladLoadGL(glfwGetProcAddress));glfwSwapInterval(0);
 TerrainSettings settings{1337,0,0,TerrainProfile::Reaches};TerrainRegionSet source(settings);
 for(int y:{-3,-2})for(int z:{-1,0})for(int x:{-1,0})assert(activateTerrainRegion(source,{x,y,z})==TerrainRegionStatus::Generated);
 for(int y=-95;y<=-33;++y)for(int z=-32;z<32;++z)for(int x=-32;x<32;++x)assert(setBlock(source.active,x,y,z,BlockType::Air));
 for(int y:{-3,-2})for(int z:{-1,0})for(int x:{1,2,3})source.inactive.emplace(RegionKey{x,y,z},Region{{x,y,z}});
 RendererState renderer;renderer.exactRadiusChunks=MaximumExactRadius;assert(initializeRenderer(renderer,source.active));renderer.debugMaterialOutput=true;renderer.outlineDepthFactor=0;renderer.outlineDepthUnits=0;renderer.farPlane=240;renderer.horizon.source=&source;
 CameraState camera;std::ofstream rows(root/"rays.csv");rows<<"x,y,pitch,reference_material,gpu_material,reference_distance,gpu_distance,distance_error,load_ms,gpu_ms,draws,triangles,columns\n";
 GLuint query;glGenQueries(1,&query);int mismatches=0,poses=0;
 for(double x:{0.0,15.0,24.0,31.0})for(double y:{-80.0,-64.0})for(float pitch:{30.f,60.f,89.99f}){
  std::array<double,3> eye{x,y,0};auto start=Clock::now();
  for(int i=0;i<128;++i){assert(updateVolumeRenderer(renderer,source,{0,-3,0},eye,64));if(volumeWindowReady(renderer,{0,-3,0}))break;}
  assert(volumeWindowReady(renderer,{0,-3,0}));
  for(int i=0;i<5000;++i){assert(updateHorizonRenderer(renderer,settings,{0,-3,0},eye,12,64));if(renderer.horizon.cursor==renderer.horizon.queue.size())break;}
  double load=ms(start);auto p=worldToRenderPoint(eye);camera.position={float(p[0]),float(p[1]),float(p[2])};camera.yawDegrees=0;camera.pitchDegrees=pitch;

  const auto forward=cameraForward(camera);
  const auto projection=glm::perspectiveRH_NO(glm::radians(renderer.verticalFovDegrees),320.f/180.f,renderer.nearPlane,renderer.farPlane);
  const auto inverse=glm::inverse(projection*glm::lookAtRH(camera.position,camera.position+forward,camera.worldUp));
  const float px=(160.5f/320.f)*2-1,py=(90.5f/180.f)*2-1;
  auto far=inverse*glm::vec4(px,py,1,1);auto ray=glm::normalize(glm::vec3(far)/far.w-camera.position);
  double referenceDistance=0;int expected=referenceMaterial(source,eye,ray,referenceDistance);assert(expected==4);
  for(int i=0;i<4;++i)drawFrame(renderer,camera,{},320,180);
  glBeginQuery(GL_TIME_ELAPSED,query);auto count=drawFrame(renderer,camera,{},320,180);glEndQuery(GL_TIME_ELAPSED);
  GLuint64 gpu=0;glGetQueryObjectui64v(query,GL_QUERY_RESULT,&gpu);
  std::array<unsigned char,4> pixel{};glReadPixels(160,90,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel.data());

  float depth=1;glReadPixels(160,90,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);
  auto hit=inverse*glm::vec4(px,py,depth*2-1,1);
  double distance=glm::length(glm::vec3(hit)/hit.w-camera.position),error=std::abs(distance-referenceDistance);
  const double tolerance=referenceDistance<=64?.1:8.1;
  mismatches+=pixel[0]!=expected||error>tolerance;++poses;
  rows<<x<<','<<y<<','<<pitch<<','<<expected<<','<<int(pixel[0])<<','<<referenceDistance<<','<<distance<<','<<error<<','<<load<<','<<double(gpu)/1e6<<','<<count.drawCalls<<','<<submittedTriangles(count)<<','<<renderer.volumeColumns.size()<<'\n';
  assert(glGetError()==GL_NO_ERROR);
 }
 std::ofstream meta(root/"metadata.txt");meta<<"revision="<<VoxelSourceRevisionAtConfigure<<"\nstate="<<VoxelSourceTreeAtConfigure<<"\nbuild="<<VoxelBuildConfiguration<<"\nrenderer="<<glGetString(GL_RENDERER)<<"\nposes="<<poses<<"\nmaterial_mismatches="<<mismatches<<"\nscope=sealed room camera route; independent sampled source ray versus GPU material ID; effects disabled\n";
 for(int step:{1,2,4}){auto mesh=buildHorizonMesh(settings,0,0,step);assert(mesh.ready);meta<<"flat_step_"<<step<<"_min_y="<<mesh.bounds.min[1]<<"\n";}
 rows.close();meta.close();assert(rows&&meta);glDeleteQueries(1,&query);shutdownRenderer(renderer);glfwDestroyWindow(window);glfwTerminate();
 std::cout<<"STREAMING_ORACLE poses="<<poses<<" material_mismatches="<<mismatches<<'\n';
 return require&&mismatches?1:0;
}
