// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.
#include "render/hud/HotbarOverlay.hpp"
#include "render/hud/StatsOverlay.hpp"
#include <GLFW/glfw3.h>
#include "stb_image.h"
#include <cassert>
#include <cmath>
#include <vector>
#include <fstream>
#include <iostream>
#include <filesystem>
struct Image {int width=0,height=0;unsigned char* pixels=nullptr;Image(const char* path){int c;pixels=stbi_load(path,&width,&height,&c,4);assert(pixels);}~Image(){stbi_image_free(pixels);}};
int main(int argc,char** argv){
 assert(glfwInit());glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);glfwWindowHint(GLFW_VISIBLE,GL_FALSE);
 auto* window=glfwCreateWindow(64,64,"HUD regression",nullptr,nullptr);assert(window);glfwMakeContextCurrent(window);assert(gladLoadGL(glfwGetProcAddress));
 stbi_set_flip_vertically_on_load(false);Image frame("assets/ui/hotbar_frame.png"),selector("assets/ui/hotbar_selection.png"),names("assets/ui/hotbar_names.png");
 Image isolated("assets/ui/hotbar_concept_isolated.png");
 HotbarOverlay hud;assert(hud.initialize());Hotbar hotbar;
 constexpr unsigned char background[3]{31,53,79};std::size_t checked=0;
 for(auto size:std::array<std::array<int,2>,4>{{{1920,1080},{1280,720},{960,540},{640,360}}}){
  const int width=size[0],height=size[1];GLuint fbo=0,color=0;glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);glGenTextures(1,&color);glBindTexture(GL_TEXTURE_2D,color);glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,width,height,0,GL_RGB,GL_UNSIGNED_BYTE,nullptr);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,color,0);assert(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);glReadBuffer(GL_COLOR_ATTACHMENT0);glViewport(0,0,width,height);
  std::vector<unsigned char> shown(width*height*3);
  for(int reserved:{0,180})for(unsigned slot=0;slot<9;++slot)for(double opacity:{0.,.5,1.}){
   hotbar.selected=slot;hotbar.nameSeconds=opacity*.3;glClearColor(background[0]/255.f,background[1]/255.f,background[2]/255.f,1);glClear(GL_COLOR_BUFFER_BIT);
   glActiveTexture(GL_TEXTURE3);glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glEnable(GL_BLEND);glBlendEquationSeparate(GL_FUNC_REVERSE_SUBTRACT,GL_FUNC_SUBTRACT);glBlendFuncSeparate(GL_ONE,GL_ZERO,GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
   hud.draw(hotbar,width,height,reserved);glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,shown.data());
   GLint active,src,eq;glGetIntegerv(GL_ACTIVE_TEXTURE,&active);glGetIntegerv(GL_BLEND_SRC_ALPHA,&src);glGetIntegerv(GL_BLEND_EQUATION_RGB,&eq);assert(active==GL_TEXTURE3&&src==GL_SRC_ALPHA&&eq==GL_FUNC_REVERSE_SUBTRACT&&glIsEnabled(GL_DEPTH_TEST)&&glIsEnabled(GL_CULL_FACE)&&glIsEnabled(GL_BLEND));
   const auto area=hotbarArea(width,height,reserved);const auto label=hotbarLabelArea(area,slot,width,reserved);const float unit=area.width/1328.f;
   struct Quad {const Image* image;int x,y,w,h,sy,sh;double alpha;};
   const Quad quads[]{{&frame,area.x,area.y,area.width,area.height,0,208,1},{&selector,int(std::round(area.x+(106+124*slot)*unit)),int(std::round(area.y+32*unit)),int(std::round(120*unit)),int(std::round(176*unit)),0,176,1},{&names,label.x,label.y,label.width,label.height,int(slot)*80,80,opacity}};
   const int xmin=std::min(area.x,label.x),xmax=std::max(area.x+area.width,label.x+label.width),ymax=label.y+label.height;
   for(int y=area.y;y<ymax;++y)for(int x=xmin;x<xmax;++x){
    double expected[3]{double(background[0]),double(background[1]),double(background[2])};
    for(const auto& q:quads)if(x>=q.x&&x<q.x+q.w&&y>=q.y&&y<q.y+q.h&&q.alpha>0){
     const int sx=std::clamp(int(std::floor((x-q.x+.5)*q.image->width/q.w+.001)),0,q.image->width-1),sy=std::clamp(q.sy+int(std::floor((1-(y-q.y+.5)/q.h)*q.sh+.001)),q.sy,q.sy+q.sh-1);
     const auto* p=q.image->pixels+4*(sy*q.image->width+sx);const double a=p[3]/255.*q.alpha;for(int c=0;c<3;++c)expected[c]=std::round(p[c]*a+expected[c]*(1-a));
    }
    const auto at=3*(y*width+x);for(int c=0;c<3;++c)if(std::abs(int(shown[at+c])-expected[c])>2){std::cerr<<"HUD sample mismatch "<<width<<"x"<<height<<" slot "<<slot<<" opacity "<<opacity<<" at "<<x<<","<<y<<" expected "<<expected[c]<<" got "<<int(shown[at+c])<<'\n';assert(false);}++checked;
   }
   if(reserved==0&&slot==8&&opacity==0){
    for(int y=0;y<area.height;++y)for(int x=0;x<area.width;++x){
     const int sx=std::clamp(int(std::floor((x+.5)*1328/area.width+.001)),0,1327),sy=std::clamp(int(std::floor((1-(y+.5)/area.height)*208+.001)),0,207);
     int rx=sx,ry=sy;bool referenceValid=sx<1098||sx>=1218||sy>=176;
     const auto& selection=quads[1];
     const int px=area.x+x,py=area.y+y;
     if(px>=selection.x&&px<selection.x+selection.w&&py>=selection.y&&py<selection.y+selection.h){
      const int ux=std::clamp(int(std::floor((px-selection.x+.5)*120/selection.w+.001)),0,119),uy=std::clamp(int(std::floor((1-(py-selection.y+.5)/selection.h)*176+.001)),0,175);
      if(selector.pixels[4*(uy*120+ux)+3]==255){rx=1098+ux;ry=uy;referenceValid=true;}else referenceValid=false;
     }
     const auto* p=isolated.pixels+4*(ry*1328+rx);const auto at=3*((area.y+y)*width+area.x+x);
     // Independently sample the approved crop on each actual snapped sprite grid.
     if(referenceValid&&p[3]==255)for(int c=0;c<3;++c)assert(std::abs(int(shown[at+c])-p[c])<=1);
    }
   }
   if(argc==2&&reserved==0&&slot==8&&opacity==1){const std::filesystem::path root(argv[1]);std::filesystem::create_directories(root);std::ofstream out(root/("hud-"+std::to_string(width)+"x"+std::to_string(height)+".ppm"),std::ios::binary);out<<"P6\n"<<width<<' '<<height<<"\n255\n";for(int y=height-1;y>=0;--y)out.write(reinterpret_cast<const char*>(shown.data()+y*width*3),width*3);assert(out);}
  }
  // Compare real pixels in each context, including a restored combat selection.
  Hotbar mode;
  mode.selected=4;
  mode.nameSeconds=1;
  auto renderMode=[&](){
   glClear(GL_COLOR_BUFFER_BIT);
   hud.draw(mode,width,height,0);
   glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,shown.data());
   return shown;
  };
  const auto available=renderMode();
  mode.unavailable=511;
  const auto empty=renderMode();
  mode.combat=true;
  const auto combat=renderMode();
  mode.nameSeconds=0;
  assert(combat==renderMode());
  const auto bounds=hotbarArea(width,height,0);
  for(int n=0;n<9;++n){
   const int x=bounds.x+(166+n*124)*bounds.width/1328;
   const int y=bounds.y+120*bounds.height/208;
   const int pixel=3*(y*width+x);
   assert(available[pixel]>empty[pixel] && std::abs(int(combat[pixel])-33)<=1);
  }
  StatsOverlay overlay;StreamingDiagnostics streaming{32,12,16,81,225,2,7,3,true};
  const auto panel=makeStatsPanel({60,1,.02,{}},{-12.5,3,4},nullptr,&streaming);
  glActiveTexture(GL_TEXTURE0);assert(overlay.refresh(panel));glDisable(GL_SCISSOR_TEST);overlay.draw(width,height);
  glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo);glReadBuffer(GL_COLOR_ATTACHMENT0);glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,shown.data());
  const auto rect=statsPanelArea(width,height);
  for(int y=0;y<StatsPanel::height*rect.scale;++y)for(int x=0;x<StatsPanel::width*rect.scale;++x){
   const auto& expected=panel.pixels[(StatsPanel::height-1-y/rect.scale)*StatsPanel::width+x/rect.scale];
   const auto at=3*((rect.y+y)*width+rect.x+x);for(int c=0;c<3;++c)assert(shown[at+c]==expected[c]);++checked;
  }
  if(argc==2){const std::filesystem::path root(argv[1]);std::filesystem::create_directories(root);std::ofstream out(root/("streaming-"+std::to_string(width)+"x"+std::to_string(height)+".ppm"),std::ios::binary);out<<"P6\n"<<width<<' '<<height<<"\n255\n";for(int y=height-1;y>=0;--y)out.write(reinterpret_cast<const char*>(shown.data()+y*width*3),width*3);assert(out);}
  overlay.release();
  glBindFramebuffer(GL_FRAMEBUFFER,0);glReadBuffer(GL_BACK);glDeleteTextures(1,&color);glDeleteFramebuffers(1,&fbo);
 }
 assert(checked>1000000&&glGetError()==GL_NO_ERROR);hud.release();glfwDestroyWindow(window);glfwTerminate();std::cout<<"HUD responsive pixel/state tests passed: 4real FBOs x9slots x3alphas x2reserved widths; "<<checked<<" pixels\n";
}
