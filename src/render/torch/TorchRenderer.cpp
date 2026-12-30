// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TorchRenderer.hpp"
#include "render/ShaderProgram.hpp"
#include "FlameAnimation.hpp"
#include "render/Renderer.hpp"
#include "render/lighting/VoxelLightShader.hpp"
#include <string>
#include "render/SceneSpace.hpp"
#include "app/Camera.hpp"
#include "stb_image.h"
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
namespace {
GLuint imageTexture(const char* path,int expectedWidth,int expectedHeight){
 int w=0,h=0,c=0;stbi_set_flip_vertically_on_load(false);auto* p=stbi_load(path,&w,&h,&c,4);
 if(!p||w!=expectedWidth||h!=expectedHeight){stbi_image_free(p);return 0;}
 GLuint t=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,p);stbi_image_free(p);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);return t;
}
}
bool TorchRenderer::initialize(){
 release();
 const char* vs=R"(#version 330 core
 layout(location=0)in vec3 position;layout(location=1)in vec2 texcoord;layout(location=2)in vec3 normal;
 uniform mat4 transform;uniform mat3 normalTransform;uniform bool heldBody;uniform vec3 heldLightPoint;out vec2 uv;out vec3 n;out vec3 lightPosition;
 void main(){gl_Position=transform*vec4(position,1);uv=texcoord;n=normalize(normalTransform*normal);lightPosition=heldBody?heldLightPoint:position;}
 )";
 const std::string fs=std::string(R"(#version 330 core
 in vec2 uv;in vec3 n;in vec3 lightPosition;uniform sampler2D image;out vec4 color;
 uniform bool lightingEnabled,occlusionEnabled,exteriorHeightfield;
 uniform sampler3D voxelLight,previousVoxelLight;uniform sampler2D skyRoofs;
 uniform vec3 lightMinimum,previousLightMinimum,cameraEye,sunDirection,ambientLight,sunColor;
 uniform vec2 roofMinimum;uniform float skyTransition,caveVisibility;
 )")+VoxelLightFunctions+R"(
 void main(){
  vec4 b=texture(image,uv);if(b.a<.5)discard;
  if(lightingEnabled){
   vec3 normal=normalize(n);vec4 light=occlusionEnabled?worldLight(lightPosition+normal*.03):vec4(1,0,0,0);
   vec3 openLight=ambientLight+sunColor*max(dot(normal,sunDirection),0.)*smoothstep(-.12,.08,sunDirection.y);
   vec3 linear=mix(b.rgb/12.92,pow((b.rgb+.055)/1.055,vec3(2.4)),step(vec3(.04045),b.rgb));
   linear*=voxelIllumination(light,normal,lightPosition,openLight);
   b.rgb=mix(linear*12.92,1.055*pow(max(linear,vec3(0)),vec3(1./2.4))-.055,step(vec3(.0031308),linear));
  }
  color=b;
 }
 )";
 program=makeRenderProgram(vs,fs.c_str());if(!program)return false;
 texture=imageTexture("assets/ui/torch_low.png",32,32);if(!texture){release();return false;}
 glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
 glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(TorchVertex),nullptr);glEnableVertexAttribArray(0);
 glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(TorchVertex),reinterpret_cast<void*>(3*sizeof(float)));glEnableVertexAttribArray(1);
 glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,sizeof(TorchVertex),reinterpret_cast<void*>(5*sizeof(float)));glEnableVertexAttribArray(2);
 glBindVertexArray(0);
 const char* fvs=R"(#version 330 core
 layout(location=0)in vec3 position;layout(location=1)in vec2 texcoord;layout(location=3)in vec3 instancePosition;
 uniform mat4 transform;uniform bool instanced;out vec2 uv;
 void main(){gl_Position=transform*vec4(position+(instanced?instancePosition:vec3(0)),1);uv=texcoord;}
 )";
 const char* ffs=R"(#version 330 core
 in vec2 uv;uniform sampler2D image;out vec4 color;
 void main(){vec4 b=texture(image,uv);if(b.a<.5)discard;color=b;}
 )";
 flameProgram=makeRenderProgram(fvs,ffs);flameTexture=imageTexture("assets/ui/flame_low.png",256,32);
 const char* svs=R"(#version 330 core
 layout(location=0)in vec3 position;layout(location=1)in vec2 texcoord;layout(location=2)in float opacity;
 uniform mat4 transform;out vec2 uv;out float alpha;
 void main(){gl_Position=transform*vec4(position,1);uv=texcoord;alpha=opacity;}
 )";
 const char* sfs=R"(#version 330 core
 in vec2 uv;in float alpha;uniform sampler2D image;out vec4 color;
 void main(){vec4 b=texture(image,uv);color=vec4(b.rgb,b.a*alpha);}
 )";
 smokeProgram=makeRenderProgram(svs,sfs);smokeTexture=imageTexture("assets/ui/smoke_low.png",32,32);
 if(!flameProgram||!flameTexture||!smokeProgram||!smokeTexture){release();return false;}
 std::vector<TorchVertex> prototypes;const auto center=torchFlameCenter(BlockType::Torch);
 for(unsigned frame=0;frame<8;++frame){
  auto vertices=buildTorchFlame(BlockType::Torch,frame);flameRanges[frame]={GLint(prototypes.size()),GLint(vertices.size())};
  for(auto& p:vertices){p.x-=center[0];p.y-=center[1];p.z-=center[2];}prototypes.insert(prototypes.end(),vertices.begin(),vertices.end());
 }
 prototypeBytes=prototypes.size()*sizeof(TorchVertex);
 glGenVertexArrays(1,&flameVao);glGenBuffers(1,&flameVbo);glGenBuffers(1,&flameInstances);glBindVertexArray(flameVao);
 glBindBuffer(GL_ARRAY_BUFFER,flameVbo);glBufferData(GL_ARRAY_BUFFER,prototypeBytes,prototypes.data(),GL_STATIC_DRAW);
 glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(TorchVertex),nullptr);glEnableVertexAttribArray(0);
 glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(TorchVertex),reinterpret_cast<void*>(3*sizeof(float)));glEnableVertexAttribArray(1);
 glBindBuffer(GL_ARRAY_BUFFER,flameInstances);glVertexAttribPointer(3,3,GL_FLOAT,GL_FALSE,3*sizeof(float),nullptr);glEnableVertexAttribArray(3);glVertexAttribDivisor(3,1);
 glGenVertexArrays(1,&smokeVao);glGenBuffers(1,&smokeVbo);glBindVertexArray(smokeVao);glBindBuffer(GL_ARRAY_BUFFER,smokeVbo);
 glBufferData(GL_ARRAY_BUFFER,SmokeParticleLimit*6*6*sizeof(float),nullptr,GL_STREAM_DRAW);
 glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),nullptr);glEnableVertexAttribArray(0);
 glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,6*sizeof(float),reinterpret_cast<void*>(3*sizeof(float)));glEnableVertexAttribArray(1);
 glVertexAttribPointer(2,1,GL_FLOAT,GL_FALSE,6*sizeof(float),reinterpret_cast<void*>(5*sizeof(float)));glEnableVertexAttribArray(2);
 glBindVertexArray(0);return glGetError()==GL_NO_ERROR;
}
bool TorchRenderer::rebuild(const World& world){return rebuild(gatherWorldTorches(world));}
bool TorchRenderer::rebuild(const std::vector<TorchInstance>& torches){
 instances=torches;std::vector<TorchVertex> all;std::vector<std::array<float,3>> centers;centers.reserve(instances.size());
 for(const auto& i:instances){
  const auto p=worldToRenderPoint({double(i.position.x),double(i.position.y),double(i.position.z)});
  auto body=buildTorchBody(i.type);for(auto& v:body){v.x+=p[0];v.y+=p[1];v.z+=p[2];}all.insert(all.end(),body.begin(),body.end());
  const auto center=torchFlameCenter(i.type);centers.push_back({float(p[0])+center[0],float(p[1])+center[1],float(p[2])+center[2]});
 }
 placedCount=GLsizei(all.size());auto held=buildTorchBody(BlockType::Torch);heldCount=GLsizei(held.size());all.insert(all.end(),held.begin(),held.end());
 glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(all.size()*sizeof(TorchVertex)),all.data(),GL_DYNAMIC_DRAW);
 if(centers.empty())centers.push_back({0,0,0}); // Held VAO always has a valid enabled instance attribute.
 glBindBuffer(GL_ARRAY_BUFFER,flameInstances);glBufferData(GL_ARRAY_BUFFER,centers.size()*sizeof(centers[0]),centers.data(),GL_DYNAMIC_DRAW);
 return glGetError()==GL_NO_ERROR;
}
GLint TorchRenderer::uniform(GLuint program,const char* name){
 auto& locations=uniformLocations[program];const auto found=locations.find(name);
 if(found!=locations.end())return found->second;
 const GLint location=glGetUniformLocation(program,name);++uniformQueries;
 locations.emplace(name,location);return location;
}
void TorchRenderer::draw(const CameraState& c,int width,int height,bool held,double seconds,RenderCounters& counts,const RendererState* scene){
 if(!program||width<=0||height<=0)return;
 struct State {
  GLint program,vao,array,active,texture,srcRgb,dstRgb,srcAlpha,dstAlpha,cullMode,frontFace,lightBindings[7];GLboolean depth,cull,blend,write;
  State(){glGetIntegerv(GL_CURRENT_PROGRAM,&program);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&array);glGetIntegerv(GL_ACTIVE_TEXTURE,&active);glActiveTexture(GL_TEXTURE0);glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture);depth=glIsEnabled(GL_DEPTH_TEST);cull=glIsEnabled(GL_CULL_FACE);blend=glIsEnabled(GL_BLEND);glGetBooleanv(GL_DEPTH_WRITEMASK,&write);glGetIntegerv(GL_BLEND_SRC_RGB,&srcRgb);glGetIntegerv(GL_BLEND_DST_RGB,&dstRgb);glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcAlpha);glGetIntegerv(GL_BLEND_DST_ALPHA,&dstAlpha);glGetIntegerv(GL_CULL_FACE_MODE,&cullMode);glGetIntegerv(GL_FRONT_FACE,&frontFace);for(int i=0;i<7;++i){glActiveTexture(GL_TEXTURE2+i);glGetIntegerv(i==1?GL_TEXTURE_BINDING_2D:(i==3||i==5)?GL_TEXTURE_BINDING_2D_ARRAY:GL_TEXTURE_BINDING_3D,&lightBindings[i]);}glActiveTexture(GL_TEXTURE0);}
  ~State(){glUseProgram(program);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,array);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);for(int i=0;i<7;++i){glActiveTexture(GL_TEXTURE2+i);glBindTexture(i==1?GL_TEXTURE_2D:(i==3||i==5)?GL_TEXTURE_2D_ARRAY:GL_TEXTURE_3D,lightBindings[i]);}glActiveTexture(active);glDepthMask(write);glCullFace(cullMode);glFrontFace(frontFace);glBlendFuncSeparate(srcRgb,dstRgb,srcAlpha,dstAlpha);if(depth)glEnable(GL_DEPTH_TEST);else glDisable(GL_DEPTH_TEST);if(cull)glEnable(GL_CULL_FACE);else glDisable(GL_CULL_FACE);if(blend)glEnable(GL_BLEND);else glDisable(GL_BLEND);}
 } state;
 glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDisable(GL_BLEND);glEnable(GL_CULL_FACE);glCullFace(GL_BACK);glFrontFace(GL_CCW);
 const auto projection=glm::perspectiveRH_NO(glm::radians(scene?scene->verticalFovDegrees:45.f),float(width)/height,scene?scene->nearPlane:.1f,scene?scene->farPlane:100.f);
 const auto view=glm::lookAtRH(c.position,c.position+cameraForward(c),c.worldUp);
 glUseProgram(program);
 const auto sun=sampleCelestialLighting(scene?scene->environment.clock.phase:.5);
 glUniform1i(uniform(program,"voxelLight"),2);glUniform1i(uniform(program,"skyRoofs"),3);glUniform1i(uniform(program,"previousVoxelLight"),4);
 glUniform1i(uniform(program,"staticLightPages"),5);glUniform1i(uniform(program,"staticLightIndex"),6);glUniform1i(uniform(program,"staticLightReady"),scene&&scene->staticLightReady);
 if(scene){glUniform3fv(uniform(program,"staticLightMinimum"),1,scene->staticLightMinimum.data());glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_2D_ARRAY,scene->staticLightPages);glActiveTexture(GL_TEXTURE6);glBindTexture(GL_TEXTURE_3D,scene->staticLightIndex);glActiveTexture(GL_TEXTURE0);}
 glUniform1i(uniform(program,"cachedSkyPages"),7);glUniform1i(uniform(program,"cachedSkyIndex"),8);glUniform1i(uniform(program,"cachedSkyReady"),scene&&scene->cachedSkyReady);
 if(scene){glUniform3fv(uniform(program,"cachedSkyMinimum"),1,scene->cachedSkyMinimum.data());glActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_2D_ARRAY,scene->cachedSkyPages);glActiveTexture(GL_TEXTURE8);glBindTexture(GL_TEXTURE_3D,scene->cachedSkyIndex);glActiveTexture(GL_TEXTURE0);}
 glUniform1i(uniform(program,"lightingEnabled"),scene&&scene->environment.effectsEnabled&&scene->environment.lightingEnabled);
 glUniform1i(uniform(program,"occlusionEnabled"),scene&&scene->occlusionReady);
 glUniform1i(uniform(program,"exteriorHeightfield"),0);
 glUniform3fv(uniform(program,"cameraEye"),1,glm::value_ptr(c.position));
 glUniform3fv(uniform(program,"heldLightPoint"),1,glm::value_ptr(c.position));
 glUniform3fv(uniform(program,"sunDirection"),1,sun.direction.data());glUniform3fv(uniform(program,"ambientLight"),1,sun.ambient.data());glUniform3fv(uniform(program,"sunColor"),1,sun.color.data());
 glUniform1f(uniform(program,"caveVisibility"),scene?std::clamp(scene->environment.caveVisibility,0.f,.12f):0);
 glUniform1f(uniform(program,"skyTransition"),scene?scene->skyTransition:1);
 if(scene&&scene->occlusionReady){
  glUniform1i(uniform(program,"voxelLight"),2);glUniform1i(uniform(program,"skyRoofs"),3);glUniform1i(uniform(program,"previousVoxelLight"),4);
  glUniform3fv(uniform(program,"lightMinimum"),1,scene->localLightMinimum.data());glUniform3fv(uniform(program,"previousLightMinimum"),1,scene->previousLightMinimum.data());glUniform2fv(uniform(program,"roofMinimum"),1,scene->skyRoofMinimum.data());
  glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_3D,scene->localLightTexture);glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,scene->skyRoofTexture);glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_3D,scene->previousLightTexture);glActiveTexture(GL_TEXTURE0);
 }
 const auto body=[&](glm::mat4 transform,glm::mat3 normal,int first,int count,bool heldBody){
  if(!count)return;
  glUseProgram(program);glBindVertexArray(vao);glBindTexture(GL_TEXTURE_2D,texture);
  glUniform1i(uniform(program,"image"),0);glUniform1i(uniform(program,"heldBody"),heldBody);
  glUniformMatrix3fv(uniform(program,"normalTransform"),1,GL_FALSE,glm::value_ptr(normal));glUniformMatrix4fv(uniform(program,"transform"),1,GL_FALSE,glm::value_ptr(transform));
  glDrawArrays(GL_TRIANGLES,first,count);++counts.drawCalls;counts.nonIndexedTriangles+=count/3;
 };
 const auto range=flameRanges[torchFlameFrame(seconds)];
 const auto flame=[&](glm::mat4 transform,bool instanced,int count){
  if(!count)return;
  glUseProgram(flameProgram);glBindVertexArray(flameVao);glBindTexture(GL_TEXTURE_2D,flameTexture);
  glUniform1i(uniform(flameProgram,"image"),0);glUniform1i(uniform(flameProgram,"instanced"),instanced);
  glUniformMatrix4fv(uniform(flameProgram,"transform"),1,GL_FALSE,glm::value_ptr(transform));
  glEnable(GL_CULL_FACE);glDrawArraysInstanced(GL_TRIANGLES,range[0],range[1],count);if(state.cull)glEnable(GL_CULL_FACE);
  ++counts.drawCalls;counts.nonIndexedTriangles+=std::size_t(range[1]/3)*count;
 };
 smokeCount=smokeSources=0;
 const auto smoke=[&](const TorchSmokeBatch& batch,glm::mat4 transform,glm::vec3 right,glm::vec3 up,std::array<double,3> offset){
  if(!batch.count)return;
  std::array<std::array<float,6>,SmokeParticleLimit*6> vertices;unsigned at=0;
  for(unsigned n=0;n<batch.count;++n){const auto& p=batch.particles[n];
   const auto center=glm::vec3(p.position[0]-offset[0],p.position[1]-offset[1],p.position[2]-offset[2]);
   for(unsigned i:{0u,1u,2u,2u,3u,0u}){const bool r=i==1||i==2,top=i>=2;const auto point=center+(right*(r?.5f:-.5f)+up*(top?.5f:-.5f))*p.diameter;
    const float u=(float(p.frame%2)+(r?.999f:.001f))*.5f,v=(float(p.frame/2)+(top?.001f:.999f))*.5f;
    vertices[at++]={point.x,point.y,point.z,u,v,p.alpha};}
  }
  glUseProgram(smokeProgram);glBindVertexArray(smokeVao);glBindBuffer(GL_ARRAY_BUFFER,smokeVbo);glBufferSubData(GL_ARRAY_BUFFER,0,at*sizeof(vertices[0]),vertices.data());glBindTexture(GL_TEXTURE_2D,smokeTexture);
  glUniform1i(uniform(smokeProgram,"image"),0);glUniformMatrix4fv(uniform(smokeProgram,"transform"),1,GL_FALSE,glm::value_ptr(transform));
  glDisable(GL_CULL_FACE);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);
  glDrawArrays(GL_TRIANGLES,0,at);glDepthMask(GL_TRUE);glDisable(GL_BLEND);if(state.cull)glEnable(GL_CULL_FACE);
  ++counts.drawCalls;counts.nonIndexedTriangles+=at/3;smokeCount+=batch.count;smokeSources+=batch.sources;
 };
 body(projection*view,glm::mat3(1),0,placedCount,false);flame(projection*view,true,int(instances.size()));
 const bool smokeEnabled=scene&&scene->environment.effectsEnabled;
 const auto right=glm::normalize(glm::cross(cameraForward(c),c.worldUp));const auto up=glm::normalize(glm::cross(right,cameraForward(c)));
 if(smokeEnabled){const auto eye=renderToWorldPoint({c.position.x,c.position.y,c.position.z});const auto batch=gatherTorchSmoke(instances,eye,seconds,held?SmokeParticleLimit-2:SmokeParticleLimit,held?SmokeSourceLimit-1:SmokeSourceLimit);const auto origin=renderToWorldPoint({0,0,0});smoke(batch,projection*view,right,up,origin);}
 if(held){
  glClear(GL_DEPTH_BUFFER_BIT);const auto pose=torchHeldPose(width,height);
  auto model=glm::translate(glm::mat4(1),glm::vec3(pose.x,pose.y,pose.z));model=glm::rotate(model,glm::radians(pose.rollDegrees),glm::vec3(0,0,1));model=glm::scale(model,glm::vec3(pose.scale));
  const auto heldProjection=glm::perspectiveRH_NO(glm::radians(45.f),float(width)/height,.05f,100.f);
  body(heldProjection*model,glm::transpose(glm::mat3(view))*glm::mat3(model),placedCount,heldCount,true);
  const auto anchor=torchFlameCenter(BlockType::Torch);const auto attachment=glm::vec3(model*glm::vec4(anchor[0],anchor[1],anchor[2],1));
  const auto fireModel=glm::scale(glm::translate(glm::mat4(1),attachment),glm::vec3(pose.scale));flame(heldProjection*fireModel,false,1);
  if(smokeEnabled){const TorchInstance source{{0,0,0},BlockType::Torch};const auto batch=gatherTorchSmoke(std::span<const TorchInstance>(&source,1),{0,0,0},seconds,2,1);smoke(batch,heldProjection*fireModel,{1,0,0},{0,1,0},{anchor[0],anchor[1],anchor[2]});}
 }
}
void TorchRenderer::release(){
 uniformLocations.clear();uniformQueries=0;
 glDeleteProgram(smokeProgram);glDeleteVertexArrays(1,&smokeVao);glDeleteBuffers(1,&smokeVbo);glDeleteTextures(1,&smokeTexture);smokeProgram=smokeVao=smokeVbo=smokeTexture=0;
 glDeleteProgram(flameProgram);glDeleteVertexArrays(1,&flameVao);glDeleteBuffers(1,&flameVbo);glDeleteBuffers(1,&flameInstances);glDeleteTextures(1,&flameTexture);flameProgram=flameVao=flameVbo=flameInstances=flameTexture=0;
 glDeleteProgram(program);glDeleteVertexArrays(1,&vao);glDeleteBuffers(1,&vbo);glDeleteTextures(1,&texture);program=vao=vbo=texture=0;instances.clear();smokeCount=smokeSources=0;prototypeBytes=0;
}
