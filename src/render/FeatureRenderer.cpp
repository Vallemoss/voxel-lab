// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "FeatureRenderer.hpp"
#include "Atlas.hpp"
#include "SceneSpace.hpp"
#include <glm/gtc/type_ptr.hpp>
#include <new>
namespace {
void release(PlantGpu& g){glDeleteVertexArrays(1,&g.vao);glDeleteBuffers(1,&g.vbo);glDeleteBuffers(1,&g.ebo);glDeleteBuffers(1,&g.instances);g={};}
bool upload(PlantGpu& g,const PlantGeometry& mesh){
 glGenVertexArrays(1,&g.vao);glGenBuffers(1,&g.vbo);glGenBuffers(1,&g.ebo);glGenBuffers(1,&g.instances);
 glBindVertexArray(g.vao);glBindBuffer(GL_ARRAY_BUFFER,g.vbo);
 glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(mesh.vertices.size()*sizeof(HorizonVertex)),mesh.vertices.data(),GL_STATIC_DRAW);
 glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(HorizonVertex),nullptr);glEnableVertexAttribArray(1);
 glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(HorizonVertex),reinterpret_cast<void*>(3*sizeof(float)));glEnableVertexAttribArray(2);
 glVertexAttribIPointer(3,1,GL_UNSIGNED_INT,sizeof(HorizonVertex),reinterpret_cast<void*>(5*sizeof(float)));glEnableVertexAttribArray(3);
 glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,g.ebo);glBufferData(GL_ELEMENT_ARRAY_BUFFER,GLsizeiptr(mesh.indices.size()*4),mesh.indices.data(),GL_STATIC_DRAW);
 glBindBuffer(GL_ARRAY_BUFFER,g.instances);glVertexAttribPointer(4,3,GL_FLOAT,GL_FALSE,sizeof(PlantInstance),nullptr);glEnableVertexAttribArray(4);glVertexAttribDivisor(4,1);
 glBindVertexArray(0);g.count=GLsizei(mesh.indices.size());return glGetError()==GL_NO_ERROR;
}
}
bool uploadFeaturePrototype(PlantGpu& gpu,const PlantGeometry& mesh){return upload(gpu,mesh);}
void releaseFeaturePrototype(PlantGpu& gpu){release(gpu);}
bool updateSurfaceFeatures(RendererState& r,const TerrainRegionSet& source,const std::array<double,3>& eye){
 try{
  auto center=splitBlockPosition({int(std::floor(eye[0]/4))*4,0,int(std::floor(eye[2]/4))*4}).chunk;
  // The exact four-block anchor, not a chunk center, controls instance refresh.
  HorizonKey anchor{int(std::floor(eye[0]/4)),int(std::floor(eye[2]/4))};(void)center;
  if(r.vegetationMode==VegetationQuality::Off)return true;
  if(!r.featuresReady){
   std::vector<unsigned char> layers;if(!loadAtlasLayers("assets/textures/low/atlas.png",16,layers))return false;
   for(unsigned kind=0;kind<5;++kind)for(unsigned mode=0;mode<2;++mode)if(!upload(r.plants[mode][kind],buildPlantGeometry(layers,kind,mode==1)))return false;
   r.featuresReady=true;r.featuresDirty=true;
  }
  if(!r.featuresDirty&&r.featureAnchor==anchor&&std::abs(eye[1]-r.featureEyeY)<4)return true;
  auto instances=gatherSurfacePlants(source,eye);
  for(unsigned kind=0;kind<5;++kind)for(unsigned mode=0;mode<2;++mode){
   auto& g=r.plants[mode][kind];glBindBuffer(GL_ARRAY_BUFFER,g.instances);glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(instances[kind].size()*sizeof(PlantInstance)),instances[kind].data(),GL_DYNAMIC_DRAW);g.instanceCount=GLsizei(instances[kind].size());
  }
  r.featureAnchor=anchor;r.featureEyeY=eye[1];r.featuresDirty=false;return glGetError()==GL_NO_ERROR;
 }catch(const std::bad_alloc&){return false;}
}
void drawSurfaceFeatures(const RendererState& r,RenderCounters& counters){
 if(!r.featuresReady||r.vegetationMode==VegetationQuality::Off||r.debugMaterialOutput)return;
 glUseProgram(r.shaderProgram);glUniform1i(r.featureLocation,GL_TRUE);glUniform1i(r.instancedLocation,GL_TRUE);glUniform1i(r.distantLocation,GL_FALSE);
 const glm::mat4 model(1);glUniformMatrix4fv(r.modelLocation,1,GL_FALSE,glm::value_ptr(model));
 glDisable(GL_CULL_FACE);
 for(const auto& g:r.plants[r.vegetationMode==VegetationQuality::Volumetric?1:0])if(g.instanceCount&&g.count){
  glBindVertexArray(g.vao);glDrawElementsInstanced(GL_TRIANGLES,g.count,GL_UNSIGNED_INT,nullptr,g.instanceCount);recordIndexedDraw(counters,std::size_t(g.count)*g.instanceCount);
 }
 glEnable(GL_CULL_FACE);glUniform1i(r.featureLocation,GL_FALSE);glUniform1i(r.instancedLocation,GL_FALSE);
}
void releaseSurfaceFeatures(RendererState& r){for(auto& mode:r.plants)for(auto& g:mode)release(g);r.featuresReady=false;r.featuresDirty=true;}
