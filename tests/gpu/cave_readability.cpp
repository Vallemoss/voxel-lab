// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.
#include "render/Renderer.hpp"
#include "render/lighting/LocalLighting.hpp"
#include "render/torch/TorchRenderer.hpp"
#include "render/hud/HotbarOverlay.hpp"
#include "render/SceneSpace.hpp"
#include "app/Camera.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numeric>

void testCaveReadability(const char* destination){
 TerrainRegionSet source;auto& world=source.active;assert(ensureRegion(world,{0,0,0}));
 for(int z=4;z<=30;++z)for(int x=4;x<=20;++x)for(int y=2;y<=10;++y)
  if(y==2||y==10||x==4||x==20||z==4||z==30)assert(setBlock(world,x,y,z,y==2&&(x/4)%2?BlockType::Grass:BlockType::Stone));
 for(int y=3;y<=7;++y)for(int x=11;x<=13;++x)assert(setBlock(world,x,y,4,BlockType::Air));
 RendererState r;r.environment.effectsEnabled=true;r.environment.skyEnabled=true;r.environment.fogEnabled=false;r.environment.clock.phase=.5;r.crosshairHalfSizePixels=0;
 assert(initializeRenderer(r,world));CameraState camera;const auto eye=worldToRenderPoint({12,5.2,27});camera.position={eye[0],eye[1],eye[2]};camera.yawDegrees=-90;camera.pitchDegrees=-8;
 LocalLighting light;assert(light.update(r,world,&source,{12,5.2,27},false,true));
 auto frame=[&](){drawFrame(r,camera,{},960,540);std::vector<unsigned char> p(960*540*3);glReadPixels(0,0,960,540,GL_RGB,GL_UNSIGNED_BYTE,p.data());return p;};
 auto dark=frame();std::vector<float> depth(960*540);glReadPixels(0,0,960,540,GL_DEPTH_COMPONENT,GL_FLOAT,depth.data());
 const auto forward=cameraForward(camera);const auto inverse=glm::inverse(glm::perspectiveRH_NO(glm::radians(r.verticalFovDegrees),960.f/540,r.nearPlane,r.farPlane)*glm::lookAtRH(camera.position,camera.position+forward,camera.worldUp));
 std::vector<unsigned char> floorMaterial(960*540);
 std::vector<unsigned char> regions(960*540);std::array<unsigned,5> counts{};
 for(int y=0;y<540;++y)for(int x=0;x<960;++x){const int i=y*960+x;if(depth[i]>=1){regions[i]=4;++counts[4];continue;}
  auto p=inverse*glm::vec4((x+.5f)*2/960-1,(y+.5f)*2/540-1,depth[i]*2-1,1);p/=p.w;
  const auto w=renderToWorldPoint({p.x,p.y,p.z});const double distance=glm::length(glm::vec3(p)-camera.position);
  if(std::abs(w[1]-2.5)<.02&&distance<10){regions[i]=1;floorMaterial[i]=(int(std::floor(w[0]+.5))/4)%2?2:1;}
  else if((std::abs(w[0]-4.5)<.02||std::abs(w[0]-19.5)<.02)&&distance<16)regions[i]=2;
  else if(distance>20)regions[i]=3;
  if(regions[i])++counts[regions[i]];
 }
 auto mean=[&](const auto& pixels,unsigned region){double sum=0;for(std::size_t i=0;i<regions.size();++i)if(regions[i]==region)sum+=(pixels[i*3]+pixels[i*3+1]+pixels[i*3+2])/3.;return sum/counts[region];};
 for(unsigned i=1;i<=4;++i)assert(counts[i]>100);
 const double floor=mean(dark,1),wall=mean(dark,2),far=mean(dark,3),opening=mean(dark,4);
 assert(floor>6&&floor<45&&wall>4&&wall<40&&far<floor*.65&&opening>50);
 r.environment.caveVisibility=0;const auto disabled=frame();assert(mean(disabled,1)<floor-3);
 r.environment.caveVisibility=.045f;
 r.environment.effectsEnabled=false;const auto raw=frame();r.environment.caveVisibility=0;assert(frame()==raw);r.environment.caveVisibility=.045f;r.environment.effectsEnabled=true;
 assert(setBlock(world,12,3,23,BlockType::Torch));light.invalidate({12,3,23});assert(light.update(r,world,&source,{12,5.2,27},false,true));const auto placed=frame();
 assert(mean(placed,1)>floor+3);
 assert(setBlock(world,12,3,23,BlockType::Air));light.invalidate({12,3,23});assert(light.update(r,world,&source,{12,5.2,27},false,true));assert(frame()==dark);
 assert(light.update(r,world,&source,{12,5.2,27},true,false));const auto held=frame();
 for(std::size_t i=0;i<regions.size();++i)if(regions[i]==4)for(int c=0;c<3;++c)assert(held[i*3+c]==dark[i*3+c]);
 assert(mean(held,1)>floor+3);
 double materialRgb[3][3]{};unsigned materialCount[3]{};
 for(std::size_t i=0;i<regions.size();++i)if(regions[i]==1){const unsigned m=floorMaterial[i];++materialCount[m];for(int c=0;c<3;++c)materialRgb[m][c]+=held[i*3+c];}
 for(unsigned m=1;m<=2;++m){assert(materialCount[m]>100);for(auto& c:materialRgb[m])c/=materialCount[m];}
 const double stoneRatio=materialRgb[1][1]/materialRgb[1][0],grassRatio=materialRgb[2][1]/materialRgb[2][0];assert(grassRatio>stoneRatio+.04);
 double rr=0,gg=0;for(std::size_t i=0;i<regions.size();++i)if(regions[i]==1){rr+=held[i*3];gg+=held[i*3+1];}assert(rr/gg<1.6);
 TorchRenderer torch;assert(torch.initialize()&&torch.rebuild(world));HotbarOverlay hud;assert(hud.initialize());Hotbar bar;bar.select(8);
 auto save=[&](const char* name,const auto& pixels){if(!destination)return;std::ofstream out(std::filesystem::path(destination)/name,std::ios::binary);out<<"P6\n960 540\n255\n";for(int y=539;y>=0;--y)out.write(reinterpret_cast<const char*>(pixels.data()+y*960*3),960*3);assert(out);};
 save("readability-none.ppm",dark);save("readability-placed.ppm",placed);save("readability-held.ppm",held);save("readability-disabled.ppm",disabled);
 RenderCounters counters;torch.draw(camera,960,540,true,1.1,counters,&r);hud.draw(bar,960,540);std::vector<unsigned char> preview(960*540*3);glReadPixels(0,0,960,540,GL_RGB,GL_UNSIGNED_BYTE,preview.data());save("readability-held-hud.ppm",preview);
 if(destination){std::ofstream csv(std::filesystem::path(destination)/"readability.csv");csv<<"region,pixels,none_mean,placed_mean,held_mean,disabled_mean\n";const char* names[]{"","near_floor","near_wall","far_geometry","opening"};for(unsigned i=1;i<=4;++i)csv<<names[i]<<','<<counts[i]<<','<<mean(dark,i)<<','<<mean(placed,i)<<','<<mean(held,i)<<','<<mean(disabled,i)<<'\n';}
 std::cout<<"Cave ROIs floor/wall/far/opening: "<<floor<<","<<wall<<","<<far<<","<<opening<<";held R/G="<<rr/gg<<'\n';
 std::cout<<"Material G/R Stone/Grass: "<<stoneRatio<<","<<grassRatio<<'\n';
 hud.release();torch.release();light.release();shutdownRenderer(r);assert(glGetError()==GL_NO_ERROR);
}
