// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/lighting/StaticLighting.hpp"
#include "render/lighting/LocalLighting.hpp"
#include "render/Renderer.hpp"
#include "render/torch/TorchRenderer.hpp"
#include "render/lighting/VoxelLightShader.hpp"
#include "render/ShaderProgram.hpp"
#include "render/SceneSpace.hpp"
#include "app/Camera.hpp"
#include <cassert>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <numeric>
#include <algorithm>
namespace {
struct ColdCosts {double discovery=0,build=0,page=0;std::size_t scanned=0,composed=0;};
ColdCosts settle(StaticLighting& s,RendererState& r,const World& w,const TerrainRegionSet* source,std::array<double,3> eye){ColdCosts cost;for(int i=0;i<1000;++i){assert(s.update(r,w,source,eye,1,2));cost.discovery=std::max(cost.discovery,s.stats.discoveryMilliseconds);cost.build=std::max(cost.build,s.stats.buildMilliseconds);cost.page=std::max(cost.page,s.stats.pageMilliseconds);cost.scanned+=s.stats.scannedCells;cost.composed+=s.stats.composedCells;if(!s.stats.pendingSources&&!s.stats.pendingPages)return cost;}assert(false);return cost;}
std::vector<unsigned char> pixels(RendererState& r,CameraState& c){glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glEnable(GL_CULL_FACE);glCullFace(GL_BACK);glFrontFace(GL_CCW);drawFrame(r,c,{},960,540);std::vector<unsigned char> p(960*540*4);glReadPixels(0,0,960,540,GL_RGBA,GL_UNSIGNED_BYTE,p.data());return p;}
double centerRed(const std::vector<unsigned char>& p){double sum=0;int n=0;for(int y=255;y<285;++y)for(int x=465;x<495;++x){sum+=p[(x+960*y)*4];++n;}return sum/n;}
void set(World& w,GridPosition p,BlockType t){assert(setBlock(w,p.x,p.y,p.z,t));}
struct Probe {
 GLuint program=0,vao=0;
 Probe(){const char* vs="#version 330 core\nvoid main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(p*2.-1.,0,1);}";
  const std::string fs=std::string("#version 330 core\nuniform sampler3D voxelLight,previousVoxelLight;uniform sampler2D skyRoofs;uniform vec3 lightMinimum,previousLightMinimum,cameraEye;uniform vec2 roofMinimum;uniform float skyTransition,caveVisibility;uniform bool exteriorHeightfield;uniform vec3 point;out vec4 color;\n")+VoxelLightFunctions+"\nvoid main(){color=vec4(staticWorldLight(point),1);}";
  program=makeRenderProgram(vs,fs.c_str());assert(program);glGenVertexArrays(1,&vao);
 }
 std::array<unsigned char,4> read(const RendererState& r,std::array<double,3> p){const auto depth=glIsEnabled(GL_DEPTH_TEST);GLint viewport[4],previousProgram=0,previousVao=0;glGetIntegerv(GL_VIEWPORT,viewport);glGetIntegerv(GL_CURRENT_PROGRAM,&previousProgram);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&previousVao);glViewport(0,0,16,16);glDisable(GL_DEPTH_TEST);glUseProgram(program);glBindVertexArray(vao);glUniform1i(glGetUniformLocation(program,"staticLightPages"),5);glUniform1i(glGetUniformLocation(program,"staticLightIndex"),6);glUniform1i(glGetUniformLocation(program,"staticLightReady"),r.staticLightReady);glUniform3fv(glGetUniformLocation(program,"staticLightMinimum"),1,r.staticLightMinimum.data());const auto v=worldToRenderPoint(p);glUniform3f(glGetUniformLocation(program,"point"),v[0],v[1],v[2]);glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_2D_ARRAY,r.staticLightPages);glActiveTexture(GL_TEXTURE6);glBindTexture(GL_TEXTURE_3D,r.staticLightIndex);glDrawArrays(GL_TRIANGLES,0,3);std::array<unsigned char,4> out;glReadPixels(8,8,1,1,GL_RGBA,GL_UNSIGNED_BYTE,out.data());glActiveTexture(GL_TEXTURE0);glUseProgram(previousProgram);glBindVertexArray(previousVao);glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);if(depth)glEnable(GL_DEPTH_TEST);return out;}
 ~Probe(){glDeleteVertexArrays(1,&vao);glDeleteProgram(program);}
};
}
void testStaticLighting(const char* folder){
 TerrainRegionSet source(TerrainSettings{1337,0,0,TerrainProfile::Classic});auto& w=source.active;
 for(int z=0;z<=2;++z)assert(ensureRegion(w,{-1,0,z}));
 for(int z=0;z<=67;++z)for(int y=2;y<=10;++y)for(int x=-12;x<=-4;++x)set(w,{x,y,z},x==-12||x==-4||y==2||y==10||z==67?BlockType::Stone:BlockType::Air);
 const GridPosition torch{-8,3,64};set(w,torch,BlockType::Torch);RendererState r;r.environment.effectsEnabled=true;r.environment.fogEnabled=false;r.environment.skyEnabled=false;r.environment.caveVisibility=0;r.farPlane=160;assert(initializeRenderer(r,w));
 assert(deactivateTerrainRegion(source,{-1,0,2})==TerrainRegionStatus::Deactivated);
 StaticLighting light;LocalLighting dynamic;TorchRenderer models;assert(models.initialize());Probe probe;CameraState camera;camera.yawDegrees=90;camera.pitchDegrees=0;
 std::ofstream evidence;if(folder){std::filesystem::create_directories(folder);evidence.open(std::filesystem::path(folder)/"static-lighting.csv");evidence<<"case,distance,local_only_red,static_red,builds,scanned_cells,pages,pending_pages\n";}
 for(int distance:{64,40}){const std::array<double,3> eye{-8,5,64.-distance};const auto render=worldToRenderPoint(eye);camera.position={render[0],render[1],render[2]};assert(dynamic.update(r,w,&source,eye,false,true));const std::array<GLenum,6> unpackNames{GL_UNPACK_ALIGNMENT,GL_UNPACK_ROW_LENGTH,GL_UNPACK_IMAGE_HEIGHT,GL_UNPACK_SKIP_PIXELS,GL_UNPACK_SKIP_ROWS,GL_UNPACK_SKIP_IMAGES};const std::array<GLint,6> unpackValues{8,64,300,3,2,1};for(std::size_t i=0;i<6;++i)glPixelStorei(unpackNames[i],unpackValues[i]);settle(light,r,w,&source,eye);for(std::size_t i=0;i<6;++i){GLint v=0;glGetIntegerv(unpackNames[i],&v);assert(v==unpackValues[i]);glPixelStorei(unpackNames[i],i==0?4:0);}assert(light.torches().size()==1&&light.stats.selectedSources==1);assert(models.rebuild(light.torches())&&models.placed().size()==1);
  const auto stableSources=light.stats.sourceBuilds;assert(dynamic.update(r,w,&source,eye,true,false));assert(dynamic.update(r,w,&source,eye,false,false));assert(light.stats.sourceBuilds==stableSources);
  r.staticLightReady=false;const auto dark=pixels(r,camera);r.staticLightReady=true;const auto lit=pixels(r,camera);const double d=centerRed(dark),v=centerRed(lit);std::cout<<"STATIC_WALL distance="<<distance<<" dark="<<d<<" lit="<<v<<" sample="<<int(light.sample({-8,5,66})[1])<<std::endl;
  if(folder){for(const auto& pair:{std::pair{"before",&dark},std::pair{"after",&lit}}){std::ofstream raw(std::filesystem::path(folder)/("static-wall-"+std::to_string(distance)+"-"+pair.first+".rgba"),std::ios::binary);raw.write(reinterpret_cast<const char*>(pair.second->data()),pair.second->size());}}
  // Read the signed world-page index with matching packed R16UI rows.
  GLint oldPack=0;glGetIntegerv(GL_PACK_ALIGNMENT,&oldPack);glPixelStorei(GL_PACK_ALIGNMENT,1);std::vector<unsigned short> index(69*69*69);glActiveTexture(GL_TEXTURE6);glBindTexture(GL_TEXTURE_3D,r.staticLightIndex);glGetTexImage(GL_TEXTURE_3D,0,GL_RED_INTEGER,GL_UNSIGNED_SHORT,index.data());glPixelStorei(GL_PACK_ALIGNMENT,oldPack);
  const auto wp=worldToRenderPoint({-8,5,66});const int qx=int(wp[0]-r.staticLightMinimum[0]),qy=int(wp[1]-r.staticLightMinimum[1]),qz=int(wp[2]-r.staticLightMinimum[2]);assert(index[qx/16+69*(qy/16+69*(qz/16))]>0);
  assert(v>d+5);
  r.environment.effectsEnabled=false;r.staticLightReady=false;const auto raw=pixels(r,camera);r.staticLightReady=true;assert(pixels(r,camera)==raw);r.environment.effectsEnabled=true;
  const auto p=probe.read(r,{-8,5,66});assert(p[0]>30&&p[0]>p[2]);if(evidence)evidence<<"inactive_wall,"<<distance<<','<<d<<','<<v<<','<<light.stats.sourceBuilds<<','<<light.stats.scannedCells<<','<<light.stats.pages<<','<<light.stats.pendingPages<<'\n';
  if(folder){std::ofstream raw(std::filesystem::path(folder)/("static-wall-"+std::to_string(distance)+".rgba"),std::ios::binary);raw.write(reinterpret_cast<const char*>(lit.data()),lit.size());}
 }
 const auto builds=light.stats.sourceBuilds;for(auto eye:{std::array<double,3>{-24,5,24},std::array<double,3>{8,5,24},std::array<double,3>{-8,5,24}}){assert(light.update(r,w,&source,eye));assert(light.stats.sourceBuilds==builds&&light.stats.scannedCells==0&&light.stats.composedCells==0);}
 // Remove the inactive source through its stored region. The first bounded update
 // must withdraw every stale contributing page even when no BFS is allowed.
 auto stored=source.inactive.find({-1,0,2});assert(stored!=source.inactive.end());assert(setRegionBlock(stored->second,torch.x,torch.y,torch.z,BlockType::Air));light.invalidate(torch);assert(light.update(r,w,&source,{-8,5,24},0,2));assert(light.torches().empty()&&probe.read(r,{-8,5,66})[0]==0);
 light.release();dynamic.release();models.release();shutdownRenderer(r);

 // Cross-region active support with an inactive mounted torch. Unknown/removed
 // support removes both selected model and physical RGB without waiting for load.
 TerrainRegionSet boundary(TerrainSettings{1337,0,0,TerrainProfile::Classic});auto& bw=boundary.active;assert(ensureRegion(bw,{0,0,0})&&ensureRegion(bw,{1,0,0}));set(bw,{31,5,8},BlockType::Stone);set(bw,{32,5,8},BlockType::TorchEast);assert(deactivateTerrainRegion(boundary,{1,0,0})==TerrainRegionStatus::Deactivated);
 RendererState br;StaticLighting b;settle(b,br,bw,&boundary,{-32,5,8});assert(b.torches().size()==1&&b.sample({33,5,8})[1]>0);
 set(bw,{31,5,8},BlockType::Air);b.invalidate({31,5,8});assert(b.update(br,bw,&boundary,{-32,5,8},0));assert(b.torches().empty()&&probe.read(br,{33,5,8})[0]==0);
 LocalLighting dl;assert(dl.update(br,bw,&boundary,{32,5,8},false,true));std::vector<LightPixel> rgb(LightCellCount);glBindTexture(GL_TEXTURE_3D,br.localLightTexture);glGetTexImage(GL_TEXTURE_3D,0,GL_RGBA,GL_UNSIGNED_BYTE,rgb.data());assert(std::none_of(rgb.begin(),rgb.end(),[](auto p){return p[1]||p[2]||p[3];}));dl.release();
 set(bw,{31,5,8},BlockType::Stone);b.invalidate({31,5,8});settle(b,br,bw,&boundary,{-32,5,8});assert(b.torches().size()==1&&probe.read(br,{33,5,8})[0]>0);b.release();

 // Signed brick seams agree with the CPU field and a closing opaque wall cannot
 // retain light while a budgeted rebuild is pending. A diagonal solid corner also
 // remains excluded from reconstruction.
 World seam;assert(ensureRegion(seam,{-1,0,0})&&ensureRegion(seam,{0,0,0}));for(int x=-6;x<=6;++x)set(seam,{x,2,8},BlockType::Stone);set(seam,{-1,3,8},BlockType::Torch);RendererState sr;StaticLighting s;settle(s,sr,seam,nullptr,{-32,4,8});
 for(int x:{-2,-1,0,1}){const auto cpu=s.sample({x,4,8});const auto gpu=probe.read(sr,{double(x),4,8});assert(std::abs(int(gpu[0])-int(cpu[1])*17)<=1);}
 set(seam,{0,4,8},BlockType::Stone);s.invalidate({0,4,8});assert(s.update(sr,seam,nullptr,{-32,4,8},0));assert(probe.read(sr,{.49,4,8})[0]==0);settle(s,sr,seam,nullptr,{-32,4,8});assert(probe.read(sr,{0,4,8})[0]==0);s.release();

 // Removing one overlapping emitter retains the other after rebuilding;
 // pending pages and the CPU oracle withdraw stale RGB immediately.
 World overlap;assert(ensureRegion(overlap,{0,0,0}));for(int x:{4,8}){set(overlap,{x,2,8},BlockType::Stone);set(overlap,{x,3,8},BlockType::Torch);}StaticLighting ol;RendererState orender;settle(ol,orender,overlap,nullptr,{6,5,8});const auto before=ol.sample({6,4,8});assert(before[1]>0);
 set(overlap,{4,3,8},BlockType::Air);ol.invalidate({4,3,8});assert(ol.update(orender,overlap,nullptr,{6,5,8},0));assert(ol.sample({6,4,8})[1]==0&&probe.read(orender,{6,4,8})[0]==0);settle(ol,orender,overlap,nullptr,{6,5,8});assert(ol.torches().size()==1&&ol.sample({6,4,8})[1]==before[1]);ol.release();
 // Two diagonal Air corners separated by opaque axis neighbors never
 // exchange RGB during the shared eight-tap reconstruction.
 World corner;assert(ensureRegion(corner,{0,0,0}));set(corner,{0,2,0},BlockType::Stone);set(corner,{0,3,0},BlockType::Torch);for(auto d:{GridPosition{1,0,0},GridPosition{-1,0,0},GridPosition{0,1,0},GridPosition{0,-1,0},GridPosition{0,0,1},GridPosition{0,0,-1}})set(corner,{1+d.x,4+d.y,1+d.z},BlockType::Stone);StaticLighting cl;RendererState cr;settle(cl,cr,corner,nullptr,{4,5,4});assert(cl.sample({0,3,0})[1]>0&&cl.sample({1,4,1})[1]==0&&probe.read(cr,{.6,3.6,.6})[0]==0);cl.release();
 // Explicit source overflow and bounded page publication. This dense scene is a
 // stress workload, not a promise that all unbounded placed lights are retained.
 // Zero-Air halo across the positive page seam must fade linearly rather
 // than renormalize toward the last nonzero cell or disappear at x15.5.
 World halo;assert(ensureRegion(halo,{0,0,0}));set(halo,{1,2,8},BlockType::Stone);set(halo,{1,3,8},BlockType::Torch);StaticLighting hs;RendererState hr;settle(hs,hr,halo,nullptr,{1,5,8});
 for(double x:{15.25,15.75,16.25}){const int lo=int(std::floor(x));const double f=x-lo;const double expected=17*((1-f)*hs.sample({lo,3,8})[1]+f*hs.sample({lo+1,3,8})[1]);assert(std::abs(double(probe.read(hr,{x,3,8})[0])-expected)<=1.1);}hs.release();
 World dense;assert(ensureRegion(dense,{0,0,0}));for(int z=1;z<=9;++z)for(int x=1;x<=9;++x){set(dense,{x,2,z},BlockType::Stone);set(dense,{x,3,z},BlockType::Torch);}
 RendererState dr;StaticLighting stress(256);const auto denseCosts=settle(stress,dr,dense,nullptr,{8,5,8});assert(stress.stats.knownSources==81&&stress.stats.selectedSources==64&&stress.stats.catalogDrops==17&&stress.stats.pages<=stress.stats.pageCapacity&&stress.stats.pageCapacity==256);assert(stress.stats.sourceBuilds==64);
 if(evidence)evidence<<"dense81,"<<0<<",0,0,"<<stress.stats.sourceBuilds<<','<<stress.stats.scannedCells<<','<<stress.stats.pages<<','<<stress.stats.pendingPages<<'\n';
 if(folder){std::ofstream costs(std::filesystem::path(folder)/"static-costs.csv");costs<<"case,sources,pages,cold_scanned_cells,cold_composed_cells,max_discovery_ms,max_single_source_build_ms,max_page_update_ms,cpu_payload_bytes,gpu_payload_bytes\n"<<"dense81_selected64,"<<stress.stats.selectedSources<<','<<stress.stats.pages<<','<<denseCosts.scanned<<','<<denseCosts.composed<<','<<denseCosts.discovery<<','<<denseCosts.build<<','<<denseCosts.page<<','<<stress.stats.cpuPayloadBytes<<','<<stress.stats.gpuPayloadBytes<<'\n';}
 const auto heldBuilds=stress.stats.sourceBuilds;assert(stress.update(dr,dense,nullptr,{9,5,8}));assert(stress.stats.sourceBuilds==heldBuilds&&stress.stats.scannedCells==0);assert(stress.update(dr,dense,nullptr,{24,5,8}));assert(stress.stats.scannedCells==32768);stress.release();
 // Global source selection and sparse page residency are separately capped.
 // Stored inactive regions remain candidates; this fixture exceeds both caps.
 TerrainRegionSet spread(terrainPreset(TerrainProfile::Natural,1337));for(int z=0;z<4;++z)for(int x=0;x<8;++x){GridPosition rk{x*3-11,0,z*3-5};assert(ensureRegion(spread.active,rk));for(int dx:{4,16,28}){GridPosition p{rk.x*32+dx,3,rk.z*32+16};set(spread.active,{p.x,2,p.z},BlockType::Stone);set(spread.active,p,BlockType::Torch);}assert(deactivateTerrainRegion(spread,rk)==TerrainRegionStatus::Deactivated);spread.active.changes.chunks.clear();}
 RendererState pr;StaticLighting capped(256);std::size_t maxUploads=0;for(int i=0;i<1000;++i){const auto previous=capped.stats.pageUploads;assert(capped.update(pr,spread.active,&spread,{0,5,0}));maxUploads=std::max(maxUploads,capped.stats.pageUploads-previous);if(!capped.stats.pendingSources&&!capped.stats.pendingPages)break;}assert(capped.stats.knownSources==96&&capped.stats.selectedSources==64&&capped.stats.sourceOverflow==32&&capped.stats.catalogDrops==0&&capped.stats.pageCapacity==256&&capped.stats.pages==256&&capped.stats.pageOverflow>0&&maxUploads<=32);
 const auto stableBuilds=capped.stats.sourceBuilds;assert(capped.update(pr,spread.active,&spread,{16,5,0}));assert(capped.stats.scannedCells==0);if(evidence)evidence<<"spread96_cap256,0,0,0,"<<stableBuilds<<','<<capped.stats.scannedCells<<','<<capped.stats.pages<<','<<capped.stats.pendingPages<<'\n';capped.release();assert(glGetError()==GL_NO_ERROR);
 std::cout<<"Static lighting GPU regression passed: inactive placed wall at40/64, signed camera no-BFS/no-rescan, immediate removal/support closure, brick seams, bounded81->64 sources\n";
}
