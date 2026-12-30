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
#include <limits>
namespace voxel_tests::expanded_material_registry {
int run(){
 static_assert(sizeof(PackedVertex)==4&&sizeof(BlockType)==1);
 for(unsigned material=0;material<AtlasActiveLayers;++material)for(unsigned normal=0;normal<6;++normal){
  MeshVertex v{-.5f,15.5f,.5f,1,0};v.material=std::uint8_t(material);v.normal=std::uint8_t(normal);
  PackedVertex p;assert(packVertex(v,p)&&packedX(p)==0&&packedY(p)==16&&packedZ(p)==1&&packedUV(p)==1&&packedNormal(p)==normal&&packedMaterial(p)==material);
 }
 assert(blockFaceLayer(BlockType::Stone,2)==3&&blockFaceLayer(BlockType::Cobblestone,2)==12&&blockFaceLayer(BlockType::OakLog,2)==7&&blockFaceLayer(BlockType::OakLog,0)==6);
 BlockInventory inventory;assert(collectBrokenBlock(inventory,BlockType::Stone));assert(inventory.counts[4]==1);
 assert(!craftOakPlanks(inventory));assert(collectBrokenBlock(inventory,BlockType::OakLog)&&craftOakPlanks(inventory));assert(inventory.counts[5]==4&&inventory.counts[6]==0);
 inventory.counts[6]=1;inventory.counts[5]=std::numeric_limits<std::uint32_t>::max();auto previous=inventory.counts;assert(!craftOakPlanks(inventory)&&inventory.counts==previous);
 for(unsigned type=0;type<BlockTypeCount;++type){WorldSave save;save.edits={{{0,4,0},BlockType(type)}};auto bytes=encodeWorldSave(save);WorldSave out;assert(!bytes.empty()&&decodeWorldSave(bytes,out)&&out.edits[0].type==BlockType(type));}
 for(unsigned i=0;i<6;++i){auto kind=AnimatedTexture(i);assert(textureAnimationLayer(kind,0)==AnimationLayers[i][0]);assert(textureAnimationLayer(kind,1.0/AnimationFps[i])==AnimationLayers[i][1]);assert(textureAnimationLayer(kind,std::numeric_limits<double>::infinity())==AnimationLayers[i][0]);}
return 0;
}
const bool registered=test_harness::add("expanded_material_registry",run);
}
