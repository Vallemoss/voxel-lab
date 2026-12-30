// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
#include "render/Renderer.hpp"
#include "render/lighting/LocalLighting.hpp"
#include "render/SceneSpace.hpp"
#include <cassert>
#include <iostream>
void testRetainedSkylight(){
 World world;for(int x=-1;x<2;++x)for(int z=-1;z<1;++z)assert(ensureRegion(world,{x,0,z}));
 for(int x=-32;x<64;++x)for(int z=-32;z<32;++z)if(x||z)assert(setBlock(world,x,4,z,BlockType::Stone));
 RendererState r;assert(initializeRenderer(r,world));LocalLighting light;
 GLuint vao=0,vbo=0;glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glBindVertexArray(vao);
 const HorizonVertex vertices[]{{-.01f,-.01f,0,0,0,4},{.01f,-.01f,0,0,0,4},{.01f,.01f,0,0,0,4},{-.01f,-.01f,0,0,0,4},{.01f,.01f,0,0,0,4},{-.01f,.01f,0,0,0,4}};
 glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);
 glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(HorizonVertex),nullptr);glEnableVertexAttribArray(1);
 glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(HorizonVertex),reinterpret_cast<void*>(3*sizeof(float)));glEnableVertexAttribArray(2);
 glVertexAttribIPointer(3,1,GL_UNSIGNED_INT,sizeof(HorizonVertex),reinterpret_cast<void*>(5*sizeof(float)));glEnableVertexAttribArray(3);glVertexAttrib3f(4,0,0,0);
 const std::array<float,16> identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
 auto model=identity;const auto point=worldToRenderPoint({4,2,0});model[12]=float(point[0]);model[13]=float(point[1]);model[14]=float(point[2])-.03f;
 auto view=identity;view[12]=-model[12];view[13]=-model[13];view[14]=-model[14];auto projection=identity;projection[0]=projection[5]=50;
 const auto sample=[&]{
  glUseProgram(r.shaderProgram);const auto flag=[&](const char* n,int v){glUniform1i(glGetUniformLocation(r.shaderProgram,n),v);};
  flag("debugLightOutput",1);flag("featureMesh",1);flag("instancedMesh",0);flag("distantMesh",0);flag("exteriorHeightfield",0);flag("vegetationPass",0);flag("waterEffectMesh",0);
  flag("voxelLight",2);flag("skyRoofs",3);flag("previousVoxelLight",4);flag("cachedSkyPages",7);flag("cachedSkyIndex",8);flag("cachedSkyReady",r.cachedSkyReady);flag("staticLightReady",0);flag("staticLightPages",5);flag("staticLightIndex",6);
  glUniform1f(glGetUniformLocation(r.shaderProgram,"skyTransition"),1);
  glUniform3fv(glGetUniformLocation(r.shaderProgram,"lightMinimum"),1,r.localLightMinimum.data());glUniform2fv(glGetUniformLocation(r.shaderProgram,"roofMinimum"),1,r.skyRoofMinimum.data());glUniform3fv(glGetUniformLocation(r.shaderProgram,"cachedSkyMinimum"),1,r.cachedSkyMinimum.data());
  glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_3D,r.localLightTexture);glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,r.skyRoofTexture);glActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_2D_ARRAY,r.cachedSkyPages);glActiveTexture(GL_TEXTURE8);glBindTexture(GL_TEXTURE_3D,r.cachedSkyIndex);
  glUniformMatrix4fv(r.modelLocation,1,GL_FALSE,model.data());glUniformMatrix4fv(r.viewLocation,1,GL_FALSE,view.data());glUniformMatrix4fv(r.projectionLocation,1,GL_FALSE,projection.data());
  glBindVertexArray(vao);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glViewport(0,0,32,32);glClear(GL_COLOR_BUFFER_BIT);glDrawArrays(GL_TRIANGLES,0,6);
  std::array<unsigned char,3> rgb{};glReadPixels(16,16,1,1,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());assert(glGetError()==GL_NO_ERROR);return int(rgb[0]);
 };
 assert(light.update(r,world,nullptr,{0,2,0},false,true));const int near=sample();
 for(double x:{4.,16.,32.,64.,128.,64.,32.,16.,4.,0.}){
  assert(light.update(r,world,nullptr,{x,2,0},false,false,.15));
  assert(std::abs(near-sample())<=2);
 }
 assert(light.update(r,world,nullptr,{32,2,0},false,false,.15));const int far=sample();
 assert(near>20&&std::abs(near-far)<=2);
 assert(setBlock(world,0,4,0,BlockType::Stone));light.invalidate({0,4,0},BlockType::Air,BlockType::Stone);
 assert(light.update(r,world,nullptr,{32,2,0},false,true));const int closed=sample();assert(closed==0);
 std::cout<<"World-anchored skylight GPU near/retreated/closed: "<<near<<'/'<<far<<'/'<<closed<<'\n';
 light.release();glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);shutdownRenderer(r);glActiveTexture(GL_TEXTURE0);glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);
}
