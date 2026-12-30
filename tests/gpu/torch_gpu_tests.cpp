// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/Renderer.hpp"
#include "render/torch/TorchRenderer.hpp"
#include "render/lighting/LocalLighting.hpp"
#include "render/streaming/VolumeRenderer.hpp"
#include "render/horizon/HorizonRenderer.hpp"
#include "render/vegetation/FeatureRenderer.hpp"
#include "render/water/FluidRenderer.hpp"
#include "render/hud/HotbarOverlay.hpp"
#include "render/SceneSpace.hpp"
#include "app/Camera.hpp"
#include <GLFW/glfw3.h>
#include <cassert>
#include <cstring>
#include <chrono>
#include <fstream>
#include <filesystem>
#include <numeric>
#include <algorithm>
#include <iostream>
#include <thread>
void testExactWaterVisibility();
void testRetainedSkylight();
namespace {
void testSignedLightCache(){
 for(auto profile:{TerrainProfile::Natural,TerrainProfile::Geology}){
  TerrainRegionSet source(terrainPreset(profile,1337));LocalLighting light;RendererState renderer;
  for(int step=0;step<=10;++step){
   std::array<double,3> eye{-65.-step*4,160.-step*40,3.-step*4};const auto before=light.sourceChunkReads;
   assert(light.update(renderer,source.active,&source,eye,true,false));assert(light.sourceChunkReads-before<=27&&light.cachedCellChunks()<=27);
   if(step!=0&&step!=6&&step!=10)continue;
   GridPosition minimum{int(std::floor(eye[0]+.5))-16,int(std::floor(eye[1]+.5))-16,int(std::floor(eye[2]+.5))-16};
   std::map<ChunkKey,Chunk> oracleChunks;
   auto expected=buildLightVolume(minimum,[&](GridPosition p){const auto a=splitBlockPosition(p);const ChunkKey k{a.chunk.x,a.chunk.y,a.chunk.z};auto it=oracleChunks.find(k);if(it==oracleChunks.end()){Chunk c;assert(readTerrainVisualChunk(source,a.chunk,c));it=oracleChunks.emplace(k,std::move(c)).first;}return BlockQuery{BlockQueryStatus::Available,getChunkBlock(it->second,a.local.x,a.local.y,a.local.z)};},[&](int x,int z){return sampleSkyRoofColumn(source.active,&source,x,z);},GridPosition{int(std::floor(eye[0]+.5)),int(std::floor(eye[1]+.5)),int(std::floor(eye[2]+.5))});
   for(std::size_t i=0;i<expected.cells.size();++i)if(expected.blocked[i])expected.cells[i][0]|=16;
   std::vector<LightPixel> actual(LightCellCount);glBindTexture(GL_TEXTURE_3D,renderer.localLightTexture);glGetTexImage(GL_TEXTURE_3D,0,GL_RGBA,GL_UNSIGNED_BYTE,actual.data());assert(actual==expected.cells);
  }light.release();
 }
 std::cout<<"Signed light-cache GPU regression passed: bounded source reads and exact RGBA across negative X/Y descent\n";
}
void testAsyncRoof(){
 TerrainRegionSet fixture;auto& w=fixture.active;
 for(auto p:{GridPosition{0,0,0},GridPosition{1,0,0},GridPosition{0,0,1},GridPosition{1,0,1}})assert(ensureRegion(w,p));
 assert(setBlock(w,8,10,8,BlockType::Stone));assert(setBlock(w,8,5,8,BlockType::Torch));
 LocalLighting asynchronous,reference;RendererState a,r;const TerrainRegionSet* currentSource=&fixture;
 const auto roof=[](GLuint texture){std::vector<float> out(RoofSide*RoofSide);glBindTexture(GL_TEXTURE_2D,texture);glGetTexImage(GL_TEXTURE_2D,0,GL_RED,GL_FLOAT,out.data());return out;};
 const auto field=[](GLuint texture){std::vector<LightPixel> out(LightCellCount);glBindTexture(GL_TEXTURE_3D,texture);glGetTexImage(GL_TEXTURE_3D,0,GL_RGBA,GL_UNSIGNED_BYTE,out.data());return out;};
 const auto settle=[&](std::array<double,3> eye,bool held){
  for(int i=0;i<2000;++i){assert(asynchronous.updateAsync(a,w,currentSource,eye,held,false,.15,1,0));assert(asynchronous.asyncPending<=1);if(!asynchronous.asyncPending&&asynchronous.roofReady)break;std::this_thread::sleep_for(std::chrono::milliseconds(1));}
  assert(!asynchronous.asyncPending&&asynchronous.roofReady);reference.invalidateAll();assert(reference.update(r,w,currentSource,eye,held,true));
  assert(roof(a.skyRoofTexture)==roof(r.skyRoofTexture));assert(field(a.localLightTexture)==field(r.localLightTexture));
 };
 assert(asynchronous.update(a,w,&fixture,{8,5,8},true,true));const auto warmRoof=roof(a.skyRoofTexture);const auto warmField=field(a.localLightTexture);
 assert(asynchronous.updateAsync(a,w,&fixture,{8,5,8},true,false,.15));assert(asynchronous.roofReady&&!asynchronous.asyncPending&&roof(a.skyRoofTexture)==warmRoof&&field(a.localLightTexture)==warmField);
 // The first asynchronous publication reuses the synchronous seed and is byte-identical.
 settle({12,5,8},true);assert(asynchronous.workerJobs>0&&asynchronous.workerReads<RoofSide*RoofSide);
 // Every procedural setting participates in worker cache identity.
 auto settings=fixture.settings;
 for(int change=0;change<4;++change){
  if(change==0)++settings.seed;else if(change==1)++settings.minimumSurfaceY;else if(change==2)settings.maximumSurfaceY+=2;else settings=terrainPreset(TerrainProfile::Meadow,1337);
  TerrainRegionSet changedSettings(settings);currentSource=&changedSettings;settle({12,5,8},true);
 }
 currentSource=&fixture;
 asynchronous.invalidateAll();
 assert(asynchronous.updateAsync(a,w,&fixture,{8,5,8},true,true,.15,1,0));assert(asynchronous.asyncPending==1); // One of four regions copied: no deep snapshot on the frame.
 assert(setBlock(w,8,12,8,BlockType::Stone));asynchronous.invalidate({8,12,8}); // Edit during snapshot preparation.
 settle({8,5,8},true);const auto old=roof(a.skyRoofTexture);
 assert(asynchronous.updateAsync(a,w,&fixture,{12,5,8},true,false,.15,64,0)); // Submit a warm shift.
 assert(setBlock(w,8,12,8,BlockType::Air));asynchronous.invalidate({8,12,8}); // Edit while worker is running/completed.
 assert(setBlock(w,8,5,8,BlockType::Air));asynchronous.invalidate({8,5,8});
 assert(asynchronous.updateAsync(a,w,&fixture,{12,5,8},false,true,.15,1,0));
 reference.invalidateAll();assert(reference.update(r,w,&fixture,{12,5,8},false,true));
 assert(field(a.localLightTexture)==field(r.localLightTexture)); // Removed/held-off RGB is current immediately, independent of roof work.
 assert(!asynchronous.roofReady&&asynchronous.roofCoverageRetained);auto masked=roof(a.skyRoofTexture);std::size_t changed=0;for(std::size_t i=0;i<old.size();++i)changed+=old[i]!=masked[i];assert(changed<=1);
 settle({12,5,8},false);assert(asynchronous.cancelledJobs+asynchronous.staleJobs>=1);
 const auto cancellations=asynchronous.cancelledJobs;
 for(int frame=0;frame<100;++frame){assert(asynchronous.updateAsync(a,w,&fixture,{12+frame/60.*10,5,8},true,false,1./60));assert(asynchronous.asyncPending<=1);std::this_thread::sleep_for(std::chrono::milliseconds(1));}
 settle({12+99/60.*10,5,8},true);assert(asynchronous.cancelledJobs==cancellations); // Camera targets do not cancel ordinary work.
 assert(asynchronous.updateAsync(a,w,&fixture,{-64,5,32},false,true,0));assert(a.skyTransition==1&&!a.previousLightTexture);settle({-64,5,32},false);
 asynchronous.invalidateAll();assert(asynchronous.updateAsync(a,w,&fixture,{-64,5,32},false,true,0));asynchronous.release();assert(!asynchronous.asyncPending&&!asynchronous.pendingColumns);asynchronous.release(); // Idempotent shutdown of an outstanding immutable job.
 settle({-64,5,32},false);asynchronous.release(); // Reuse after release rebuilds valid current coverage.
 reference.release();std::cout<<"Async roof GPU equivalence passed: snapshot/edit revisions, cancelled cache repair, signed teleport, immediate current RGB and bounded shutdown\n";
}

void testBoundedRoof(){
 TerrainRegionSet fixture;auto& w=fixture.active;assert(ensureRegion(w,{0,0,0}));
 for(int z=0;z<16;++z)for(int x=0;x<16;++x)assert(setBlock(w,x,10,z,BlockType::Stone));
 LocalLighting bounded,reference;RendererState b,r;
 const auto roof=[](GLuint texture){std::vector<float> out(RoofSide*RoofSide);glBindTexture(GL_TEXTURE_2D,texture);glGetTexImage(GL_TEXTURE_2D,0,GL_RED,GL_FLOAT,out.data());return out;};
 const auto field=[](GLuint texture){std::vector<LightPixel> out(LightCellCount);glBindTexture(GL_TEXTURE_3D,texture);glGetTexImage(GL_TEXTURE_3D,0,GL_RGBA,GL_UNSIGNED_BYTE,out.data());return out;};
 const auto settle=[&](std::array<double,3> eye){
  for(int i=0;i<1000;++i){const auto reads=bounded.columnReads;assert(bounded.updateBounded(b,w,&fixture,eye,true,false,1./60,257,0));assert(bounded.columnReads-reads<=257);if(!bounded.pendingColumns)break;}
  assert(!bounded.pendingColumns);assert(reference.update(r,w,&fixture,eye,true,true));
  assert(roof(b.skyRoofTexture)==roof(r.skyRoofTexture));assert(field(b.localLightTexture)==field(r.localLightTexture));
 };
 assert(bounded.updateBounded(b,w,&fixture,{8,5,8},true,true,0,1,0));
 assert(b.occlusionReady&&b.skyTransition==1&&!b.previousLightTexture);
 for(auto p:field(b.localLightTexture))assert(p==LightPixel{});
 settle({8,5,8});const auto old=roof(b.skyRoofTexture);
 assert(bounded.updateBounded(b,w,&fixture,{4,5,4},true,false,.15,1,0));
 assert(bounded.pendingColumns&&roof(b.skyRoofTexture)==old); // No partial candidate publication.
 assert(setBlock(w,8,10,8,BlockType::Air));bounded.invalidate({8,10,8});reference.invalidate({8,10,8});
 assert(bounded.updateBounded(b,w,&fixture,{4,5,4},true,true,0,1,0));
 assert(b.skyTransition==1&&!b.previousLightTexture);for(auto p:field(b.localLightTexture))assert(p==LightPixel{});
 const auto masked=roof(b.skyRoofTexture);std::size_t altered=0;for(std::size_t i=0;i<old.size();++i)altered+=old[i]!=masked[i];assert(altered<=1); // Distant valid sky never blacks out on a local edit.
 settle({4,5,4});
 // Moving residency preserves authoritative content and the presented roof.
 const auto residentRoof=roof(b.skyRoofTexture);const auto residentField=field(b.localLightTexture);
 fixture.inactive=w.regions;w.regions.clear();
 assert(bounded.updateBounded(b,w,&fixture,{4,5,4},true,false,.15,257,0));
 assert(roof(b.skyRoofTexture)==residentRoof&&field(b.localLightTexture)==residentField);
 LocalLighting residencyReference;RendererState rr;assert(residencyReference.update(rr,w,&fixture,{4,5,4},true,true));
 assert(roof(rr.skyRoofTexture)==residentRoof&&field(rr.localLightTexture)==residentField);residencyReference.release();
 w.regions=fixture.inactive;fixture.inactive.clear();
 for(double speed:{6.,10.}){
  settle({4,5,4});const auto startMinimum=b.skyRoofMinimum;bool advanced=false;
  for(int frame=0;frame<360;++frame){const auto reads=bounded.columnReads;assert(bounded.updateBounded(b,w,&fixture,{4+frame/60.*speed,5,4},true,false,1./60,257,0));assert(bounded.columnReads-reads<=257);advanced|=b.skyRoofMinimum!=startMinimum;const auto rm=renderToWorldPoint({b.skyRoofMinimum[0],0,b.skyRoofMinimum[1]});assert(std::abs(4+frame/60.*speed-(rm[0]+RoofSide/2))<=8);if(bounded.completionSeconds>0){assert(reference.update(r,w,&fixture,{4+frame/60.*speed,5,4},true,true,.15));assert(roof(b.skyRoofTexture)==roof(r.skyRoofTexture));}}
  assert(advanced); // Completion while still walking/sprinting, without a stationary drain.
  settle({4+359/60.*speed,5,4});
 }
 settle({-32,5,32});
 bounded.release();reference.release();std::cout<<"Bounded roof GPU equivalence passed: complete coverage, signed shifts, interrupted edit and conservative startup\n";
}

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
void testHeldTorchFrames(const char* destination){
 TorchRenderer torch;World empty;assert(torch.initialize()&&torch.rebuild(empty));CameraState camera;
 for(auto size:std::array<std::array<int,2>,4>{{{960,540},{640,360},{1920,1080},{360,640}}}){
  const int w=size[0],h=size[1];GLuint framebuffer=0,color=0,depth=0;
  glGenFramebuffers(1,&framebuffer);glBindFramebuffer(GL_FRAMEBUFFER,framebuffer);
  glGenTextures(1,&color);glBindTexture(GL_TEXTURE_2D,color);glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,w,h,0,GL_RGB,GL_UNSIGNED_BYTE,nullptr);
  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,color,0);
  glGenRenderbuffers(1,&depth);glBindRenderbuffer(GL_RENDERBUFFER,depth);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,w,h);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);glReadBuffer(GL_COLOR_ATTACHMENT0);
  std::array<std::vector<unsigned char>,8> rawFrames;
  for(int effects=0;effects<2;++effects)for(unsigned animation=0;animation<8;++animation){
   glViewport(0,0,w,h);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
   RendererState effectScene;effectScene.environment.effectsEnabled=effects;effectScene.environment.lightingEnabled=false;
   RenderCounters counts;torch.draw(camera,w,h,true,(animation+.25)/12,counts,&effectScene);
   std::vector<unsigned char> pixels(w*h*3);glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
   int xmin=w,xmax=-1,ymin=h,ymax=-1,count=0;
   for(int y=0;y<h;++y)for(int x=0;x<w;++x){const int i=(y*w+x)*3;if(pixels[i]||pixels[i+1]||pixels[i+2]){xmin=std::min(xmin,x);xmax=std::max(xmax,x);ymin=std::min(ymin,y);ymax=std::max(ymax,y);++count;}}
   assert(count>100&&xmin>=2&&ymin>=2&&xmax<w-2&&ymax<h-2);
   if(!effects){rawFrames[animation]=pixels;assert(torch.lastSmokeParticles()==0);}
   else {assert(torch.lastSmokeParticles()>0&&torch.lastSmokeParticles()<=2);assert(pixels!=rawFrames[animation]);}
   if(destination&&animation==3){
    auto name=std::string(effects?"held-effects-":"held-")+std::to_string(w)+"x"+std::to_string(h)+".ppm";
    std::ofstream out(std::filesystem::path(destination)/name,std::ios::binary);out<<"P6\n"<<w<<' '<<h<<"\n255\n";
    for(int y=h-1;y>=0;--y){out.write(reinterpret_cast<const char*>(pixels.data()+y*w*3),w*3);}assert(out);
   }
  }
  glBindFramebuffer(GL_FRAMEBUFFER,0);glReadBuffer(GL_BACK);
  glDeleteRenderbuffers(1,&depth);glDeleteTextures(1,&color);glDeleteFramebuffers(1,&framebuffer);
 }
 torch.release();
 assert(glGetError()==GL_NO_ERROR);std::cout<<"Held body/fire runtime bounds fit 960x540, 640x360, 1920x1080 and 360x640\n";
}
void testTorchGlState(TorchRenderer& torch,const CameraState& camera,RendererState& scene){
 GLuint sentinel[5]{};glGenTextures(5,sentinel);for(int i=0;i<5;++i){glActiveTexture(GL_TEXTURE2+i);glBindTexture(i==1?GL_TEXTURE_2D:i==3?GL_TEXTURE_2D_ARRAY:GL_TEXTURE_3D,sentinel[i]);}
 glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glEnable(GL_BLEND);glBlendFuncSeparate(GL_ONE,GL_DST_COLOR,GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 glDisable(GL_CULL_FACE);glCullFace(GL_FRONT);glFrontFace(GL_CW);glUseProgram(scene.shaderProgram);glActiveTexture(GL_TEXTURE5);
 RenderCounters counts;torch.draw(camera,960,540,true,2,counts,&scene);
 const auto queries=torch.uniformQueryCount();assert(queries>0);
 torch.draw(camera,960,540,true,2,counts,&scene);assert(torch.uniformQueryCount()==queries);
 GLint value=0;GLboolean write=GL_TRUE;
 assert(!glIsEnabled(GL_DEPTH_TEST)&&!glIsEnabled(GL_CULL_FACE)&&glIsEnabled(GL_BLEND));glGetBooleanv(GL_DEPTH_WRITEMASK,&write);assert(!write);
 glGetIntegerv(GL_ACTIVE_TEXTURE,&value);assert(value==GL_TEXTURE5);glGetIntegerv(GL_CURRENT_PROGRAM,&value);assert(value==GLint(scene.shaderProgram));
 glGetIntegerv(GL_BLEND_SRC_RGB,&value);assert(value==GL_ONE);glGetIntegerv(GL_BLEND_DST_RGB,&value);assert(value==GL_DST_COLOR);
 glGetIntegerv(GL_CULL_FACE_MODE,&value);assert(value==GL_FRONT);glGetIntegerv(GL_FRONT_FACE,&value);assert(value==GL_CW);
 for(int i=0;i<5;++i){glActiveTexture(GL_TEXTURE2+i);glGetIntegerv(i==1?GL_TEXTURE_BINDING_2D:i==3?GL_TEXTURE_BINDING_2D_ARRAY:GL_TEXTURE_BINDING_3D,&value);assert(value==GLint(sentinel[i]));}glDeleteTextures(5,sentinel);
 assert(torch.lastSmokeParticles()<=48&&torch.lastSmokeSources()<=24&&torch.flamePrototypeBytes()>0);
 glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDisable(GL_BLEND);glEnable(GL_CULL_FACE);glCullFace(GL_BACK);glFrontFace(GL_CCW);glActiveTexture(GL_TEXTURE0);
}
void testTorchOrbit(){
 World world;assert(ensureRegion(world,{0,0,0}));TorchRenderer torch;assert(torch.initialize());CameraState camera;
 for(int type=11;type<16;++type){assert(setBlock(world,8,4,8,static_cast<BlockType>(type)));assert(torch.rebuild(world));
  for(int angle=0;angle<8;++angle){const double a=angle*3.14159265358979323846/4;const auto eye=worldToRenderPoint({8+2*std::cos(a),4.3,8+2*std::sin(a)});
   camera.position={eye[0],eye[1],eye[2]};camera.yawDegrees=float(std::atan2(-std::sin(a),-std::cos(a))*180/3.14159265358979323846);camera.pitchDegrees=0;
   for(unsigned animation=0;animation<8;++animation){glViewport(0,0,960,540);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);RenderCounters counts;torch.draw(camera,960,540,false,(animation+.25)/12,counts);
    std::vector<unsigned char> pixels(160*260*3);glReadPixels(400,180,160,260,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());int fire=0;
    for(std::size_t i=0;i<pixels.size();i+=3)if(pixels[i]>240&&pixels[i+1]>180&&pixels[i+2]<128)++fire;
    assert(fire>10);
   }
  }
 }
 torch.release();std::cout<<"Volumetric fire visible at eight angles for all five mounts and eight frames\n";
}
void testLightingContinuity(RendererState& renderer);
void testScopedLightEdits();
void testNativeEditCoverage();
void testStaticLighting(const char*);
void testDaylightLightingScene(const char* destination);
void testCaveReadability(const char* destination);
// Removing one cutout cube must leave the two adjoining crowns unchanged,
// including the first frame after a light invalidation.
// A distant crown must carry its own sky channel even without a local light volume.
void testCrownSkylight(){
    TerrainRegionSet source(TerrainSettings{1337,0,0});
    assert(activateTerrainRegion(source,{0,0,0})==TerrainRegionStatus::Generated);
    for(int y=9;y<=11;++y)for(int x=7;x<=9;++x)
        assert(setBlock(source.active,x,y,8,BlockType::OakLeaves));
    RendererState r;
    assert(initializeRenderer(r,source.active));
    for(auto& mesh:r.meshes)releaseChunkMesh(mesh);
    r.meshes.clear();
    r.horizon.source=&source;
    r.horizon.exactVoxels=true;
    assert(updateHorizonRenderer(r,source.settings,{}, {8,10,14},12,1));
    r.detailedMin={10000,10000,10000};
    r.detailedMax={10001,10001,10001};
    r.diagnosticPass=2;
    CameraState c;
    const auto p=worldToRenderPoint({8,10,14});
    c.position={p[0],p[1],p[2]};
    c.yawDegrees=-90;
    c.pitchDegrees=0;
    drawFrame(r,c,{},960,540);
    std::array<unsigned char,3> rgb{};
    glReadPixels(498,288,1,1,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
    assert(glGetError()==GL_NO_ERROR && rgb[2]==255);
    shutdownRenderer(r);
}
void testCanopyEdit() {
    World world;
    assert(ensureRegion(world,{0,0,0}));
    for (int x=14;x<=18;++x)
        assert(setBlock(world,x,12,10,BlockType::OakLeaves));
    RendererState renderer;
    assert(initializeRenderer(renderer,world));
    renderer.environment.effectsEnabled=true;
    CameraState camera;
    const std::array<double,3> eye{16,12,16};
    const auto p=worldToRenderPoint(eye);
    camera.position={float(p[0]),float(p[1]),float(p[2])};
    camera.yawDegrees=-90;
    camera.pitchDegrees=0;
    LocalLighting light;
    assert(light.update(renderer,world,nullptr,eye,false,true));
    const auto front=frame(renderer,camera);
    assert(setBlock(world,16,12,9,BlockType::OakLeaves));
    MeshUpdateStats added;
    assert(synchronizeMeshes(renderer,world,added));
    const auto intact=frame(renderer,camera);
    int through=0;
    for(int y=250;y<290;++y)for(int x=460;x<500;++x){
        const auto at=3*(960*y+x);
        through+=std::memcmp(&front[at],&intact[at],3)!=0;
    }
    assert(through>20 && through<1500);
    for(auto to:{BlockType::Air,BlockType::OakLeaves}){
        const auto from=to==BlockType::Air?BlockType::OakLeaves:BlockType::Air;
        assert(setBlock(world,16,12,10,to));
        MeshUpdateStats stats;
        assert(synchronizeMeshes(renderer,world,stats));
        light.invalidate({16,12,10},from,to);
        for(int index=0;index<3;++index){
            assert(light.update(renderer,world,nullptr,eye,false,index==0,.016));
            const auto pixels=frame(renderer,camera);
            int changed=0;
            for(int y=0;y<540;++y)for(int x=0;x<960;++x){
                const auto at=3*(960*y+x);
                if(!std::memcmp(&pixels[at],&intact[at],3))continue;
                assert(x>=408 && x<552);
                ++changed;
            }
            if(to==BlockType::Air)assert(changed>100);
            else assert(!changed);
        }
    }
    light.release();
    shutdownRenderer(renderer);
    std::cout<<"Canopy edit pixels stable across a chunk boundary\n";
}

int main(int argc,char** argv){
 assert(glfwInit());glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
 glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
 auto* w=glfwCreateWindow(960,540,"Torch regression",nullptr,nullptr);assert(w);glfwMakeContextCurrent(w);assert(gladLoadGL(glfwGetProcAddress));if(argc==2&&std::string_view(argv[1])=="--sky-only"){testRetainedSkylight();glfwDestroyWindow(w);glfwTerminate();return 0;}if(argc==2&&std::string_view(argv[1])=="--water-only"){testExactWaterVisibility();glfwDestroyWindow(w);glfwTerminate();return 0;}glfwSwapInterval(0);
 if(argc==1){testCanopyEdit();testCrownSkylight();}
 TerrainRegionSet fixture;World& world=fixture.active;assert(ensureRegion(world,{0,0,0}));
 for(int y=2;y<=10;++y)for(int z=4;z<=12;++z)for(int x=4;x<=12;++x)
  if(y==2||y==10||x==4||x==12||z==4||z==12)assert(setBlock(world,x,y,z,BlockType::Stone));
 RendererState renderer;renderer.environment.effectsEnabled=true;renderer.environment.skyEnabled=false;renderer.environment.fogEnabled=false;
 assert(initializeRenderer(renderer,world));
 CameraState camera;const auto eye=worldToRenderPoint({8,5,9});camera.position={eye[0],eye[1],eye[2]};camera.yawDegrees=-100;camera.pitchDegrees=-8;
 LocalLighting light;assert(light.update(renderer,world,&fixture,{8,5,9},false,true));
 auto dark=frame(renderer,camera);
 light.invalidate({7,3,7});assert(setBlock(world,7,3,7,BlockType::Torch));assert(light.update(renderer,world,&fixture,{8,5,9},false,true));
 auto placed=frame(renderer,camera);assert(luminance(placed)>luminance(dark)+2);
 TorchRenderer torch;assert(torch.initialize()&&torch.rebuild(world));
 testTorchGlState(torch,camera,renderer);
 RenderCounters counts;
 torch.draw(camera,960,540,true,0,counts);HotbarOverlay hud;assert(hud.initialize());Hotbar bar;bar.select(8);hud.draw(bar,960,540);
 std::vector<unsigned char> preview(960*540*3);glReadPixels(0,0,960,540,GL_RGB,GL_UNSIGNED_BYTE,preview.data());
 light.invalidate({7,3,7});assert(setBlock(world,7,3,7,BlockType::Air));assert(light.update(renderer,world,&fixture,{8,5,9},false,true));
 auto removed=frame(renderer,camera);assert(removed==dark);
 assert(light.update(renderer,world,&fixture,{8,5,9},true,false));auto held=frame(renderer,camera);assert(luminance(held)>luminance(dark)+2);
 renderer.environment.effectsEnabled=false;auto raw=frame(renderer,camera);assert(luminance(raw)>luminance(dark)+10);
 renderer.environment.effectsEnabled=true;
 // A real opening changes skylight; restoring its roof removes the light.
 for(int z=5;z<12;++z)for(int x=5;x<12;++x){assert(setBlock(world,x,10,z,BlockType::Air));light.invalidate({x,10,z});}
 assert(light.update(renderer,world,&fixture,{8,5,9},false,true));auto opened=frame(renderer,camera);assert(luminance(opened)>luminance(dark)+10);
 for(int z=5;z<12;++z)for(int x=5;x<12;++x){assert(setBlock(world,x,10,z,BlockType::Stone));light.invalidate({x,10,z});}
 assert(light.update(renderer,world,&fixture,{8,5,9},false,true));assert(frame(renderer,camera)==dark);
 // Hidden models share the terrain depth projection.
 auto sideEye=worldToRenderPoint({8,5,8});camera.position={sideEye[0],sideEye[1],sideEye[2]};camera.yawDegrees=0;camera.pitchDegrees=0;
 auto wall=frame(renderer,camera);std::vector<unsigned char> covered(960*540*3);
 for(int t=11;t<16;++t){
  const auto type=static_cast<BlockType>(t);
  assert(setBlock(world,14,5,8,type));assert(torch.rebuild(world));
  for(unsigned animation=0;animation<8;++animation){
   frame(renderer,camera);torch.draw(camera,960,540,false,(animation+.25)/12,counts,&renderer);
   glReadPixels(0,0,960,540,GL_RGB,GL_UNSIGNED_BYTE,covered.data());assert(covered==wall);
  }
  assert(setBlock(world,14,5,8,BlockType::Air));assert(setBlock(world,10,5,8,type));assert(torch.rebuild(world));
  for(unsigned animation=0;animation<8;++animation){
   frame(renderer,camera);torch.draw(camera,960,540,false,(animation+.25)/12,counts,&renderer);
   glReadPixels(0,0,960,540,GL_RGB,GL_UNSIGNED_BYTE,covered.data());assert(covered!=wall);
  }
  assert(setBlock(world,10,5,8,BlockType::Air));assert(torch.rebuild(world));
 }
 // Emission crosses a signed region border and is removed without residue.
 assert(ensureRegion(world,{-1,0,0}));assert(setBlock(world,-1,3,8,BlockType::Stone));assert(setBlock(world,-1,4,8,BlockType::Torch));
 light.invalidate({-1,4,8});assert(light.update(renderer,world,&fixture,{8,5,9},false,true));
 const auto level=[&](int x,int y,int z){
  std::vector<LightPixel> pixels(LightCellCount);glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_3D,renderer.localLightTexture);
  glGetTexImage(GL_TEXTURE_3D,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
  auto rp=worldToRenderPoint({double(x),double(y),double(z)});
  int xx=int(rp[0]-renderer.localLightMinimum[0]),yy=int(rp[1]-renderer.localLightMinimum[1]),zz=int(rp[2]-renderer.localLightMinimum[2]);
  return pixels[xx+LightSide*(yy+LightSide*zz)][1];
 };
 assert(level(0,4,8)==TorchEmission[0]-1);assert(setBlock(world,-1,4,8,BlockType::Air));light.invalidate({-1,4,8});
 assert(light.update(renderer,world,&fixture,{8,5,9},false,true));assert(level(0,4,8)==0);
 camera.position={eye[0],eye[1],eye[2]};camera.yawDegrees=-100;camera.pitchDegrees=-8;
 // Blocking queries measure scoped GPU work, not gameplay FPS.
 double gpuMedian[2]{};GLuint query=0;glGenQueries(1,&query);
 for(int mode=0;mode<2;++mode){std::vector<double> times;renderer.occlusionReady=mode!=0;
  for(int f=-16;f<100;++f){glBeginQuery(GL_TIME_ELAPSED,query);drawFrame(renderer,camera,{},960,540);glEndQuery(GL_TIME_ELAPSED);
   GLuint64 ns=0;glGetQueryObjectui64v(query,GL_QUERY_RESULT,&ns);if(f>=0)times.push_back(double(ns)/1e6);}
  std::sort(times.begin(),times.end());gpuMedian[mode]=times[50];
 }
 glDeleteQueries(1,&query);renderer.occlusionReady=true;
 std::cout<<"Scoped GPU medians (legacy, occluded): "<<gpuMedian[0]<<","<<gpuMedian[1]<<std::endl;
 assert(glGetError()==GL_NO_ERROR);

 if(argc==2){auto folder=std::filesystem::path(argv[1]);std::filesystem::create_directories(folder);
  std::ofstream gpu(folder/"gpu.csv");gpu<<"mode,median_ms,samples\nlegacy,"<<gpuMedian[0]<<",100\noccluded,"<<gpuMedian[1]<<",100\n";
  save(folder/"cave-dark.ppm",dark);save(folder/"cave-placed.ppm",placed);save(folder/"cave-held.ppm",held);save(folder/"torch-hotbar.ppm",preview);
  std::ofstream out(folder/"lighting.json");out<<"{\n  \"gpu\": \""<<glGetString(GL_RENDERER)<<"\",\n  \"dark_mean\": "<<luminance(dark)<<",\n  \"placed_mean\": "<<luminance(placed)<<",\n  \"held_mean\": "<<luminance(held)<<",\n  \"removed_identical\": true,\n  \"last_build_ms\": "<<light.lastBuildMilliseconds<<"\n}\n";
 }
 // Four-cell roof-window shifts sample exactly one bounded new strip.
 const auto oldReads=light.columnReads,oldBuilds=light.rebuilds;
 assert(light.update(renderer,world,&fixture,{12,5,9},false,false));
 assert(light.columnReads-oldReads==4*RoofSide);
 const auto movedBuilds=light.rebuilds;assert(movedBuilds==oldBuilds+1);
 assert(light.update(renderer,world,&fixture,{12,5,9},false,false));
 assert(light.rebuilds==movedBuilds);
 // The active clock freezes on pause. Rapid anchor changes queue behind one fade.
 assert(light.update(renderer,world,&fixture,{16,5,9},false,false,0));
 assert(renderer.skyTransition==0&&renderer.previousLightTexture);
 const auto fadingMinimum=renderer.localLightMinimum;
 assert(light.update(renderer,world,&fixture,{20,5,9},true,false,.075));
 assert(std::abs(renderer.skyTransition-.5f)<.0001f&&renderer.localLightMinimum!=fadingMinimum);
 assert(light.update(renderer,world,&fixture,{20,5,9},true,false,0));
 assert(std::abs(renderer.skyTransition-.5f)<.0001f); // Inactive time contributes nothing.
 assert(light.update(renderer,world,&fixture,{20,5,9},true,false,.075));
 assert(renderer.skyTransition==1);
 light.invalidate({7,10,7});
 assert(light.update(renderer,world,&fixture,{20,5,9},false,true,0));
 assert(renderer.skyTransition==1); // No stale sky survives any geometry edit.
 assert(light.update(renderer,world,&fixture,{80,5,9},false,false,0));
 assert(renderer.skyTransition==1); // Large teleports reset bounded presentation history.
 {
  World air;for(int z:{-1,0})for(int y:{-1,0})for(int x:{-1,0})assert(ensureRegion(air,{x,y,z}));
  LocalLighting centered;RendererState cr;
  for(double coordinate:{-4.1,-.1,3.9,7.9}){
   const std::array<double,3> eye{coordinate,coordinate,coordinate};
   assert(centered.update(cr,air,nullptr,eye,true,true));
   std::vector<LightPixel> values(LightCellCount);glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_3D,cr.localLightTexture);glGetTexImage(GL_TEXTURE_3D,0,GL_RGBA,GL_UNSIGNED_BYTE,values.data());
   for(int axis=0;axis<3;++axis)for(int sign:{-1,1})for(int distance=0;distance<=14;++distance){
    int p[3]={16,16,16};p[axis]+=sign*distance;assert(values[p[0]+33*(p[1]+33*p[2])][1]==std::max(0,14-distance));
   }
  }
  centered.release();glActiveTexture(GL_TEXTURE0);
  std::cout<<"Held light GPU levels14..1 and zero at14 retained at signed fractional anchors"<<'\n';
 }
 {
  TerrainRegionSet source(terrainPreset(TerrainProfile::Geology,1337));RendererState budgeted;budgeted.exactRadiusChunks=1;
  bool ready=false;for(int i=0;i<2048;++i){
   const auto before=budgeted.volumeCpuCache.primedColumns;
   assert(updateVolumeRenderer(budgeted,source,{0,4,0},{0,150,0},8,1));
   assert(budgeted.volumeCpuCache.primedColumns-before<=1);
   if(volumeWindowReady(budgeted,{0,4,0})){ready=true;break;}
  }
  assert(ready);releaseVolumeRenderer(budgeted);
  TerrainRegionSet legacy(TerrainSettings{1337,0,0,TerrainProfile::Classic});RendererState classic;classic.exactRadiusChunks=1;
  ready=false;for(int i=0;i<2048;++i){
   assert(updateVolumeRenderer(classic,legacy,{0,0,0},{0,4,0},8,1));
   if(volumeWindowReady(classic,{0,0,0})){ready=true;break;}
  }
  assert(ready);releaseVolumeRenderer(classic);
  TerrainRegionSet asynchronous(terrainPreset(TerrainProfile::Geology,1337));
  assert(activateTerrainRegion(asynchronous,{0,0,0})==TerrainRegionStatus::Generated);
  RendererState background;background.exactRadiusChunks=1;background.asyncNativeEnabled=true;
  assert(updateVolumeRenderer(background,asynchronous,{0,0,0},{0,4,0},8,1));
  assert(background.nativeWorker&&background.nativeWorker->outstanding());
  assert(setBlock(asynchronous.active,0,0,0,BlockType::OakPlanks));
  assert(refreshVolumeEdit(background,asynchronous,{0,0,0}));
  ready=false;for(int i=0;i<10000;++i){
   assert(updateVolumeRenderer(background,asynchronous,{0,0,0},{0,4,0},8,1));
   if(volumeWindowReady(background,{0,0,0})){ready=true;break;}
   std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  assert(ready&&background.nativeCompletedJobs>0&&background.nativeStaleJobs>=1);
  assert(background.volumeCpuCache.chunks.at({0,0,0}).blocks[0]==BlockType::OakPlanks);
  releaseVolumeRenderer(background);
  std::cout<<"Asynchronous native generation rejects edited snapshots and completes coverage"<<'\n';
  std::cout<<"Classic bounded native updates complete without signed-column priming"<<'\n';
  std::cout<<"Live native preparation primes at most one vertical column per update"<<'\n';
 }
 {
  PlantGeometry prototype;prototype.vertices={{0,0,0,0,0,2},{1,0,0,1,0,2},{0,1,0,0,1,2}};prototype.indices={0,1,2};PlantGpu gpu;
  assert(uploadFeaturePrototype(gpu,prototype));
  std::vector<PlantInstance> instances{{1,2,3},{-4,5,-6}};
  GLint binding=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&binding);
  assert(uploadFeatureInstances(gpu,instances));auto capacity=gpu.instanceCapacity;auto uploads=gpu.instanceUploads;
  assert(uploadFeatureInstances(gpu,instances)&&gpu.instanceUploads==uploads);
  instances.resize(1);assert(uploadFeatureInstances(gpu,instances)&&gpu.instanceCapacity==capacity);
  std::vector<PlantInstance> readback(1);glBindBuffer(GL_ARRAY_BUFFER,gpu.instances);glGetBufferSubData(GL_ARRAY_BUFFER,0,sizeof(PlantInstance),readback.data());assert(readback==instances);
  glBindBuffer(GL_ARRAY_BUFFER,GLuint(binding));instances.clear();assert(uploadFeatureInstances(gpu,instances)&&gpu.instanceCount==0&&gpu.instanceCapacity==capacity);
  GLint after=0;glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&after);assert(after==binding);releaseFeaturePrototype(gpu);
  std::cout<<"Instance buffers retain capacity, skip identical uploads and preserve GL binding"<<'\n';
 }
 {
  TerrainRegionSet flat(TerrainSettings{1337,0,0,TerrainProfile::Classic});RendererState memo;memo.horizon.source=&flat;
  for(int i=0;i<1000;++i){assert(updateHorizonRenderer(memo,flat.settings,{}, {0,4,0},12,64));if(memo.horizonCoverage.presented==12)break;}
  assert(memo.horizonCoverage.presented==12);
  for(const auto& [key,tile]:memo.horizonMeshes){
   const auto translation=worldToRenderPoint({double(key[0])*16,0,double(key[1])*16});Bounds3 expected;
   assert(tile.placementReady&&translateBounds(tile.bounds,translation,expected));
   assert(expected.min==tile.renderBounds.min&&expected.max==tile.renderBounds.max);
   for(int i=0;i<16;++i)assert(tile.model[i]==(i==12?float(translation[0]):i==13?float(translation[1]):i==14?float(translation[2]):i%5==0?1.f:0.f));
  }
  const auto inspections=memo.horizonCoverageInspections;
  for(int i=0;i<30;++i)assert(updateHorizonRenderer(memo,flat.settings,{}, {0,4,0},12,1));
  assert(memo.horizonCoverageInspections==inspections&&memo.horizonCoverage.presented==12);
  invalidateHorizon(memo.horizon,{0,0,0});assert(updateHorizonRenderer(memo,flat.settings,{}, {0,4,0},12,1));
  assert(memo.horizonCoverageInspections>inspections);
  releaseHorizonRenderer(memo);assert(!memo.horizonInspectionStamp);
  std::cout<<"Resident coverage certificate reused only while ownership stamps remain unchanged"<<'\n';
 }
 {
  TerrainRegionSet source(TerrainSettings{1337,0,0,TerrainProfile::Classic});RendererState moving;moving.asyncHorizonEnabled=true;moving.horizon.source=&source;
  assert(updateHorizonRenderer(moving,source.settings,{}, {0,4,0},12,2));assert(moving.horizonWorker->outstanding()==2);
  assert(updateHorizonRenderer(moving,source.settings,{}, {16,4,0},12,2));
  bool ready=false;for(int i=0;i<20000;++i){
   assert(updateHorizonRenderer(moving,source.settings,{}, {16,4,0},12,64));assert(moving.horizonWorker->outstanding()<=2);
   if(moving.horizonCoverage.presented==12){ready=true;break;}std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  assert(ready&&moving.horizonReusedJobs>0&&moving.horizonInFlight.empty());
  for(const auto& [key,tile]:moving.horizon.tiles){
   const auto oracle=buildHorizonMesh(source.settings,key[0],key[1],tile.mesh.step,&source);
   assert(tile.mesh.indices==oracle.indices&&tile.mesh.vertices.size()==oracle.vertices.size());
   for(std::size_t i=0;i<oracle.vertices.size();++i){const auto a=oracle.vertices[i],b=tile.mesh.vertices[i];assert(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.u==b.u&&a.v==b.v&&a.flags==b.flags);}
   assert(moving.horizonMeshes.at(key).serial==tile.serial);
  }
  assert(updateHorizonRenderer(moving,source.settings,{}, {32,4,0},12,2));
  assert(activateTerrainRegion(source,{0,0,0})==TerrainRegionStatus::Generated);assert(setBlock(source.active,17,1,0,BlockType::OakPlanks));invalidateHorizon(moving.horizon,{17,1,0});
  ready=false;for(int i=0;i<20000;++i){
   assert(updateHorizonRenderer(moving,source.settings,{}, {32,4,0},12,64));
   if(moving.horizonCoverage.presented==12){ready=true;break;}std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  assert(ready&&moving.horizonCancelledJobs+moving.horizonStaleJobs>0);
  const auto& edited=moving.horizon.tiles.at({1,0}).mesh;const auto oracle=buildHorizonMesh(source.settings,1,0,edited.step,&source);
  assert(edited.indices==oracle.indices&&edited.vertices.size()==oracle.vertices.size());
  releaseHorizonRenderer(moving);assert(moving.horizonInFlight.empty()&&!moving.horizonWorker);
  std::cout<<"Async horizon camera reuse, bounded slots, exact ownership and in-flight edit rejection passed\n";
 }
 {
  FluidMeshData data;data.ready=true;data.vertices={{0,0,0,0,0,2},{1,0,0,1,0,2},{0,0,1,0,1,2}};data.indices={0,1,2};data.waterIndices=3;
  GpuFluidMesh gpu;assert(uploadFluidMesh(gpu,data));const GLuint handle=gpu.vao;assert(glIsVertexArray(handle));
  data.vertices.clear();data.indices.clear();data.waterIndices=0;assert(uploadFluidMesh(gpu,data)&&!gpu.vao&&!glIsVertexArray(handle));
 }
 testExactWaterVisibility();testRetainedSkylight();
 testLightingContinuity(renderer);testBoundedRoof();testAsyncRoof();testSignedLightCache();testScopedLightEdits();testNativeEditCoverage();testStaticLighting(argc==2?argv[1]:nullptr);
 hud.release();torch.release();assert(torch.uniformQueryCount()==0);assert(torch.initialize()&&torch.rebuild(World{}));{RenderCounters counts;torch.draw(camera,960,540,true,0,counts);assert(torch.uniformQueryCount()>0);}torch.release();light.release();shutdownRenderer(renderer);testDaylightLightingScene(argc==2?argv[1]:nullptr);testHeldTorchFrames(argc==2?argv[1]:nullptr);testTorchOrbit();testCaveReadability(argc==2?argv[1]:nullptr);glfwDestroyWindow(w);glfwTerminate();
 std::cout<<"Torch/cave/held-source GPU regression passed\n";
}
