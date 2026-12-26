// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TorchRenderer.hpp"
#include "ShaderProgram.hpp"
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
 uniform mat4 transform;out vec2 uv;out vec3 n;
 void main(){gl_Position=transform*vec4(position,1);uv=texcoord;n=normal;}
 )";
 const char* fs=R"(#version 330 core
 in vec2 uv;in vec3 n;uniform sampler2D image;out vec4 color;
 void main(){vec4 b=texture(image,uv);if(b.a<.5)discard;color=vec4(b.rgb*(.7+.3*max(n.y,0.)),b.a);}
 )";
 program=makeRenderProgram(vs,fs);if(!program)return false;
 texture=imageTexture("assets/ui/torch_low.png",32,32);if(!texture){release();return false;}
 glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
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
 return glGetError()==GL_NO_ERROR;
}
void TorchRenderer::draw(const CameraState& c,int width,int height,bool held,RenderCounters& counts){
 if(!program||width<=0||height<=0)return;
 const auto projection=glm::perspectiveRH_NO(glm::radians(45.f),float(width)/height,.05f,2000.f);
 const auto view=glm::lookAtRH(c.position,c.position+cameraForward(c),c.worldUp);
 glUseProgram(program);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);glUniform1i(glGetUniformLocation(program,"image"),0);glBindVertexArray(vao);
 const auto submit=[&](glm::mat4 t,int first,int count){if(!count)return;glUniformMatrix4fv(glGetUniformLocation(program,"transform"),1,GL_FALSE,glm::value_ptr(t));glDrawArrays(GL_TRIANGLES,first,count);++counts.drawCalls;counts.nonIndexedTriangles+=count/3;};
 submit(projection*view,0,placedCount);
 if(held){
  glClear(GL_DEPTH_BUFFER_BIT);
  auto model=glm::translate(glm::mat4(1),glm::vec3(.28f,-.18f,-.65f));
  model=glm::rotate(model,glm::radians(-18.f),glm::vec3(0,0,1));model=glm::scale(model,glm::vec3(.7f));
  submit(projection*model,placedCount,heldCount);
 }
 glBindVertexArray(0);glUseProgram(0);
}
void TorchRenderer::release(){glDeleteProgram(program);glDeleteVertexArrays(1,&vao);glDeleteBuffers(1,&vbo);glDeleteTextures(1,&texture);program=vao=vbo=texture=0;instances.clear();}
