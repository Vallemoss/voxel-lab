// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "TestHarness.hpp"
#include "render/horizon/PackedHorizonVertex.hpp"
#include "world/Fluid.hpp"
#include <cassert>
namespace {int run(){
 HorizonMesh mixed;
 for(unsigned layer:{14,1,15,2,14}){
  const auto base=mixed.vertices.size();
  for(auto i:HorizonQuad)mixed.indices.push_back(unsigned(base+i));
  for(int k=0;k<4;++k)mixed.vertices.push_back({float(k),0,0,0,0,layer<<3});
 }
 auto tile=packExactTile(mixed);
 assert(tile&&tile->indexCounts[0]==12&&tile->indexCounts[1]==6&&tile->indexCounts[2]==12);
 std::size_t i=0;
 for(unsigned layer:{1,2,15,14,14})for(int k=0;k<4;++k){
  const auto& v=tile->vertices.at(i++);
  assert(v.flags==(layer<<3)&&v.x==80*k);
 }
 mixed.indices.back()=3;
 assert(!packExactTile(mixed));
 for(float y:{-256.5f,-.5f,256.5f})for(unsigned distance=0;distance<=8;++distance){
  const auto h=distance==0?.9f:float(fluidHeight(distance==8?BlockType::WaterFalling:flowingWater(distance),BlockType::Air));
  HorizonVertex v{15.5f,y+h,-.5f,16,513,65535};const auto packed=packHorizonVertex(v);assert(packed);
  assert(std::abs(packed->y/80.f-v.y)<.00002f&&packed->flags==65535&&packed->u==16&&packed->v==513);
 }
 assert(!packHorizonVertex({0,500,0,0,0,0})&&!packHorizonVertex({0,0,0,.1f,0,0}));return 0;
}const bool registered=test_harness::add("compact_exact_vertices_preserve_water_levels_bounds_uvs_and_flags",run);}
