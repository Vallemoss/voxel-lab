// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "HotbarOverlay.hpp"
#include "render/ShaderProgram.hpp"
#include "stb_image.h"
#include <cmath>
namespace {
GLuint loadUiTexture(const char* path,int width,int height) {
 int w=0,h=0,channels=0;
 stbi_set_flip_vertically_on_load(false);
 auto* pixels=stbi_load(path,&w,&h,&channels,STBI_rgb_alpha);
 if(!pixels||w!=width||h!=height){stbi_image_free(pixels);return 0;}
 GLuint texture=0;glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
 stbi_image_free(pixels);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,0);
 return texture;
}
}
bool HotbarOverlay::initialize() {
 release();
 const char* vertex=R"(#version 330 core
 out vec2 uv;uniform vec4 area,source;
 const vec2 p[6]=vec2[6](vec2(0,0),vec2(1,0),vec2(1,1),vec2(0,0),vec2(1,1),vec2(0,1));
 void main(){vec2 q=p[gl_VertexID];uv=source.xy+vec2(q.x,1-q.y)*source.zw;
 gl_Position=vec4(area.xy+q*area.zw,0,1);}
 )";
 const char* fragment=R"(#version 330 core
 in vec2 uv;out vec4 color;uniform sampler2D image;uniform float opacity;uniform int unavailable;uniform bool combat;
 void main(){ivec2 size=textureSize(image,0);ivec2 p=ivec2(floor(uv*vec2(size)+vec2(.001)));color=texelFetch(image,clamp(p,ivec2(0),size-1),0);color.a*=opacity;
 if(size.x==1328 && p.x>=110 && p.x<1222 && p.y>=33 && p.y<136){
     int slot=(p.x-110)/124;
     if((p.x-110)%124<112 && (unavailable & (1<<slot))!=0)
         color.rgb=mix(color.rgb,vec3(.13,.075,.08),combat?1.:.72);
 }}
 )";
 program=makeRenderProgram(vertex,fragment);if(!program)return false;
 areaLocation=glGetUniformLocation(program,"area");
 sourceLocation=glGetUniformLocation(program,"source");
 opacityLocation=glGetUniformLocation(program,"opacity");
 glGenVertexArrays(1,&vao);
 glActiveTexture(GL_TEXTURE0);
 textures[0]=loadUiTexture("assets/ui/hotbar_frame.png",1328,208);
 textures[1]=loadUiTexture("assets/ui/hotbar_selection.png",120,176);
 textures[2]=loadUiTexture("assets/ui/hotbar_names.png",384,720);
 if(!vao||!textures[0]||!textures[1]||!textures[2]||areaLocation<0||sourceLocation<0||opacityLocation<0||glGetError()!=GL_NO_ERROR){
  release();return false;
 }
 return true;
}
void HotbarOverlay::draw(const Hotbar& h,int width,int height,int reservedRight) const {
 const auto a=hotbarArea(width,height,reservedRight);
 if(!a.scale||!program||h.selected>=9)return;
 GLint oldActive=0,oldTexture=0,oldProgram=0,oldVao=0;
 glGetIntegerv(GL_ACTIVE_TEXTURE,&oldActive);glActiveTexture(GL_TEXTURE0);
 glGetIntegerv(GL_TEXTURE_BINDING_2D,&oldTexture);
 glGetIntegerv(GL_CURRENT_PROGRAM,&oldProgram);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&oldVao);
 const bool depth=glIsEnabled(GL_DEPTH_TEST),cull=glIsEnabled(GL_CULL_FACE),blend=glIsEnabled(GL_BLEND);
 GLint src=0,dst=0,srcA=0,dstA=0,eq=0,eqA=0;
 glGetIntegerv(GL_BLEND_SRC_RGB,&src);glGetIntegerv(GL_BLEND_DST_RGB,&dst);
 glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcA);glGetIntegerv(GL_BLEND_DST_ALPHA,&dstA);
 glGetIntegerv(GL_BLEND_EQUATION_RGB,&eq);glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&eqA);
 glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glEnable(GL_BLEND);
 glBlendEquation(GL_FUNC_ADD);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 glUseProgram(program);glBindVertexArray(vao);glUniform1i(glGetUniformLocation(program,"image"),0);
 const auto quad=[&](GLuint texture,float x,float y,float w,float h,float v,float vSize,float opacity){
  // Snap at the display grid; source artwork is never resampled or rewritten on the CPU.
  x=std::round(x);y=std::round(y);w=std::round(w);h=std::round(h);
  glBindTexture(GL_TEXTURE_2D,texture);
  glUniform4f(areaLocation,2*x/width-1,2*y/height-1,2*w/width,2*h/height);
  glUniform4f(sourceLocation,0,v,1,vSize);glUniform1f(opacityLocation,opacity);
  glDrawArrays(GL_TRIANGLES,0,6);
 };
 glUniform1i(glGetUniformLocation(program,"unavailable"),int(h.unavailable));
 glUniform1i(glGetUniformLocation(program,"combat"),h.combat);
 const float unit=a.width/1328.f;
 quad(textures[0],float(a.x),float(a.y),float(a.width),float(a.height),0,1,1);
 const float selectionX=a.x+(106+124*int(h.selected))*unit;
 quad(textures[1],selectionX,a.y+32*unit,120*unit,176*unit,0,1,1);
 if(!h.combat&&h.nameAlpha()>0){
  const auto label=hotbarLabelArea(a,h.selected,width,reservedRight);
  quad(textures[2],float(label.x),float(label.y),float(label.width),float(label.height),float(h.selected)/9,1.f/9,h.nameAlpha());
 }
 glBindTexture(GL_TEXTURE_2D,oldTexture);glActiveTexture(oldActive);
 glUseProgram(oldProgram);glBindVertexArray(oldVao);
 glBlendFuncSeparate(src,dst,srcA,dstA);glBlendEquationSeparate(eq,eqA);
 if(depth)glEnable(GL_DEPTH_TEST);
 if(cull)glEnable(GL_CULL_FACE);
 if(!blend)glDisable(GL_BLEND);
}
void HotbarOverlay::release() {
 glDeleteProgram(program);glDeleteVertexArrays(1,&vao);
 glDeleteTextures(GLsizei(textures.size()),textures.data());
 textures={};program=vao=0;areaLocation=sourceLocation=opacityLocation=-1;
}
