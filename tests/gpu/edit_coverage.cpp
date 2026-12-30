// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/lighting/LocalLighting.hpp"
#include "render/Renderer.hpp"
#include "render/streaming/VolumeRenderer.hpp"
#include "render/horizon/HorizonRenderer.hpp"
#include "render/horizon/HorizonFog.hpp"
#include "render/SceneSpace.hpp"
#include "app/Camera.hpp"
#include <cassert>
#include <iostream>
#include <thread>
namespace {
std::vector<float> roofs(GLuint t){std::vector<float> p(RoofSide*RoofSide);glBindTexture(GL_TEXTURE_2D,t);glGetTexImage(GL_TEXTURE_2D,0,GL_RED,GL_FLOAT,p.data());return p;}
std::vector<LightPixel> field(GLuint t){std::vector<LightPixel> p(LightCellCount);glBindTexture(GL_TEXTURE_3D,t);glGetTexImage(GL_TEXTURE_3D,0,GL_RGBA,GL_UNSIGNED_BYTE,p.data());return p;}
}
void testScopedLightEdits(){
 World w;assert(ensureRegion(w,{0,0,0}));assert(ensureRegion(w,{1,0,0}));for(int y:{2,9,10})assert(setBlock(w,40,y,8,BlockType::Stone));for(int z=4;z<=12;++z)for(int x=4;x<=12;++x){assert(setBlock(w,x,2,z,BlockType::Stone));assert(setBlock(w,x,10,z,BlockType::Stone));}
 assert(setBlock(w,8,6,8,BlockType::Stone));assert(setBlock(w,8,5,8,BlockType::Torch));LocalLighting light,reference;RendererState r,rr;
 assert(light.update(r,w,nullptr,{8,5,8},false,true));const auto roof=roofs(r.skyRoofTexture);const auto reads=light.columnReads;
 assert(light.updateAsync(r,w,nullptr,{8,-64,8},false,false,.15));assert(light.roofReady&&light.roofCoverageRetained&&!light.asyncPending&&light.columnReads==reads&&roofs(r.skyRoofTexture)==roof&&r.skyTransition==1&&!r.previousLightTexture);
 assert(light.updateAsync(r,w,nullptr,{8,5,8},false,false,.15));
 assert(setBlock(w,8,6,8,BlockType::Air));light.invalidate({8,6,8},BlockType::Stone,BlockType::Air);assert(light.updateAsync(r,w,nullptr,{8,5,8},false,false,.15));assert(light.roofReady&&!light.asyncPending&&light.columnReads==reads&&roofs(r.skyRoofTexture)==roof);
 assert(setBlock(w,8,5,8,BlockType::Air));light.invalidate({8,5,8},BlockType::Torch,BlockType::Air);assert(light.updateAsync(r,w,nullptr,{8,5,8},false,false,.15));assert(light.roofReady&&!light.asyncPending&&roofs(r.skyRoofTexture)==roof);
 assert(reference.update(rr,w,nullptr,{8,5,8},false,true));assert(field(r.localLightTexture)==field(rr.localLightTexture));
 assert(setBlock(w,8,10,8,BlockType::Air));light.invalidate({8,10,8},BlockType::Stone,BlockType::Air);assert(light.updateAsync(r,w,nullptr,{8,5,8},false,false,.15));assert(!light.roofReady&&light.roofCoverageRetained&&light.asyncPending);
 for(int i=0;i<2000&&(!light.roofReady||light.asyncPending);++i){assert(light.updateAsync(r,w,nullptr,{8,5,8},false,false,.15));std::this_thread::sleep_for(std::chrono::milliseconds(1));}
 assert(light.roofReady&&!light.asyncPending);reference.invalidateAll();assert(reference.update(rr,w,nullptr,{8,5,8},false,true));assert(roofs(r.skyRoofTexture)==roofs(rr.skyRoofTexture)&&field(r.localLightTexture)==field(rr.localLightTexture));
 assert(setBlock(w,8,10,8,BlockType::Stone));light.invalidate({8,10,8},BlockType::Air,BlockType::Stone);assert(light.updateAsync(r,w,nullptr,{8,5,8},false,false,.15));assert(!light.roofReady);assert(field(r.localLightTexture)!=std::vector<LightPixel>(LightCellCount));
 // Two roof edits outside the local 33-cube, separated by snapshot preparation,
 // must not certify the old published higher roof as current terrain.
 assert(setBlock(w,40,10,8,BlockType::Air));light.invalidate({40,10,8},BlockType::Stone,BlockType::Air);assert(light.updateAsync(r,w,nullptr,{8,5,8},false,false,.15,1,0));
 assert(setBlock(w,40,9,8,BlockType::Air));light.invalidate({40,9,8},BlockType::Stone,BlockType::Air);
 for(int i=0;i<2000;++i){assert(light.updateAsync(r,w,nullptr,{8,5,8},false,false,.15,1,0));if(light.roofReady&&!light.asyncPending)break;std::this_thread::sleep_for(std::chrono::milliseconds(1));}
 assert(light.roofReady&&!light.asyncPending);reference.invalidateAll();assert(reference.update(rr,w,nullptr,{8,5,8},false,true));assert(roofs(r.skyRoofTexture)==roofs(rr.skyRoofTexture));
 light.release();reference.release();std::cout<<"Scoped roof GPU regression passed: vertical jump retained, below-roof/torch edits retained, opening/closing conservative and current RGB immediate\n";
}
void testNativeEditCoverage(){
 TerrainRegionSet source(terrainPreset(TerrainProfile::Geology,1337));auto& w=source.active;
 for(int y=3;y<=4;++y)for(int z=1;z<=2;++z)for(int x=-1;x<=0;++x)assert(activateTerrainRegion(source,{x,y,z})==TerrainRegionStatus::Generated);
 for(int z=35;z<=74;++z)for(int y=118;y<=125;++y)for(int x=-12;x<=-4;++x)assert(setBlock(w,x,y,z,(x==-12||x==-4||y==118||y==125||z==35||z==74)?BlockType::Stone:BlockType::Air));
 RendererState r;r.environment.effectsEnabled=true;r.environment.lightingEnabled=false;r.environment.clock.phase=.5;
 assert(initializeRenderer(r,w));r.volumeTarget=VisualColumnWindow{-2,0,1,3};const std::array<double,3> eye{-8,121,40};GridPosition center{0,3,2};
 // Partial uploads never certify a full column.
 assert(updateVolumeRenderer(r,source,center,eye,1));assert(r.volumePendingKey&&!currentVolumeColumn(r,*r.volumePendingKey,source.settings,&source));
 for(int i=0;i<1000&&!volumeWindowReady(r,center);++i){assert(updateVolumeRenderer(r,source,center,eye,64));}
 assert(volumeWindowReady(r,center));
 r.horizon.source=&source;for(int i=0;i<1000;++i){assert(updateHorizonRenderer(r,source.settings,center,eye,12,16));if(r.horizonCoverage.fallback>=3)break;}assert(r.horizonCoverage.fallback>=3);
 CameraState c;const auto e=worldToRenderPoint(eye);c.position={e[0],e[1],e[2]};c.yawDegrees=90;c.pitchDegrees=0;
 auto pixels=[&]{drawFrame(r,c,{},960,540);std::vector<unsigned char> p(960*540*4);glReadPixels(0,0,960,540,GL_RGBA,GL_UNSIGNED_BYTE,p.data());return p;};
 r.horizonFogEnd=50;const auto before=pixels();const auto coverage=r.horizonCoverage.fallback;
 const GridPosition edit{-4,121,39};assert(setBlock(w,edit.x,edit.y,edit.z,BlockType::Air));assert(refreshVolumeEdit(r,source,edit));invalidateHorizon(r.horizon,edit);
 r.asyncHorizonEnabled=true;
 assert(updateHorizonRenderer(r,source.settings,center,eye,12,1,0));
 assert(r.horizonCoverage.fallback>=coverage&&r.horizonFogEnd==50&&!r.horizon.dirty.empty());
 auto lookup=[&](HorizonKey k)->std::optional<HorizonUploadStamp>{auto it=r.horizonMeshes.find(k);if(it==r.horizonMeshes.end())return {};auto& t=it->second;return HorizonUploadStamp{t.serial,t.step,!t.exteriorHeightfield,bool(t.vao&&t.vbo&&t.ebo)};};
 const auto legacy=inspectHorizonCoverage(r.horizon,lookup);const auto current=inspectHorizonCoverage(r.horizon,lookup,[&](HorizonKey k){return currentVolumeColumn(r,k,source.settings,&source);});
 assert(legacy.fallback==-1&&current.fallback>=coverage&&!r.horizon.dirty.empty());
 const auto after=pixels();assert(before==after); // Off-axis edit cannot change the far sealed-cave image.
 r.horizonFogEnd=horizonFogLimit(12,legacy.fallback,8,8,7.5);const auto withdrawn=pixels();assert(withdrawn!=after);
 auto wrong=source.settings;++wrong.seed;assert(!currentVolumeColumn(r,{-1,2},wrong,&source));assert(!currentVolumeColumn(r,{-1,2},source.settings,nullptr));
 ++r.volumeColumnRevisions[{-1,2}];assert(!currentVolumeColumn(r,{-1,2},source.settings,&source));
 std::cout<<"Native cave edit GPU regression passed: legacy/current coverage "<<legacy.fallback<<'/'<<current.fallback<<", retained fog pixels identical; withdrawn legacy fog differs\n";
 shutdownRenderer(r);
}
