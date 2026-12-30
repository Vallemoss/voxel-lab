// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/lighting/LocalLighting.hpp"
#include "render/Renderer.hpp"
#include <GLFW/glfw3.h>
#include <chrono>
#include <iostream>
#include <algorithm>
#include <vector>
int main(int argc,char**){
 if(argc!=1)return 2;
 if(!glfwInit())return 1;
 glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
 glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
 auto* w=glfwCreateWindow(64,64,"Light workload",nullptr,nullptr);if(!w)return 1;glfwMakeContextCurrent(w);if(!gladLoadGL(glfwGetProcAddress))return 1;
 TerrainRegionSet source(terrainPreset(TerrainProfile::Natural,1337));RendererState renderer;
 int height=0;sampleTerrainHeight(source.settings,0,0,height);
 for(bool resident:{false,true}){
 if(resident){
  const int cy=splitChunkPosition(splitBlockPosition({0,height+2,0}).chunk).region.y;
  for(int y=cy-1;y<=cy;++y)for(int z=-1;z<=0;++z)for(int x=-1;x<=0;++x)
   if(activateTerrainRegion(source,{x,y,z})!=TerrainRegionStatus::Generated)return 1;
 }
 for(bool full:{true,false}){
  LocalLighting light;std::vector<double> times;
  if(!light.update(renderer,source.active,&source,{0.,double(height+2),0.},true,true))return 1;
  const auto initial=light.lastBuildMilliseconds;const auto before=light.columnReads;
  for(int i=0;i<8;++i){
   if(full)light.invalidateAll();else light.invalidate({0,height,0});
   if(!light.update(renderer,source.active,&source,{0.,double(height+2),0.},true,true))return 1;
   times.push_back(light.lastBuildMilliseconds);
  }
  std::sort(times.begin(),times.end());std::cout<<(resident?"resident,":"unallocated,")<<(full?"full":"column")<<","<<initial<<","<<times[times.size()/2]<<","<<times.back()<<","<<light.columnReads-before<<"\n";
  light.release();renderer.occlusionReady=false;
 }
 }
 glfwDestroyWindow(w);glfwTerminate();
}
