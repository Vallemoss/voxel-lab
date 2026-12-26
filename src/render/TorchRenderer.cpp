// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TorchRenderer.hpp"
#include "ShaderProgram.hpp"
#include "FlameAnimation.hpp"
#include "Renderer.hpp"
#include "SceneSpace.hpp"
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
 uniform mat4 transform;uniform mat3 normalTransform;out vec2 uv;out vec3 n;
 void main(){gl_Position=transform*vec4(position,1);uv=texcoord;n=normalize(normalTransform*normal);}
 )";
 const char* fs=R"(#version 330 core
 in vec2 uv;in vec3 n;uniform sampler2D image;uniform bool formLight;out vec4 color;
 void main(){vec4 b=texture(image,uv);if(b.a<.5)discard;color=vec4(b.rgb*(formLight?(.7+.3*max(n.y,0.)):1.),b.a);}
 )";
 program=makeRenderProgram(vs,fs);if(!program)return false;
 texture=imageTexture("assets/ui/torch_low.png",32,32);if(!texture){release();return false;}
 glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
 glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(TorchVertex),nullptr);glEnableVertexAttribArray(0);
 glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(TorchVertex),reinterpret_cast<void*>(3*sizeof(float)));glEnableVertexAttribArray(1);
 glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,sizeof(TorchVertex),reinterpret_cast<void*>(5*sizeof(float)));glEnableVertexAttribArray(2);
 glBindVertexArray(0);
 const char* fvs=R"(#version 330 core
 layout(location=0)in vec3 center;layout(location=1)in vec2 texcoord;layout(location=2)in vec3 offset;
 uniform mat4 transform;uniform vec3 right;out vec2 uv;
 void main(){gl_Position=transform*vec4(center+right*offset.x+vec3(0,offset.y,0),1);uv=texcoord;}
 )";
 const char* ffs=R"(#version 330 core
 in vec2 uv;uniform sampler2D image;uniform int frame;out vec4 color;
 void main(){vec4 b=texture(image,vec2((uv.x+float(frame))/8.,uv.y));if(b.a<.5)discard;color=b;}
 )";
 flameProgram=makeRenderProgram(fvs,ffs);flameTexture=imageTexture("assets/ui/flame_low.png",256,32);
 if(!flameProgram||!flameTexture){release();return false;}
 glGenVertexArrays(1,&flameVao);glGenBuffers(1,&flameVbo);glBindVertexArray(flameVao);glBindBuffer(GL_ARRAY_BUFFER,flameVbo);
 glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(TorchVertex),nullptr);glEnableVertexAttribArray(0);
 glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(TorchVertex),reinterpret_cast<void*>(3*sizeof(float)));glEnableVertexAttribArray(1);
 glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,sizeof(TorchVertex),reinterpret_cast<void*>(5*sizeof(float)));glEnableVertexAttribArray(2);
 glBindVertexArray(0);return glGetError()==GL_NO_ERROR;
}
bool TorchRenderer::rebuild(const World& world){
 instances=gatherWorldTorches(world);std::vector<TorchVertex> all;
 for(const auto& i:instances){
  const auto p=worldToRenderPoint({double(i.position.x),double(i.position.y),double(i.position.z)});
  auto body=buildTorchBody(i.type);for(auto& v:body){v.x+=p[0];v.y+=p[1];v.z+=p[2];}
  all.insert(all.end(),body.begin(),body.end());
 }
 placedCount=GLsizei(all.size());auto held=buildTorchBody(BlockType::Torch);heldCount=GLsizei(held.size());all.insert(all.end(),held.begin(),held.end());
 glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(all.size()*sizeof(TorchVertex)),all.data(),GL_DYNAMIC_DRAW);
 std::vector<TorchVertex> flames;
 const auto quad=[&](std::array<float,3> p){
  for(unsigned i:{0u,1u,2u,2u,3u,0u}){
   const bool r=i==1||i==2,top=i>=2;
   flames.push_back({p[0],p[1],p[2],r?.999f:.001f,top?.001f:.999f,r?.19f:-.19f,top?.46f:0.f,0});
  }
 };
 for(const auto& i:instances){auto p=worldToRenderPoint({double(i.position.x),double(i.position.y),double(i.position.z)});
  auto center=torchFlameCenter(i.type);quad({float(p[0])+center[0],float(p[1])+center[1],float(p[2])+center[2]});}
 placedFlames=GLsizei(flames.size());quad(torchFlameCenter(BlockType::Torch));
 glBindBuffer(GL_ARRAY_BUFFER,flameVbo);glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(flames.size()*sizeof(TorchVertex)),flames.data(),GL_DYNAMIC_DRAW);
 return glGetError()==GL_NO_ERROR;
}
void TorchRenderer::draw(const CameraState& c,int width,int height,bool held,double seconds,RenderCounters& counts,const RendererState* scene){
 if(!program||width<=0||height<=0)return;
 const auto projection=glm::perspectiveRH_NO(glm::radians(scene?scene->verticalFovDegrees:45.f),float(width)/height,scene?scene->nearPlane:.1f,scene?scene->farPlane:100.f);
 const auto view=glm::lookAtRH(c.position,c.position+cameraForward(c),c.worldUp);
 glUseProgram(program);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);glUniform1i(glGetUniformLocation(program,"image"),0);glBindVertexArray(vao);
 glUniform1i(glGetUniformLocation(program,"formLight"),scene&&scene->environment.effectsEnabled&&scene->environment.lightingEnabled);
 const auto submit=[&](glm::mat4 t,glm::mat3 normal,int first,int count){if(!count)return;glUniformMatrix3fv(glGetUniformLocation(program,"normalTransform"),1,GL_FALSE,glm::value_ptr(normal));glUniformMatrix4fv(glGetUniformLocation(program,"transform"),1,GL_FALSE,glm::value_ptr(t));glDrawArrays(GL_TRIANGLES,first,count);++counts.drawCalls;counts.nonIndexedTriangles+=count/3;};
 submit(projection*view,glm::mat3(1),0,placedCount);
 const auto flame=[&](glm::mat4 transform,glm::vec3 right,int first,int count){
  if(!count)return;
  glUseProgram(flameProgram);glBindVertexArray(flameVao);glBindTexture(GL_TEXTURE_2D,flameTexture);
  glUniform1i(glGetUniformLocation(flameProgram,"image"),0);glUniform1i(glGetUniformLocation(flameProgram,"frame"),int(torchFlameFrame(seconds)));
  glUniform3fv(glGetUniformLocation(flameProgram,"right"),1,glm::value_ptr(right));
  glUniformMatrix4fv(glGetUniformLocation(flameProgram,"transform"),1,GL_FALSE,glm::value_ptr(transform));
  const bool culled=glIsEnabled(GL_CULL_FACE);
  glDisable(GL_CULL_FACE);glDrawArrays(GL_TRIANGLES,first,count);if(culled)glEnable(GL_CULL_FACE);
  ++counts.drawCalls;counts.nonIndexedTriangles+=count/3;
 };
 const auto right=glm::normalize(glm::cross(cameraForward(c),c.worldUp));
 flame(projection*view,right,0,placedFlames);
 if(held){
  glClear(GL_DEPTH_BUFFER_BIT);
  const auto pose=torchHeldPose(width,height);
  auto model=glm::translate(glm::mat4(1),glm::vec3(pose.x,pose.y,pose.z));
  model=glm::rotate(model,glm::radians(pose.rollDegrees),glm::vec3(0,0,1));model=glm::scale(model,glm::vec3(pose.scale));
  glUseProgram(program);glBindVertexArray(vao);glBindTexture(GL_TEXTURE_2D,texture);
  const auto heldProjection=glm::perspectiveRH_NO(glm::radians(45.f),float(width)/height,.05f,100.f);
  submit(heldProjection*model,glm::mat3(model),placedCount,heldCount);
  flame(heldProjection*model,{1,0,0},placedFlames,6);
 }
 glBindVertexArray(0);glUseProgram(0);
}
void TorchRenderer::release(){glDeleteProgram(flameProgram);glDeleteVertexArrays(1,&flameVao);glDeleteBuffers(1,&flameVbo);glDeleteTextures(1,&flameTexture);flameProgram=flameVao=flameVbo=flameTexture=0;glDeleteProgram(program);glDeleteVertexArrays(1,&vao);glDeleteBuffers(1,&vbo);glDeleteTextures(1,&texture);program=vao=vbo=texture=0;instances.clear();}
