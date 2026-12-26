// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "HotbarOverlay.hpp"
#include "ShaderProgram.hpp"
#include "BitmapFont.hpp"
#include "Atlas.hpp"
#include "BlockMaterials.hpp"
#include "stb_image.h"
#include <cctype>
namespace {
constexpr int W=344,H=72;
using Color=std::array<unsigned char,4>;
void pixel(std::vector<unsigned char>& p,int x,int y,Color c) {
 if(x<0||x>=W||y<0||y>=H)return;
 std::copy(c.begin(),c.end(),p.begin()+4*(y*W+x));
}
void text(std::vector<unsigned char>& p,int x,int y,std::string_view s,Color c) {
 for(char ch:s){auto g=bitmap_font::glyph(char(std::toupper(static_cast<unsigned char>(ch))));
 for(int yy=0;yy<7;++yy)for(int xx=0;xx<5;++xx)if(g[yy]&(16>>xx))pixel(p,x+xx,y+yy,c);
 x+=6;}
}
}
bool HotbarOverlay::initialize() {
 release();
 int w=0,h=0,n=0;stbi_set_flip_vertically_on_load(false);
 auto* image=stbi_load("assets/ui/hotbar_frame.png",&w,&h,&n,4);
 if(!image||w!=W||h!=56){stbi_image_free(image);return false;}
 base.assign(W*H*4,0);std::copy_n(image,W*56*4,base.data()+W*16*4);stbi_image_free(image);
 std::vector<unsigned char> atlas;if(!loadAtlasLayers("assets/textures/low/atlas.png",16,atlas))return false;
 for(int slot=0;slot<8;++slot) {
  auto type=static_cast<BlockType>(slot+1);
  // Isometric inverse mapping samples the actual material's top and side faces.
  for(int y=0;y<25;++y)for(int x=0;x<25;++x) {
   const float dx=x-12.f,dy=y-7.f;float u=0,v=0,shade=1;unsigned normal=2;bool inside=false;
   if(y<=13){u=(dx/11+dy/6+1)/2;v=(-dx/11+dy/6+1)/2;inside=u>=0&&u<1&&v>=0&&v<1;}
   if(!inside&&x>=1&&x<12){u=(x-1)/11.f;v=(y-(7+u*6))/12.f;normal=4;shade=.82f;inside=v>=0&&v<1;}
   if(!inside&&x>=12&&x<24){u=(x-12)/11.f;v=(y-(13-u*6))/12.f;normal=0;shade=.65f;inside=v>=0&&v<1;}
   if(!inside)continue;
   const unsigned layer=blockFaceLayer(type,normal);
   const int tx=std::clamp(int(u*16),0,15),ty=std::clamp(int((1-v)*16),0,15);
   const auto k=(layer*256+ty*16+tx)*4;
   pixel(base,24+slot*34+x,29+y,{static_cast<unsigned char>(atlas[k]*shade),static_cast<unsigned char>(atlas[k+1]*shade),static_cast<unsigned char>(atlas[k+2]*shade),255});
  }
 }
 // The torch preview uses the same wood/flax/char/copper palette as the model.
 for(int y=0;y<25;++y)for(int x=0;x<25;++x) {
  const int d=x+y-24;
  const int width=y>=10&&y<17?4:2;
  if(std::abs(d)>width||y<4)continue;
  Color c=y<9?Color{255,181,61,255}:y<12?Color{81,44,50,255}:y<17?Color{224,182,106,255}:y==18?Color{189,101,65,255}:Color{159,96,52,255};
  pixel(base,296+x,29+y,c);
 }
 for(int i=0;i<9;++i)text(base,33+i*34,53,std::string(1,char('1'+i)),{242,217,171,255});
 const char* vs=R"(#version 330 core
 out vec2 uv;uniform vec4 area;
 const vec2 p[6]=vec2[6](vec2(0,0),vec2(1,0),vec2(1,1),vec2(0,0),vec2(1,1),vec2(0,1));
 void main(){vec2 q=p[gl_VertexID];uv=vec2(q.x,1-q.y);gl_Position=vec4(area.xy+q*area.zw,0,1);}
 )";
 const char* fs=R"(#version 330 core
 in vec2 uv;out vec4 color;uniform sampler2D image;
 void main(){color=texture(image,uv);}
 )";
 program=makeRenderProgram(vs,fs);if(!program){release();return false;}
 glGenVertexArrays(1,&vao);glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,W,H,0,GL_RGBA,GL_UNSIGNED_BYTE,base.data());
 return glGetError()==GL_NO_ERROR;
}
void HotbarOverlay::draw(const Hotbar& h,int width,int height,int reservedRight) {
 const auto a=hotbarArea(width,height,reservedRight);if(!a.scale||!program)return;
 GLint oldActive=0,oldTexture=0;glGetIntegerv(GL_ACTIVE_TEXTURE,&oldActive);
 glActiveTexture(GL_TEXTURE0);glGetIntegerv(GL_TEXTURE_BINDING_2D,&oldTexture);glBindTexture(GL_TEXTURE_2D,texture);
 const int alpha=int(h.nameAlpha()*255);
 if(h.selected!=lastSlot||alpha!=lastAlpha){
  pixels=base;const int x=20+int(h.selected)*34,y=26;
  for(int i=0;i<32;++i){pixel(pixels,x+i,y,{255,184,49,255});pixel(pixels,x+i,y+35,{255,184,49,255});}
  for(int i=0;i<36;++i){pixel(pixels,x,y+i,{255,184,49,255});pixel(pixels,x+31,y+i,{255,184,49,255});}
  for(int row=0;row<4;++row)for(int col=row;col<7-row;++col)pixel(pixels,x+12+col,20+row,{255,224,166,255});
  if(alpha){std::string_view name=PaletteNames[h.selected];const int tx=(W-int(name.size())*6)/2;
   text(pixels,tx+1,4,name,{20,13,19,static_cast<unsigned char>(alpha)});
   text(pixels,tx,3,name,{250,225,180,static_cast<unsigned char>(alpha)});}
  glTexSubImage2D(GL_TEXTURE_2D,0,0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());lastSlot=h.selected;lastAlpha=alpha;
 }
 // Restore state used by terrain, diagnostics and future menus.
 GLint oldProgram=0,oldVao=0;glGetIntegerv(GL_CURRENT_PROGRAM,&oldProgram);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&oldVao);
 const bool depth=glIsEnabled(GL_DEPTH_TEST),cull=glIsEnabled(GL_CULL_FACE),blend=glIsEnabled(GL_BLEND);
 GLint src=0,dst=0,srcA=0,dstA=0,eq=0,eqA=0;
 glGetIntegerv(GL_BLEND_SRC_RGB,&src);glGetIntegerv(GL_BLEND_DST_RGB,&dst);glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcA);glGetIntegerv(GL_BLEND_DST_ALPHA,&dstA);
 glGetIntegerv(GL_BLEND_EQUATION_RGB,&eq);glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&eqA);glBlendEquation(GL_FUNC_ADD);
 glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 glUseProgram(program);glUniform1i(glGetUniformLocation(program,"image"),0);
 glUniform4f(glGetUniformLocation(program,"area"),2.f*a.x/width-1,2.f*a.y/height-1,2.f*W*a.scale/width,2.f*H*a.scale/height);
 glBindVertexArray(vao);glDrawArrays(GL_TRIANGLES,0,6);
 glUseProgram(oldProgram);glBindVertexArray(oldVao);glBlendFuncSeparate(src,dst,srcA,dstA);glBlendEquationSeparate(eq,eqA);
 glBindTexture(GL_TEXTURE_2D,oldTexture);glActiveTexture(oldActive);
 if(depth)glEnable(GL_DEPTH_TEST);
 if(cull)glEnable(GL_CULL_FACE);
 if(!blend)glDisable(GL_BLEND);
}
void HotbarOverlay::release(){glDeleteProgram(program);glDeleteVertexArrays(1,&vao);glDeleteTextures(1,&texture);program=vao=texture=0;lastSlot=99;lastAlpha=-1;}
