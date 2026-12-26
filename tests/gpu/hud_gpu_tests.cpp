// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/HotbarOverlay.hpp"
#include <GLFW/glfw3.h>
#include <cassert>
#include <iostream>
#include <fstream>
#include <filesystem>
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
 for(int s=0;s<9;++s){h.select(s);hud.draw(h,344,100);assert(glGetError()==GL_NO_ERROR);}
 GLint active=0,alphaSrc=0;glGetIntegerv(GL_ACTIVE_TEXTURE,&active);glGetIntegerv(GL_BLEND_SRC_ALPHA,&alphaSrc);assert(active==GL_TEXTURE3&&alphaSrc==GL_SRC_ALPHA);
 assert(hotbarArea(960,540,180).x+344*hotbarArea(960,540,180).scale<=780);
 assert(hotbarArea(343,540).scale==0);assert(hotbarArea(960,540).scale==2);
 if(argc==2){std::ofstream out(argv[1],std::ios::binary);out<<"P6\n960 540\n255\n";for(int y=539;y>=0;--y)out.write(reinterpret_cast<char*>(shown.data()+y*960*3),960*3);assert(out);}
 hud.release();glfwDestroyWindow(w);glfwTerminate();std::cout<<"HUD pixel/state tests passed\n";
}

