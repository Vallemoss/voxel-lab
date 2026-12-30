// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "BuildInfo.hpp"
#include "render/streaming/VolumeRenderer.hpp"
#include "render/SceneSpace.hpp"
#include "render/geometry/PackedVertex.hpp"
#include "app/Camera.hpp"
#include "terrain/TerrainStream.hpp"
#include <GLFW/glfw3.h>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <cassert>
#include <iostream>
#include <string_view>
namespace {
using Clock=std::chrono::steady_clock;
double ms(Clock::time_point t){return std::chrono::duration<double,std::milli>(Clock::now()-t).count();}
}
int main(int argc,char** argv) {
 if((argc!=2&&argc!=3)||std::filesystem::exists(argv[1]))return 2;
 const bool cached=argc==2||std::string_view(argv[2])=="cached";
 if(argc==3&&!cached&&std::string_view(argv[2])!="uncached")return 2;
 const std::filesystem::path root(argv[1]);assert(std::filesystem::create_directories(root));
 assert(glfwInit());glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 auto* window=glfwCreateWindow(960,540,"Underground continuity benchmark",nullptr,nullptr);assert(window);
 glfwMakeContextCurrent(window);assert(gladLoadGL(glfwGetProcAddress));glfwSwapInterval(0);
 TerrainStream stream(terrainPreset(TerrainProfile::Wilds,1337));PlayerBody player;
 assert(resetTerrainStream(stream,player)==StreamStatus::Updated);
 const int surface=int(player.feet[1]-.5),room=surface-16;
 for(int y=room-1;y<=room+2;++y)for(int z=-1;z<=1;++z)for(int x=-1;x<=1;++x)assert(setBlock(stream.regions.active,x,y,z,BlockType::Air));
 RendererState renderer;renderer.volumeCachingEnabled=cached;assert(initializeRenderer(renderer,stream.regions.active));
 std::ofstream updates(root/"updates.csv");updates<<"update,cpu_and_upload_ms,completed_columns,pending_y\n";
 int steps=0;auto total=Clock::now();
 while(!volumeWindowReady(renderer,stream.center)){
  auto start=Clock::now();assert(updateVolumeRenderer(renderer,stream.regions,stream.center,player.feet,2));
  updates<<steps++<<','<<ms(start)<<','<<renderer.volumeColumns.size()<<','<<renderer.volumeNextY<<'\n';assert(steps<=600);
 }
 const double load=ms(total);
 std::size_t bytes=0,meshCount=0;
 for(const auto& [key,meshes]:renderer.volumeColumns){(void)key;for(const auto& mesh:meshes){++meshCount;bytes+=mesh.vertexCount*sizeof(PackedVertex);for(const auto& range:mesh.materials)bytes+=range.indexCount*sizeof(MeshIndex);}}
 std::ofstream metadata(root/"metadata.txt");
 metadata<<"revision="<<VoxelSourceRevisionAtConfigure<<"\nstate="<<VoxelSourceTreeAtConfigure<<"\nbuild="<<VoxelBuildConfiguration
 <<"\nrenderer="<<glGetString(GL_RENDERER)<<"\nprofile=8\nseed=1337\nresolution=960x540\nswap_interval=0\nscope=hidden_serialized_queries\ncolumns="<<renderer.volumeColumns.size()<<"\nmeshes="<<meshCount<<"\ngpu_mesh_bytes="<<bytes<<"\ncell_bytes="<<sizeof(BlockType)<<"\ncache_mode="<<(cached?"cached":"uncached")<<"\ncache_hits="<<renderer.volumeCpuCache.hits<<"\ncache_source_reads="<<renderer.volumeCpuCache.sourceReads<<"\ncache_chunks="<<renderer.volumeCpuCache.chunks.size()<<"\nloading_updates="<<steps<<"\nloading_total_ms="<<load<<'\n';
 GLuint query=0;glGenQueries(1,&query);std::ofstream frames(root/"frames.csv");frames<<"case,sample,host_ms,gpu_ms,draws,triangles,considered,culled\n";
 CameraState camera;
 for(int scene=0;scene<2;++scene){
  auto eye=worldToRenderPoint({0,double(scene?room:surface+3),scene?0.0:8.0});camera.position={float(eye[0]),float(eye[1]),float(eye[2])};camera.yawDegrees=-90;camera.pitchDegrees=scene?0:-12;
  for(int i=0;i<64;++i){drawFrame(renderer,camera,{},960,540);glfwSwapBuffers(window);}
  for(int i=0;i<240;++i){
   glBeginQuery(GL_TIME_ELAPSED,query);auto start=Clock::now();auto counters=drawFrame(renderer,camera,{},960,540);glEndQuery(GL_TIME_ELAPSED);double host=ms(start);
   GLuint64 gpu=0;glGetQueryObjectui64v(query,GL_QUERY_RESULT,&gpu);glfwSwapBuffers(window);
   frames<<(scene?"enclosed_room":"surface")<<','<<i<<','<<host<<','<<double(gpu)/1e6<<','<<counters.drawCalls<<','<<submittedTriangles(counters)<<','<<counters.meshesConsidered<<','<<counters.meshesCulled<<'\n';
   assert(glGetError()==GL_NO_ERROR);
  }
 }
 frames.close();metadata.close();updates.close();assert(frames&&metadata&&updates);
 glDeleteQueries(1,&query);shutdownRenderer(renderer);glfwDestroyWindow(window);glfwTerminate();
 std::cout<<"Full-height visual baseline passed; updates "<<steps<<"; mesh bytes "<<bytes<<'\n';
}
