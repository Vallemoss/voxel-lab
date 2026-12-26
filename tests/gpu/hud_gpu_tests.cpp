// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/HotbarOverlay.hpp"
#include <GLFW/glfw3.h>
#include <cassert>
#include <iostream>
#include <fstream>
#include <filesystem>
#include "stb_image.h"
#include <cmath>
#include <vector>
int main(int argc,char** argv) {
 assert(glfwInit());glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
 glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
 auto* w=glfwCreateWindow(960,540,"HUD test",nullptr,nullptr);assert(w);glfwMakeContextCurrent(w);assert(gladLoadGL(glfwGetProcAddress));
 HotbarOverlay hud;assert(hud.initialize());Hotbar h;h.select(8);
 glViewport(0,0,960,540);glClearColor(.15,.22,.3,1);glClear(GL_COLOR_BUFFER_BIT);
 glActiveTexture(GL_TEXTURE3);glBlendFuncSeparate(GL_ONE,GL_ZERO,GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);hud.draw(h,960,540);assert(glIsEnabled(GL_DEPTH_TEST)&&glIsEnabled(GL_CULL_FACE));
 std::vector<unsigned char> shown(960*540*3),hidden(shown.size());
 glReadPixels(0,0,960,540,GL_RGB,GL_UNSIGNED_BYTE,shown.data());
 h.advance(2);glClear(GL_COLOR_BUFFER_BIT);hud.draw(h,960,540);glReadPixels(0,0,960,540,GL_RGB,GL_UNSIGNED_BYTE,hidden.data());
 assert(shown!=hidden);assert(glGetError()==GL_NO_ERROR);
 // The idle selected-9 bar must match the isolated approved concept at the display sampling grid.
 int iw=0,ih=0,ic=0;stbi_set_flip_vertically_on_load(false);
 auto* referencePixels=stbi_load("assets/ui/hotbar_concept_isolated.png",&iw,&ih,&ic,4);
 assert(referencePixels&&iw==1328&&ih==208);
 const auto area=hotbarArea(960,540);
 std::size_t compared=0;
 for(int y=0;y<104;++y)for(int x=0;x<664;++x){
  const int sx=2*x+1,sy=207-2*y;
  const auto* source=referencePixels+4*(sy*iw+sx);
  const auto at=3*((area.y+y)*960+area.x+x);
  if(source[3]==255){for(int c=0;c<3;++c)if(std::abs(int(hidden[at+c])-source[c])>1){
   std::cerr<<"Mismatch "<<x<<","<<y<<" source "<<sx<<","<<sy<<" channel "<<c<<" expected "<<int(source[c])<<" actual "<<int(hidden[at+c])<<std::endl;
   assert(false);
  }++compared;}
 }
 stbi_image_free(referencePixels);assert(compared>40000);

 // Every selected slot is composed from immutable artwork and the same translated sprite.
 int bw=0,bh=0,bc=0,sw=0,sh=0,sc=0;
 auto* neutral=stbi_load("assets/ui/hotbar_frame.png",&bw,&bh,&bc,4);
 auto* selector=stbi_load("assets/ui/hotbar_selection.png",&sw,&sh,&sc,4);
 assert(neutral&&selector&&bw==1328&&bh==208&&sw==120&&sh==176);
 for(unsigned slot=0;slot<9;++slot){
  h.select(slot);h.advance(2);glClear(GL_COLOR_BUFFER_BIT);hud.draw(h,960,540);
  glReadPixels(0,0,960,540,GL_RGB,GL_UNSIGNED_BYTE,hidden.data());
  for(int y=0;y<104;++y)for(int x=0;x<664;++x){
   const int sx=2*x+1,sy=207-2*y;
   const auto* expected=neutral+4*(sy*bw+sx);
   const int overlayX=sx-(106+int(slot)*124);
   if(overlayX>=0&&overlayX<sw&&sy<sh){
    const auto* over=selector+4*(sy*sw+overlayX);
    if(over[3])expected=over;
   }
   const auto at=3*((area.y+y)*960+area.x+x);
   if(expected[3]==255)for(int c=0;c<3;++c)assert(std::abs(int(hidden[at+c])-expected[c])<=1);
  }
  assert(glGetError()==GL_NO_ERROR);
 }
 stbi_image_free(neutral);stbi_image_free(selector);
 for(const auto& size:std::array<std::array<int,2>,5>{{{344,100},{352,100},{640,360},{960,540},{1920,1080}}}){
  hud.draw(h,size[0],size[1]);const auto r=hotbarArea(size[0],size[1]);
  assert(r.x>=0&&r.x+HotbarLogicalWidth*r.scale<=size[0]);assert(glGetError()==GL_NO_ERROR);
 }
 GLint active=0,alphaSrc=0;glGetIntegerv(GL_ACTIVE_TEXTURE,&active);glGetIntegerv(GL_BLEND_SRC_ALPHA,&alphaSrc);assert(active==GL_TEXTURE3&&alphaSrc==GL_SRC_ALPHA);
 assert(hotbarArea(960,540,180).x+HotbarLogicalWidth*hotbarArea(960,540,180).scale<=780);
 assert(hotbarArea(343,540).scale==0);assert(hotbarArea(960,540).scale==2);
 if(argc==2){std::ofstream out(argv[1],std::ios::binary);out<<"P6\n960 540\n255\n";for(int y=539;y>=0;--y)out.write(reinterpret_cast<char*>(shown.data()+y*960*3),960*3);assert(out);}
 hud.release();glfwDestroyWindow(w);glfwTerminate();std::cout<<"HUD pixel/state tests passed\n";
}

