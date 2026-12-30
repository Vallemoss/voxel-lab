// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/Renderer.hpp"
#include "render/lighting/LocalLighting.hpp"
#include "render/vegetation/FeatureRenderer.hpp"
#include "render/materials/Atlas.hpp"
#include "render/SceneSpace.hpp"
#include "app/Camera.hpp"
#include <filesystem>
#include <fstream>
#include <array>
#include <cassert>
#include <cmath>
#include <iostream>
#include <numeric>
#include <vector>

// Exercise the actual terrain shader with deterministic radiance and occupancy.
// This isolates shader lookup/reconstruction from textures, camera composition and fog.
void testLightingContinuity(RendererState& r){
 GLuint vao=0,vbo=0,volume=0,roof=0;
 glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glBindVertexArray(vao);
 const HorizonVertex vertices[]{
  {-.01f,-.01f,0,0,0,4|(3<<3)},{.01f,-.01f,0,0,0,4|(3<<3)},{.01f,.01f,0,0,0,4|(3<<3)},
  {-.01f,-.01f,0,0,0,4|(3<<3)},{.01f,.01f,0,0,0,4|(3<<3)},{-.01f,.01f,0,0,0,4|(3<<3)}};
 glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);
 glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(HorizonVertex),nullptr);glEnableVertexAttribArray(1);
 glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(HorizonVertex),reinterpret_cast<void*>(3*sizeof(float)));glEnableVertexAttribArray(2);
 glVertexAttribIPointer(3,1,GL_UNSIGNED_INT,sizeof(HorizonVertex),reinterpret_cast<void*>(5*sizeof(float)));glEnableVertexAttribArray(3);
 glVertexAttrib3f(4,0,0,0);
 glGenTextures(1,&volume);glGenTextures(1,&roof);
 std::vector<LightPixel> cells(LightCellCount);
 std::vector<float> roofs(RoofSide*RoofSide);
 auto upload=[&](float height){
  glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_3D,volume);
  glTexImage3D(GL_TEXTURE_3D,0,GL_RGBA8,LightSide,LightSide,LightSide,0,GL_RGBA,GL_UNSIGNED_BYTE,cells.data());
  glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  std::fill(roofs.begin(),roofs.end(),height);
  glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,roof);
  glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,RoofSide,RoofSide,0,GL_RED,GL_FLOAT,roofs.data());
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 };
 glUseProgram(r.shaderProgram);
 auto flag=[&](const char* name,int value){glUniform1i(glGetUniformLocation(r.shaderProgram,name),value);};
 glUniform1f(glGetUniformLocation(r.shaderProgram,"skyTransition"),1);
 flag("debugLightOutput",1);flag("featureMesh",1);flag("instancedMesh",0);flag("distantMesh",0);
 flag("waterEffectMesh",0);flag("vegetationPass",0);flag("voxelLight",2);flag("skyRoofs",3);
 glUniform3f(glGetUniformLocation(r.shaderProgram,"lightMinimum"),0,0,0);
 glUniform2f(glGetUniformLocation(r.shaderProgram,"roofMinimum"),-RoofSide/2.f+.5f,-RoofSide/2.f+.5f);
 const std::array<float,16> identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
 auto projection=identity;projection[0]=projection[5]=50;
 glUniformMatrix4fv(r.projectionLocation,1,GL_FALSE,projection.data());
 glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glViewport(0,0,32,32);
 auto sample=[&](float x,float y,float z,bool exterior=false,bool plant=false){
  flag("exteriorHeightfield",exterior);flag("vegetationPass",plant?1:0);
  auto model=identity;model[12]=x;model[13]=y-(plant?.03f:0);model[14]=z-(plant?0:.03f);
  auto view=identity;view[12]=-model[12];view[13]=-model[13];view[14]=-model[14];
  glUniformMatrix4fv(r.modelLocation,1,GL_FALSE,model.data());glUniformMatrix4fv(r.viewLocation,1,GL_FALSE,view.data());
  glClear(GL_COLOR_BUFFER_BIT);glDrawArrays(GL_TRIANGLES,0,6);
  std::array<unsigned char,3> pixel{};glReadPixels(16,16,1,1,GL_RGB,GL_UNSIGNED_BYTE,pixel.data());
  return pixel;
 };
 std::fill(cells.begin(),cells.end(),LightPixel{15,0,0,0});upload(-100);
 // Exposed detailed faces retain daylight across all six field boundaries.
 for(float edge:{-1.f,0.f,.5f,3.9f,4.1f,15.f,28.f,31.5f,32.f,33.f}){
  assert(sample(edge,16,16)[0]==255);assert(sample(16,edge,16)[0]==255);assert(sample(16,16,edge)[0]==255);
 }
 // A synthetic coarse exterior patch may be below the exact roof; a cave may not.
 std::fill(cells.begin(),cells.end(),LightPixel{16,0,0,0});upload(100);
 assert(sample(16,16,16,true)[0]==255);
 flag("distantMesh",1);assert(sample(16,16,16,false)[0]==0);flag("distantMesh",0);
 assert(sample(16,16,16)[0]==0); // Occupancy marker is never interpreted as light.
 // The roof map covers visible plant roots beyond the old +/-64 footprint.
 std::fill(cells.begin(),cells.end(),LightPixel{15,0,0,0});upload(0);
 for(int x=-100;x<=100;++x)for(int z:{-100,0,100})assert(sample(float(x),.53f,float(z),false,true)[0]==255);
 // An uphill neighboring column must not darken the visible crown of a valid root.
 for(int z=0;z<RoofSide;++z)for(int x=0;x<RoofSide;++x)roofs[x+RoofSide*z]=x>RoofSide/2?100.f:0.f;
 glTexSubImage2D(GL_TEXTURE_2D,0,0,0,RoofSide,RoofSide,GL_RED,GL_FLOAT,roofs.data());
 assert(sample(-.1f,.53f,0,false,true)[0]==255);
 // A complete separating wall rejects bright taps; test both sides arbitrarily near it.
 for(int z=0;z<LightSide;++z)for(int y=0;y<LightSide;++y)for(int x=0;x<LightSide;++x)
  cells[x+LightSide*(y+LightSide*z)]={std::uint8_t(x==16?16:0),std::uint8_t(x<16?15:0),0,0};
 upload(100);
 for(float y:{10.01f,10.49f,10.51f,10.99f}){
  assert(sample(15.47f,y,16)[1]==255);assert(sample(16.53f,y,16)[1]==0);
 }
 // Two diagonal pockets in a floor/wall/ceiling corner have no connected air path.
 std::fill(cells.begin(),cells.end(),LightPixel{16,0,0,0});
 cells[15+LightSide*(15+LightSide*15)]={0,15,0,0};
 cells[16+LightSide*(16+LightSide*16)]={0,0,0,0};upload(100);
 assert(sample(15.51f,15.51f,15.51f)[1]==0);
 // Longest connected detour: 0->1->5->7->6 needs all four flood steps.
 for(int i:{0,1,5,7,6}){
  const int x=15+(i&1),y=15+((i>>1)&1),z=15+((i>>2)&1);
  cells[x+LightSide*(y+LightSide*z)]={0,std::uint8_t(i==6?15:0),0,0};
 }
 upload(100);assert(sample(15.49f,15.49f,15.49f)[1]>0);
 // Nonconstant RGB levels cross a nearest-cell boundary without a 9-level jump.
 for(int z=0;z<LightSide;++z)for(int y=0;y<LightSide;++y)for(int x=0;x<LightSide;++x)
  cells[x+LightSide*(y+LightSide*z)]={0,std::uint8_t(x<=15?3:12),0,0};
 upload(100);
 const auto low=sample(15.49f,16,16)[1],high=sample(15.51f,16,16)[1];
 assert(low>120&&low<135&&high>120&&high<135&&std::abs(int(high)-int(low))<=4);
 // Covered-point presentation retains old sky at anchor publication, then settles.
 std::fill(cells.begin(),cells.end(),LightPixel{15,0,0,0});upload(100);
 const auto coveredBefore=sample(3.9f,16,16)[0];
 glUniform3f(glGetUniformLocation(r.shaderProgram,"lightMinimum"),4,0,0);
 glUniform3f(glGetUniformLocation(r.shaderProgram,"previousLightMinimum"),0,0,0);
 flag("previousVoxelLight",2); // Same deterministic cells, independent previous origin.
 glUniform1f(glGetUniformLocation(r.shaderProgram,"skyTransition"),0);
 const auto first=sample(3.9f,16,16)[0];
 glUniform1f(glGetUniformLocation(r.shaderProgram,"skyTransition"),.5f);
 const auto middle=sample(3.9f,16,16)[0];
 glUniform1f(glGetUniformLocation(r.shaderProgram,"skyTransition"),1);
 const auto settled=sample(3.9f,16,16)[0];
 assert(coveredBefore>=254&&first==coveredBefore&&middle>=126&&middle<=128&&settled==0);
 std::cout<<"Covered-point sky before/first/mid/settled: "<<int(coveredBefore)<<","<<int(first)<<","<<int(middle)<<","<<int(settled)<<'\n';
 glUniform3f(glGetUniformLocation(r.shaderProgram,"lightMinimum"),0,0,0);
 // RGB reconstruction is continuous at cell boundaries and is not shell-faded.
 std::fill(cells.begin(),cells.end(),LightPixel{0,15,0,0});upload(100);
 for(float x:{.1f,1.49f,1.51f,3.9f,4.1f,15.49f,15.51f,31.9f})assert(sample(x,16,16)[1]==255);
 assert(glGetError()==GL_NO_ERROR);
 flag("debugLightOutput",0);flag("exteriorHeightfield",0);flag("vegetationPass",0);flag("featureMesh",0);
 glDeleteTextures(1,&volume);glDeleteTextures(1,&roof);glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);
 glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glActiveTexture(GL_TEXTURE0);
 std::cout<<"Lighting continuity GPU regression passed: exterior/cave provenance, +/-100 plant roots, six boundaries and connected-air filtering\n";
}

