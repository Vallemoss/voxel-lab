// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/GeologyFields.hpp"
#include "terrain/GeologySoil.hpp"
#include "terrain/TerrainChunk.hpp"
#include "terrain/SurfaceSurvey.hpp"
#include "terrain/LandformSurvey.hpp"
#include "render/horizon/HorizonMesh.hpp"
#include <cassert>
#include <array>
#include <cmath>
#include <iostream>
namespace voxel_tests::geological_water {
int run(){
 unsigned edges=0,basins=0,confluences=0;
 for(auto seed:{1337u,42u,2026u}){
  auto settings=terrainPreset(TerrainProfile::Geology,seed);
  for(int bz:{-1,0,1})for(int bx:{-1,0,1})for(int cz=0;cz<8;++cz)for(int cx=0;cx<8;++cx){
   auto node=watershedNode(seed,bx*8+cx,bz*8+cz);
   if(node.terminal){
    ++basins;
    for(int dz=-20;dz<=20;dz+=4)for(int dx=-20;dx<=20;dx+=4){if(dx*dx+dz*dz>400)continue;
     auto f=sampleGeologyFields(seed,int(node.x)+dx,int(node.z)+dz);
     assert(f.drainageCandidate&&f.waterY==node.waterY&&f.height<f.waterY);
     assert(geologyWaterHeight(f,f.height)==node.waterY);
    }
    continue;
   }
   auto parent=watershedNode(seed,node.parentX,node.parentZ);int previous=node.waterY,steps=int(std::max(std::abs(parent.x-node.x),std::abs(parent.z-node.z)));
   ++edges;assert(parent.waterY<node.waterY);
   for(int t=0;t<=steps;++t){
    int x=int(node.x+(parent.x-node.x)*t/steps),z=int(node.z+(parent.z-node.z)*t/steps);
    auto f=sampleGeologyFields(seed,x,z);assert(f.segmentsEvaluated<=5);
    if(!(f.drainageCandidate&&f.height<f.waterY&&f.waterY<=previous)){std::cerr<<"water edge fail seed="<<seed<<" node="<<node.cellX<<","<<node.cellZ<<" t="<<t<<"/"<<steps<<" xz="<<x<<","<<z<<" distance="<<f.riverDistance<<" basin="<<f.basinDistance<<" bed="<<f.height<<" water="<<f.waterY<<" previous="<<previous<<std::endl;assert(false);}
    previous=f.waterY;
    if((cx+cz)%8==0&&(t==0||t==steps||t==steps/2)){
     std::array<BlockType,513> range;assert(sampleTerrainRange(settings,x,z,-256,range));HorizonColumn horizon;assert(sampleHorizonColumn(settings,x,z,horizon));
     assert(horizon.height==f.waterY&&horizon.type==BlockType::Water);
     if(t==steps/2)for(int dz=-16;dz<=16;dz+=2)for(int dx=-16;dx<=16;dx+=2){auto bank=sampleGeologyFields(seed,x+dx,z+dz);if(bank.height<bank.waterY)assert(bank.drainageCandidate);}
     auto survey=inspectSurface(settings,x,z);assert(survey.supported&&survey.waterHeight==f.waterY&&!survey.fields.drySwale);
     assert(survey.feature==(f.basinDistance<=28?SurfaceFeature::TerminalBasin:SurfaceFeature::RiverChannel));
     assert(surveyLandform(settings,x,z).soilDepth==sampleGeologySoil(settings,x,z,f.height).depth);
     auto address=splitBlockPosition({x,f.waterY,z});Chunk chunk;assert(sampleTerrainChunk(settings,address.chunk,chunk)==TerrainChunkStatus::Ready);
     assert(getChunkBlock(chunk,address.local.x,address.local.y,address.local.z)==BlockType::Water);
     for(int y:{f.height,f.height+1,f.waterY,f.waterY+1}){BlockType point;assert(sampleTerrainBlock(settings,{x,y,z},point));assert(point==range[y+256]&&point==terrainLayer(settings,{x,y,z},f.height));if(y>f.height)assert(point==(y<=f.waterY?BlockType::Water:BlockType::Air));}
    }
   }
   assert(previous==parent.waterY);
   int children=0;for(auto d:std::array<std::array<int,2>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}){auto child=watershedNode(seed,node.cellX+d[0],node.cellZ+d[1]);children+=!child.terminal&&child.parentX==node.cellX&&child.parentZ==node.cellZ;}
   if(children>1){++confluences;auto f=sampleGeologyFields(seed,int(node.x),int(node.z));assert(f.waterY==node.waterY&&f.height<node.waterY);}
  }
  for(int z:{INT32_MIN,-2049,-1,0,2048,INT32_MAX})for(int x:{INT32_MIN,-2049,-1,0,2048,INT32_MAX}){
   int h;assert(sampleTerrainHeight(settings,x,z,h));auto f=sampleGeologyFields(seed,x,z);assert(f.segmentsEvaluated<=5);
   std::array<BlockType,513> range;assert(sampleTerrainRange(settings,x,z,-256,range));
   for(int y:{-256,-17,0,17,128,256}){BlockType point;assert(sampleTerrainBlock(settings,{x,y,z},point));assert(point==range[y+256]);}
  }
  // Catchment boundaries remain dry and connected only through their own terminal basin.
  for(int edge:{-2048,0,2048})for(int p=-2200;p<2200;p+=37){auto f=sampleGeologyFields(seed,edge,p);assert(!f.drainageCandidate&&geologyWaterHeight(f,f.height)==f.height);}
 }
 assert(edges>1000&&basins==27&&confluences>100);
 std::cout<<edges<<" downstream edges, "<<basins<<" flat terminal basins, "<<confluences<<" confluences verified\n";
 return 0;
}
const bool registered=test_harness::add("geological_water",run);
}
