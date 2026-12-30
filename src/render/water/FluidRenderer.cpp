// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/streaming/VolumeRenderer.hpp"
#include "FluidRenderer.hpp"
#include "render/SceneSpace.hpp"
#include "render/materials/TextureAnimation.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
bool uploadFluidMesh(GpuFluidMesh& target,const FluidMeshData& data){
 if(!data.ready)return false;
 if(data.indices.empty()){releaseFluidMesh(target);return true;}
 GpuFluidMesh next;
 glGenVertexArrays(1,&next.vao);glGenBuffers(1,&next.vbo);glGenBuffers(1,&next.ebo);
 glBindVertexArray(next.vao);glBindBuffer(GL_ARRAY_BUFFER,next.vbo);
 glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(data.vertices.size()*sizeof(HorizonVertex)),data.vertices.data(),GL_STATIC_DRAW);
 glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(HorizonVertex),nullptr);glEnableVertexAttribArray(1);
 glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(HorizonVertex),reinterpret_cast<void*>(12));glEnableVertexAttribArray(2);
 glVertexAttribIPointer(3,1,GL_UNSIGNED_INT,sizeof(HorizonVertex),reinterpret_cast<void*>(20));glEnableVertexAttribArray(3);
 glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,next.ebo);glBufferData(GL_ELEMENT_ARRAY_BUFFER,GLsizeiptr(data.indices.size()*4),data.indices.data(),GL_STATIC_DRAW);
 glBindVertexArray(0);next.water=GLsizei(data.waterIndices);next.lava=GLsizei(data.lavaIndices);
 for(auto v:data.vertices)includePoint(next.bounds,{v.x,v.y,v.z});
 if(glGetError()!=GL_NO_ERROR){releaseFluidMesh(next);return false;}
 releaseFluidMesh(target);target=next;return true;
}
void releaseFluidMesh(GpuFluidMesh& mesh){glDeleteVertexArrays(1,&mesh.vao);glDeleteBuffers(1,&mesh.vbo);glDeleteBuffers(1,&mesh.ebo);mesh={};}
void setFluidAnimations(const RendererState& r){
 const int layers[4]{textureAnimationLayer(AnimatedTexture::WaterSurface,r.animationSeconds),textureAnimationLayer(AnimatedTexture::LavaSurface,r.animationSeconds),textureAnimationLayer(AnimatedTexture::WaterFlow,r.animationSeconds),textureAnimationLayer(AnimatedTexture::LavaFlow,r.animationSeconds)};
 glUniform4iv(r.liquidFramesLocation,1,layers);
}
void drawFluids(const RendererState& r,const std::array<float,3>& eye,const Frustum& frustum,RenderCounters& counters){
 struct Entry{const GpuChunkMesh* mesh;const GpuHorizonTile* far;float distance;bool fullColumn=false;};
 static thread_local std::vector<Entry> entries;entries.clear();
 auto append=[&](const GpuChunkMesh& mesh){
  if(!mesh.fluid.vao)return;
  Bounds3 bounds;
  if(r.frustumCullingEnabled&&translateBounds(mesh.fluid.bounds,{mesh.translation[0],mesh.translation[1],mesh.translation[2]},bounds)&&!mayIntersectFrustum(frustum,bounds))return;
  float distance=0;for(int i=0;i<3;++i){float d=mesh.translation[i]+7.5f-eye[i];distance+=d*d;}entries.push_back({&mesh,nullptr,distance});
 };
 for(const auto& mesh:r.meshes)if(!publishedVolumeColumn(r,{mesh.chunk.x,mesh.chunk.z}))append(mesh);
 for(const auto& [key,meshes]:r.volumeColumns){if(!drawNativeColumn(r,key))continue;for(const auto& mesh:meshes)append(mesh);}
 for(const auto& [key,tile]:r.horizonMeshes){
  if(!r.horizon.inView(key))continue;
  if(drawNativeColumn(r,key)||(!tile.waterCount&&!tile.lavaCount))continue;
  if(r.frustumCullingEnabled&&tile.renderBounds.present&&!mayIntersectFrustum(frustum,tile.renderBounds))continue;
  const float dx=tile.model[12]+7.5f-eye[0],dz=tile.model[14]+7.5f-eye[2];entries.push_back({nullptr,&tile,dx*dx+dz*dz,publishedVolumeColumn(r,key)});
 }
 const auto entryCount=entries.size();if(entryCount==0)return;
 glUseProgram(r.shaderProgram);glUniform1i(r.featureLocation,GL_TRUE);glUniform1i(r.fluidLocation,GL_TRUE);glUniform1i(r.distantLocation,GL_FALSE);setFluidAnimations(r);
 const bool cull=glIsEnabled(GL_CULL_FACE);glDisable(GL_CULL_FACE);
 auto submit=[&](const Entry& entry,bool water){
  if(entry.far){const auto& tile=*entry.far;const auto count=water?tile.waterCount:tile.lavaCount;if(!count)return;
   if(!r.meshes.empty())glUniform3fv(r.detailMaxLocation,1,
       entry.fullColumn?r.detailedMin.data():r.detailedMax.data());
   glUniform1i(r.distantLocation,GL_TRUE);glUniform1i(r.exteriorLocation,tile.exteriorHeightfield);
   glUniformMatrix4fv(r.modelLocation,1,GL_FALSE,tile.model.data());glBindVertexArray(tile.vao);
   const auto first=tile.solidCount+(water?tile.lavaCount:0);glDrawElements(GL_TRIANGLES,GLsizei(count),GL_UNSIGNED_INT,reinterpret_cast<void*>(first*sizeof(std::uint32_t)));recordIndexedDraw(counters,count);++counters.horizonTilesSubmitted;counters.horizonTriangles+=count/3;return;
  }
  glUniform1i(r.distantLocation,GL_FALSE);glUniform1i(r.exteriorLocation,GL_FALSE);
  const auto& mesh=*entry.mesh;auto count=water?mesh.fluid.water:mesh.fluid.lava;if(!count)return;
  const auto model=glm::translate(glm::mat4(1),glm::vec3(mesh.translation[0],mesh.translation[1],mesh.translation[2]));
  glUniformMatrix4fv(r.modelLocation,1,GL_FALSE,glm::value_ptr(model));glBindVertexArray(mesh.fluid.vao);
  auto offset=water?0:mesh.fluid.water*4;
  glDrawElements(GL_TRIANGLES,count,GL_UNSIGNED_INT,reinterpret_cast<void*>(std::size_t(offset)));recordIndexedDraw(counters,count);
 };
 for(std::size_t i=0;i<entryCount;++i)submit(entries[i],false);
 std::sort(entries.begin(),entries.begin()+entryCount,[](const auto& a,const auto& b){return a.distance>b.distance;});
 glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);
 for(std::size_t i=0;i<entryCount;++i)submit(entries[i],true);
 glDepthMask(GL_TRUE);glDisable(GL_BLEND);if(cull)glEnable(GL_CULL_FACE);
 glUniform1i(r.featureLocation,GL_FALSE);glUniform1i(r.fluidLocation,GL_FALSE);glUniform1i(r.distantLocation,GL_FALSE);glUniform1i(r.exteriorLocation,GL_FALSE);
}
