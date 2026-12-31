// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/geometry/PackedVertex.hpp"
#include "render/materials/BlockMaterials.hpp"
#include "render/materials/TextureAnimation.hpp"
#include "player/BlockInventory.hpp"
#include "persistence/Save.hpp"
#include <cassert>
#include "render/lighting/SkyColumn.hpp"
#include "render/horizon/HorizonMesh.hpp"
#include <limits>
namespace voxel_tests::expanded_material_registry {
int run(){
 static_assert(blockFaceLayer(BlockType::MossyStone,2)==11 && blocksDaylight(BlockType::MossyStone));
 static_assert(sizeof(PackedVertex)==4&&sizeof(BlockType)==1);
 for(unsigned material=0;material<AtlasActiveLayers;++material)for(unsigned normal=0;normal<6;++normal){
  MeshVertex v{-.5f,15.5f,.5f,1,0};v.material=std::uint8_t(material);v.normal=std::uint8_t(normal);
  PackedVertex p;assert(packVertex(v,p)&&packedX(p)==0&&packedY(p)==16&&packedZ(p)==1&&packedUV(p)==1&&packedNormal(p)==normal&&packedMaterial(p)==material);
 }
 assert(blockFaceLayer(BlockType::Stone,2)==3&&blockFaceLayer(BlockType::Cobblestone,2)==12&&blockFaceLayer(BlockType::OakLog,2)==7&&blockFaceLayer(BlockType::OakLog,0)==6);
 for(unsigned i=0;i<8;++i){
  const auto type=BlockType(unsigned(BlockType::CoalOre)+i);
  World world;
  assert(ensureRegion(world,{0,0,0})&&setBlock(world,1,1,1,type));
  auto mesh=buildChunkMesh(world,{0,0,0});
  assert(mesh.indices.size()==36);
  for(auto& v:mesh.vertices){
   PackedVertex packed;
   assert(packVertex(v,packed)&&packedMaterial(packed)==OreLayerBase+i);
  }
 }
 std::vector<BlockType> voxels(18*18*515,BlockType::Air);
 for(unsigned i=0;i<8;++i)voxels[1+2*i+18*(1+18*257)]=BlockType(unsigned(BlockType::CoalOre)+i);
 auto horizon=meshExactCells({},voxels);
 std::array<int,8> faces{};
 for(const auto& vertex:horizon.vertices){
  auto layer=(vertex.flags>>3)&255u;
  assert(layer>=OreLayerBase&&layer<OreLayerEnd);
  ++faces[layer-OreLayerBase];
 }
 for(auto count:faces)assert(count==24);
 World oak;
 assert(ensureRegion(oak,{0,0,0}));
 assert(setBlock(oak,1,1,1,BlockType::OakLog));
 assert(setBlock(oak,1,2,1,BlockType::OakLeaves));
 assert(buildChunkMesh(oak,{0,0,0}).indices.size()==11*6);
 assert(highestSkyBlock(3,[&](int y){return queryBlock(oak,1,y,1);})==1);
 assert(setBlock(oak,1,2,2,BlockType::OakLeaves));
 assert(buildChunkMesh(oak,{0,0,0}).indices.size()==17*6);
 std::fill(voxels.begin(),voxels.end(),BlockType::Air);
 for(int z:{1,2})voxels[2+18*(z+1+18*259)]=BlockType::OakLeaves;
 const auto crown=meshExactCells({},voxels);
 int internal=0;
 for(const auto& v:crown.vertices){
  assert((v.flags>>11)==31u);
  if((v.flags&7u)>=4 && v.z==1.5f)++internal;
 }
 assert(internal==8);
 assert(setBlock(oak,1,2,1,BlockType::Air));
 assert(highestSkyBlock(3,[&](int y){return queryBlock(oak,1,y,1);})==1);
 BlockInventory inventory;assert(collectBrokenBlock(inventory,BlockType::Stone));assert(inventory.count(survival::Item::Cobblestone)==1);
 assert(!craftOakPlanks(inventory));assert(collectBrokenBlock(inventory,BlockType::OakLog)&&craftOakPlanks(inventory));assert(inventory.count(survival::Item::Planks)==4&&inventory.count(survival::Item::Log)==0);
 for(unsigned n=0;n<inventory.capacity();++n)inventory.slots[n]=survival::fresh(survival::Item::Log,64);
 auto previous=inventory;assert(!craftOakPlanks(inventory)&&inventory==previous);
 for(unsigned type=0;type<BlockTypeCount;++type){WorldSave save;save.edits={{{0,4,0},BlockType(type)}};auto bytes=encodeWorldSave(save);WorldSave out;assert(!bytes.empty()&&decodeWorldSave(bytes,out)&&out.edits[0].type==BlockType(type));}
 for(unsigned i=0;i<6;++i){auto kind=AnimatedTexture(i);assert(textureAnimationLayer(kind,0)==AnimationLayers[i][0]);assert(textureAnimationLayer(kind,1.0/AnimationFps[i])==AnimationLayers[i][1]);assert(textureAnimationLayer(kind,std::numeric_limits<double>::infinity())==AnimationLayers[i][0]);}
return 0;
}
const bool registered=test_harness::add("expanded_material_registry",run);
}
