// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "render/Renderer.hpp"
#include "render/horizon/HorizonRenderer.hpp"
#include "render/streaming/VolumeRenderer.hpp"
#include "render/water/FluidRenderer.hpp"
#include "render/SceneSpace.hpp"
#include "app/Camera.hpp"
#include <cassert>
#include <iostream>
#include <vector>
#include <fstream>
#include <filesystem>
#include "../../tools/probes/WaterLab.hpp"
static void compareWaterUploads(){
 for(bool finite:{false,true})for(bool mirror:{false,true}){
  TerrainRegionSet source;
  std::size_t uploads=0,bytes=0;
  GpuFluidMesh gpu{};
  water_lab::run(source.active,finite,mirror,[&](const auto& dirty,auto pos,const auto& water,const auto& old){
   // Quantise conserved units only at the boundary with the eight-level mesh format.
   if(finite){
    for(int x=1;x<water_lab::X-1;++x)for(int y=1;y<water_lab::Y;++y)for(int z=1;z<water_lab::Z-1;++z){
     auto i=water_lab::key(x,y,z);
     if(old[i]==water[i])continue;
     auto p=pos(x,y,z);
     if(getBlock(source.active,p.x,p.y,p.z)==BlockType::Stone)continue;
     int level=(water[i]+31)/32;
     auto type=level==8?BlockType::Water:flowingWater(8-level);
     if(getBlock(source.active,p.x,p.y,p.z)!=type)
      assert(setBlock(source.active,p.x,p.y,p.z,type));
    }
   }
   for(auto [x,z]:dirty){
    auto data=buildFluidSurface(source,{x,0,z});
    assert(data.ready&&uploadFluidMesh(gpu,data));
    if(!data.indices.empty()){
     ++uploads;
     bytes+=data.vertices.size()*sizeof(HorizonVertex)+data.indices.size()*sizeof(std::uint32_t);
    }
   }
  });
  releaseFluidMesh(gpu);
  assert(uploads>0 && glGetError()==GL_NO_ERROR);
  std::cout<<"fluid uploads "<<finite<<" "<<mirror<<" "<<uploads<<" "<<bytes<<std::endl;
 }
}
void testExactWaterVisibility(){
 compareWaterUploads();
 TerrainRegionSet source(TerrainSettings{1337,0,0});assert(activateTerrainRegion(source,{0,0,0})==TerrainRegionStatus::Generated);
 for(int z=4;z<12;++z)for(int x=4;x<12;++x)assert(setBlock(source.active,x,1,z,BlockType::Water));
 RendererState r;assert(initializeRenderer(r,source.active));for(auto& mesh:r.meshes)releaseChunkMesh(mesh);r.meshes.clear();
 r.environment.effectsEnabled=true;r.environment.lightingEnabled=false;r.environment.fogEnabled=false;r.frustumCullingEnabled=false;
 r.horizon.source=&source;r.horizon.exactVoxels=true;r.retainHorizonCpuPayload=false;
 assert(updateHorizonRenderer(r,source.settings,{}, {8,7,14},12,1));assert(r.horizonMeshes.at({0,0}).waterCount>0&&r.horizonMeshes.at({0,0}).solidCount>0);
 assert(r.horizon.tiles.at({0,0}).mesh.vertices.empty()&&r.horizon.tiles.at({0,0}).mesh.indices.empty());
 r.detailedMin={10000,10000,10000};r.detailedMax={10001,10001,10001};
 CameraState c;auto p=worldToRenderPoint({8,7,14});c.position={p[0],p[1],p[2]};c.yawDegrees=-90;c.pitchDegrees=-40;
 const auto frame=[&]{glViewport(0,0,960,540);drawFrame(r,c,{},960,540);glFinish();std::vector<unsigned char> out(960*540*3);glReadPixels(0,0,960,540,GL_RGB,GL_UNSIGNED_BYTE,out.data());return out;};
 const auto save=[](const char* name,const std::vector<unsigned char>& image){std::filesystem::create_directories("benchmark-results/water-185-images");std::ofstream out(std::string("benchmark-results/water-185-images/")+name,std::ios::binary);out<<"P6\n960 540\n255\n";for(int y=539;y>=0;--y)out.write(reinterpret_cast<const char*>(image.data()+y*960*3),960*3);};
 const auto far=frame();save("far.ppm",far);
 GpuChunkMesh native;native.chunk={0,0,0};auto translation=worldToRenderPoint({0,0,0});for(int i=0;i<3;++i)native.translation[i]=float(translation[i]);
 assert(uploadChunkMesh(native,buildTerrainVisualMesh(source,{0,0,0}),{0,0,0}));assert(uploadFluidMesh(native.fluid,buildFluidSurface(source,{0,0,0})));
 r.volumeColumns[{0,0}].push_back(native);
 r.volumeColumnRevisions[{0,0}]=2;
 r.volumeCommittedRevisions[{0,0}]=1;
 assert(frame()==far);
 r.volumeCommittedRevisions[{0,0}]=2;
 const auto near=frame();save("near.ppm",near);std::size_t different=0;
 for(std::size_t i=0;i<far.size();++i)different+=std::abs(int(far[i])-int(near[i]))>3;
 std::cout<<"Exact far/near water component differences "<<different<<" / "<<far.size()<<std::endl;assert(different<far.size()/200);
 const auto opaqueHandle=r.volumeColumns.at({0,0}).front().vao;
 assert(setBlock(source.active,8,1,8,BlockType::WaterFlow3));
 const std::array<GridPosition,2> edits{{{8,1,8},{8,1,8}}};
 assert(refreshVolumeFluids(r,source,edits));
 assert(r.volumeColumns.at({0,0}).front().vao==opaqueHandle);
 assert(glIsVertexArray(opaqueHandle)&&glGetError()==GL_NO_ERROR);
 r.submerged=true;p=worldToRenderPoint({8,.8,8});c.position={p[0],p[1],p[2]};c.pitchDegrees=0;const auto under=frame();
 const auto at=3*(500*960+10);assert(under[at+2]>under[at]&&under[at+1]>under[at]);
 assert(glGetError()==GL_NO_ERROR);shutdownRenderer(r);std::cout<<"Exact water transparency, source height and underwater camera GPU regression passed\n";
}
