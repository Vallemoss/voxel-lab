// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "WaterEffectRenderer.hpp"
#include "render/vegetation/FeatureRenderer.hpp"
#include "WaterEffects.hpp"
#include "render/materials/TextureAnimation.hpp"
#include <glm/gtc/type_ptr.hpp>
bool updateWaterEffects(RendererState& r,const World& world,const std::array<double,3>& eye){
 if(!r.waterEffectsReady){
  using P=std::array<float,3>;
  for(unsigned kind=0;kind<2;++kind){
   PlantGeometry mesh;
   const std::array<P,4> points=kind==0?std::array<P,4>{P{-.65f,0,0},P{.65f,0,0},P{.65f,.9f,0},P{-.65f,.9f,0}}:std::array<P,4>{P{-1.2f,0,1.2f},P{1.2f,0,1.2f},P{1.2f,0,-1.2f},P{-1.2f,0,-1.2f}};
   for(unsigned i=0;i<4;++i){auto p=points[i];mesh.vertices.push_back({p[0],p[1],p[2],float(i==1||i==2),float(i>=2),(kind==0?4u:2u)|((25+kind)<<3)});}
   mesh.indices={0,1,2,2,3,0};if(!uploadFeaturePrototype(r.waterFx[kind],mesh))return false;
  }
  r.waterEffectsReady=true;r.waterEffectsDirty=true;
 }
 HorizonKey anchor{int(std::floor(eye[0]/4)),int(std::floor(eye[2]/4))};
 if(!r.waterEffectsDirty&&r.waterEffectAnchor==anchor&&std::abs(eye[1]-r.waterEffectEyeY)<4)return true;
 auto effects=gatherWaterfallEffects(world,eye,96,r.horizon.source);
 effects.crests.insert(effects.crests.end(),effects.spray.begin(),effects.spray.end());
 if(!uploadFeatureInstances(r.waterFx[0],effects.crests)||!uploadFeatureInstances(r.waterFx[1],effects.impacts))return false;
 r.waterEffectAnchor=anchor;r.waterEffectEyeY=eye[1];r.waterEffectsDirty=false;return glGetError()==GL_NO_ERROR;
}
void drawWaterEffects(const RendererState& r,const std::array<float,3>& right,RenderCounters& counters){
 if(!r.waterEffectsReady||r.debugMaterialOutput)return;
 glUseProgram(r.shaderProgram);glUniform1i(r.featureLocation,GL_TRUE);glUniform1i(r.instancedLocation,GL_TRUE);glUniform1i(r.waterEffectLocation,GL_TRUE);glUniform3fv(r.billboardLocation,1,right.data());
 const int frames[2]{textureAnimationLayer(AnimatedTexture::Foam,r.animationSeconds),textureAnimationLayer(AnimatedTexture::Ripple,r.animationSeconds)};glUniform2iv(r.waterEffectFramesLocation,1,frames);
 const glm::mat4 model(1);glUniformMatrix4fv(r.modelLocation,1,GL_FALSE,glm::value_ptr(model));
 glDisable(GL_CULL_FACE);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);
 for(auto& gpu:r.waterFx)if(gpu.instanceCount){glBindVertexArray(gpu.vao);glDrawElementsInstanced(GL_TRIANGLES,gpu.count,GL_UNSIGNED_INT,nullptr,gpu.instanceCount);recordIndexedDraw(counters,std::size_t(gpu.count)*gpu.instanceCount);}
 glDepthMask(GL_TRUE);glDisable(GL_BLEND);glEnable(GL_CULL_FACE);glUniform1i(r.featureLocation,GL_FALSE);glUniform1i(r.instancedLocation,GL_FALSE);glUniform1i(r.waterEffectLocation,GL_FALSE);
}
void releaseWaterEffects(RendererState& r){for(auto& gpu:r.waterFx)releaseFeaturePrototype(gpu);r.waterEffectsReady=false;r.waterEffectsDirty=true;}
