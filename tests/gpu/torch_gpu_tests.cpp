// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/Renderer.hpp"
#include "render/TorchRenderer.hpp"
#include "render/LocalLighting.hpp"
#include "render/HotbarOverlay.hpp"
#include "render/SceneSpace.hpp"
#include "app/Camera.hpp"
#include <GLFW/glfw3.h>
#include <cassert>
#include <chrono>
#include <fstream>
#include <filesystem>
#include <numeric>
#include <iostream>
namespace {
std::vector<unsigned char> frame(const RendererState& r,const CameraState& c){
 glClear(GL_DEPTH_BUFFER_BIT);
 drawFrame(r,c,{},960,540);
 std::vector<unsigned char> p(960*540*3);glReadPixels(0,0,960,540,GL_RGB,GL_UNSIGNED_BYTE,p.data());return p;
}
double luminance(const std::vector<unsigned char>& p){double sum=0;for(auto c:p)sum+=c;return sum/p.size();}
void save(const std::filesystem::path& p,const std::vector<unsigned char>& pixels){
 std::ofstream out(p,std::ios::binary);out<<"P6\n960 540\n255\n";
 for(int y=539;y>=0;--y)out.write(reinterpret_cast<const char*>(pixels.data()+y*960*3),960*3);
 assert(out);
}
}
int main(int argc,char** argv){
 assert(glfwInit());glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
 glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
 auto* w=glfwCreateWindow(960,540,"Torch regression",nullptr,nullptr);assert(w);glfwMakeContextCurrent(w);assert(gladLoadGL(glfwGetProcAddress));glfwSwapInterval(0);
 World world;assert(ensureRegion(world,{0,0,0}));
 for(int y=2;y<=10;++y)for(int z=4;z<=12;++z)for(int x=4;x<=12;++x)
  if(y==2||y==10||x==4||x==12||z==4||z==12)assert(setBlock(world,x,y,z,BlockType::Stone));
 RendererState renderer;renderer.environment.effectsEnabled=true;renderer.environment.skyEnabled=false;renderer.environment.fogEnabled=false;
 assert(initializeRenderer(renderer,world));
 CameraState camera;const auto eye=worldToRenderPoint({8,5,9});camera.position={eye[0],eye[1],eye[2]};camera.yawDegrees=-100;camera.pitchDegrees=-8;
 LocalLighting light;assert(light.update(renderer,world,nullptr,{8,5,9},false,true));
 auto dark=frame(renderer,camera);
 assert(setBlock(world,7,3,7,BlockType::Torch));assert(light.update(renderer,world,nullptr,{8,5,9},false,true));
 auto placed=frame(renderer,camera);assert(luminance(placed)>luminance(dark)+2);
 TorchRenderer torch;assert(torch.initialize()&&torch.rebuild(world));
 RenderCounters counts;
 torch.draw(camera,960,540,true,0,counts);HotbarOverlay hud;assert(hud.initialize());Hotbar bar;bar.select(8);hud.draw(bar,960,540);
 std::vector<unsigned char> preview(960*540*3);glReadPixels(0,0,960,540,GL_RGB,GL_UNSIGNED_BYTE,preview.data());
 assert(setBlock(world,7,3,7,BlockType::Air));assert(light.update(renderer,world,nullptr,{8,5,9},false,true));
 auto removed=frame(renderer,camera);assert(removed==dark);
 assert(light.update(renderer,world,nullptr,{8,5,9},true,false));auto held=frame(renderer,camera);assert(luminance(held)>luminance(dark)+2);
 renderer.environment.effectsEnabled=false;auto raw=frame(renderer,camera);assert(luminance(raw)>luminance(dark)+10);
 assert(glGetError()==GL_NO_ERROR);
 if(argc==2){auto folder=std::filesystem::path(argv[1]);std::filesystem::create_directories(folder);
  save(folder/"cave-dark.ppm",dark);save(folder/"cave-placed.ppm",placed);save(folder/"cave-held.ppm",held);save(folder/"torch-hotbar.ppm",preview);
  std::ofstream out(folder/"lighting.json");out<<"{\n  \"gpu\": \""<<glGetString(GL_RENDERER)<<"\",\n  \"dark_mean\": "<<luminance(dark)<<",\n  \"placed_mean\": "<<luminance(placed)<<",\n  \"held_mean\": "<<luminance(held)<<",\n  \"removed_identical\": true,\n  \"last_build_ms\": "<<light.lastBuildMilliseconds<<"\n}\n";
 }
 hud.release();torch.release();light.release();shutdownRenderer(renderer);glfwDestroyWindow(w);glfwTerminate();
 std::cout<<"Torch/cave/held-source GPU regression passed\n";
}