// Fixed-camera real meshes and native plant prototypes, independent of shader probes.
void testDaylightLightingScene(const char* destination){
 TerrainRegionSet source(TerrainSettings{1337,-253,-253,TerrainProfile::Reaches});auto& world=source.active;assert(validTerrainSettings(source.settings));
 for(int z=0;z<2;++z)for(int x=0;x<3;++x)assert(ensureRegion(world,{x,0,z}));
 for(int z=0;z<64;++z)for(int x=0;x<96;++x){
  const int top=3+(x/8)%4+(z/16)%3;
  for(int y=0;y<=top;++y)assert(setBlock(world,x,y,z,y==top?BlockType::Grass:BlockType::Stone));
 }
 RendererState r;r.environment.effectsEnabled=true;r.environment.skyEnabled=false;r.environment.fogEnabled=false;
 r.environment.clock.phase=.5;r.crosshairHalfSizePixels=0;
 assert(initializeRenderer(r,world));
 std::vector<unsigned char> layers;assert(loadAtlasLayers("assets/textures/low/atlas.png",16,layers));
 assert(uploadFeaturePrototype(r.plants[0][0],buildPlantGeometry(layers,0,false)));
 std::vector<PlantInstance> instances;
 for(int z=4;z<64;z+=4)for(int x=2;x<96;x+=4){
  const auto p=worldToRenderPoint({double(x),3.+(x/8)%4+(z/16)%3+.5,double(z)});
  instances.push_back({float(p[0]),float(p[1]),float(p[2])});
 }
 auto& plants=r.plants[0][0];glBindBuffer(GL_ARRAY_BUFFER,plants.instances);
 glBufferData(GL_ARRAY_BUFFER,instances.size()*sizeof(PlantInstance),instances.data(),GL_STATIC_DRAW);
 plants.instanceCount=GLsizei(instances.size());r.featuresReady=true;r.vegetationMode=VegetationQuality::Flat;
 CameraState camera;const auto e=worldToRenderPoint({48,23,85});camera.position={e[0],e[1],e[2]};
 camera.yawDegrees=-90;camera.pitchDegrees=-18;
 LocalLighting light;
 auto frame=[&](){drawFrame(r,camera,{},960,540);std::vector<unsigned char> p(960*540*3);glReadPixels(0,0,960,540,GL_RGB,GL_UNSIGNED_BYTE,p.data());return p;};
 assert(light.update(r,world,&source,{32,14,32},false,true));const auto middle=frame();
 r.environment.caveVisibility=0;assert(frame()==middle);r.environment.caveVisibility=.045f;
 assert(double(std::accumulate(middle.begin(),middle.end(),0ull))/middle.size()>50);
 for(int anchor:{-4,0,4,28,36,64}){
  assert(light.update(r,world,&source,{double(anchor),14,32},false,false,.15));
  assert(light.update(r,world,&source,{double(anchor),14,32},false,false,.15));
  assert(frame()==middle);
 }
 if(destination){
  std::ofstream out(std::filesystem::path(destination)/"daylight-steps-plants.ppm",std::ios::binary);
  out<<"P6\n960 540\n255\n";
  for(int y=539;y>=0;--y)out.write(reinterpret_cast<const char*>(middle.data()+y*960*3),960*3);
  assert(out);
 }
 r.environment.clock.phase=0;
 const auto night=frame();
 assert(night!=middle);
 assert(std::accumulate(night.begin(),night.end(),0ull)<std::accumulate(middle.begin(),middle.end(),0ull));
 const auto yaw=camera.yawDegrees;
 for(int i=0;i<12;++i){camera.yawDegrees=yaw+180;frame();camera.yawDegrees=yaw;assert(frame()==night);}
 if(destination){std::ofstream out(std::filesystem::path(destination)/"moonlit-steps-plants.ppm",std::ios::binary);out<<"P6\n960 540\n255\n";for(int y=539;y>=0;--y)out.write(reinterpret_cast<const char*>(night.data()+y*960*3),960*3);assert(out);}
 std::cout<<"Moonlit scene remains byte-stable after twelve 180-degree turns"<<'\n';
 assert(glGetError()==GL_NO_ERROR);light.release();shutdownRenderer(r);
 std::cout<<"Fixed-camera daylight steps/native plants identical across six signed anchors\n";
}
