// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
#include "render/lighting/SkyColumn.hpp"
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "LightVolume.hpp"
#include "SkylightCache.hpp"
#include "render/streaming/TerrainVisual.hpp"
#include "render/streaming/RoofWorker.hpp"
#include <glad/gl.h>
#include <map>
#include <climits>
#include <chrono>
struct RendererState;
// Covers all 96-cell plants, their half-cell geometry, and four-cell camera anchors.
inline constexpr int RoofSide=RoofWorkerSide;
// Main-thread owner. Caches column visibility independently from dynamic emission.
class LocalLighting {
 SkylightCache skylight;
 std::optional<ChunkKey> solvedSection;
 GLuint skyPages=0,skyIndex=0;
 std::optional<ChunkKey> skyEyeChunk;
 std::uint64_t skyMapping=UINT64_MAX;
 bool uploadSkylight(RendererState&,GridPosition);
 GLuint volumeTexture=0,previousTexture=0,roofTexture=0;
 bool volumeAllocated=false,previousAllocated=false,roofAllocated=false;
 double transitionSeconds=.15;
 std::map<std::array<int,2>,int> roofs;
 std::map<ChunkKey,Chunk> cellChunks;
 GridPosition lastMinimum{},lastRoofMinimum{};
 std::optional<GridPosition> lastHeld;
 bool ready=false,fieldDirty=false,columnsDirty=false,deferRoof=false,conservativeNeeded=true,roofPublicationNeeded=true;
 std::vector<std::array<int,2>> editedRoofs;
 std::vector<std::array<int,2>> roofQueue;
 std::optional<GridPosition> workAnchor,localAnchor,requestedAnchor;std::size_t roofCursor=0,localCursor=0;double workSeconds=0;std::chrono::steady_clock::time_point workStarted;
 std::unique_ptr<RoofWorker> roofWorker;
 std::shared_ptr<TerrainRegionSet> roofSnapshot;std::vector<RegionKey> snapshotKeys;
 std::vector<std::array<int,2>> workerEdits;std::vector<int> publishedRoofs;
 std::size_t snapshotCursor=0;GridPosition snapshotAnchor{};std::uint64_t contentRevision=0;
 bool workerReset=true,workerSeeded=false;std::optional<TerrainSettings> workerSettings;std::optional<bool> workerProcedural;std::chrono::steady_clock::time_point asyncStarted;
 void invalidateWorker(bool all);
 bool conservative(RendererState&,GridPosition anchor,bool full=true);
 int highest(const TerrainRegionSet*,const World&,int x,int z);
public:
 std::uint64_t lightRevision() const { return contentRevision; }
 std::uint64_t skyRevision() const { return skylight.mappingRevision; }
 double lastSourceMilliseconds=0;
 std::size_t lastNativeHits=0;
 double lastBuildMilliseconds=0,lastRoofMilliseconds=0,lastFieldMilliseconds=0,lastUploadMilliseconds=0;
 std::size_t rebuilds=0,columnReads=0,sourceChunkReads=0,propagationSteps=0,pendingColumns=0,workFrames=0;
 std::size_t cachedCellChunks()const{return cellChunks.size();}
 double completionSeconds=0;bool roofReady=false,roofCoverageRetained=false;
 double lastSnapshotMilliseconds=0,lastWorkerMilliseconds=0;std::size_t workerJobs=0,cancelledJobs=0,staleJobs=0,workerReads=0,workerCacheColumns=0,snapshotBytes=0,asyncPending=0,lastSnapshotRegions=0;
 bool updateAsync(RendererState&,const World&,const TerrainRegionSet*,std::array<double,3> eye,bool held,bool dirty,double activeSeconds=.15,std::size_t regionBudget=8,double milliseconds=1);
 bool updateBounded(RendererState&,const World&,const TerrainRegionSet*,std::array<double,3> eye,bool held,bool dirty,double activeSeconds=.15,std::size_t columnBudget=512,double milliseconds=1);
 bool update(RendererState&,const World&,const TerrainRegionSet*,std::array<double,3> eye,bool held,bool dirty,double activeSeconds=.15);
 void invalidate(GridPosition p,BlockType before,BlockType after){
  const bool opacityChanged=blocksDaylight(before)!=blocksDaylight(after);
  bool roofChanged=true;
  if(isKnownBlock(before)&&isKnownBlock(after)){
   const bool wasOpaque=blocksDaylight(before),isOpaque=blocksDaylight(after);
   if(wasOpaque==isOpaque)roofChanged=false;
   else{
    auto found=roofs.find({p.x,p.z});int roof=INT_MAX;
    if(found!=roofs.end())roof=found->second;
    else{const long long x=static_cast<long long>(p.x)-lastRoofMinimum.x,z=static_cast<long long>(p.z)-lastRoofMinimum.z;if(roofCoverageRetained&&!roofPublicationNeeded&&x>=0&&x<RoofSide&&z>=0&&z<RoofSide&&publishedRoofs.size()==RoofSide*RoofSide)roof=publishedRoofs[std::size_t(x+RoofSide*z)];}
    if(roof!=INT_MAX)roofChanged=isOpaque?p.y>roof:p.y>=roof;
   }
  }
  if(opacityChanged){
   skylight.invalidate(p,roofChanged);
   if(!roofChanged)invalidateWorker(false);
  }
  invalidate(p,roofChanged);
 }
 void invalidate(GridPosition p){skylight.invalidate(p);invalidate(p,true);}
 void invalidate(GridPosition p,bool roofChanged){
  fieldDirty=true;
  if(roofChanged){
  if(workerEdits.size()<RoofSide*RoofSide)workerEdits.push_back({p.x,p.z});else{workerReset=true;workerEdits.clear();}invalidateWorker(false);roofs.erase({p.x,p.z});columnsDirty=true;if(editedRoofs.size()<RoofSide*RoofSide)editedRoofs.push_back({p.x,p.z});else{conservativeNeeded=true;editedRoofs.clear();}roofPublicationNeeded=true;workAnchor.reset();localAnchor.reset();}
  for(auto d:{GridPosition{},GridPosition{1,0,0},GridPosition{-1,0,0},GridPosition{0,1,0},GridPosition{0,-1,0},GridPosition{0,0,1},GridPosition{0,0,-1}}){
   const long long x=static_cast<long long>(p.x)+d.x,y=static_cast<long long>(p.y)+d.y,z=static_cast<long long>(p.z)+d.z;
   if(x<INT_MIN||x>INT_MAX||y<INT_MIN||y>INT_MAX||z<INT_MIN||z>INT_MAX)continue;
   const auto c=splitBlockPosition({int(x),int(y),int(z)}).chunk;cellChunks.erase({c.x,c.y,c.z});
  }
 }
 void invalidateAll(){solvedSection.reset();skylight.clear();invalidateWorker(true);roofs.clear();cellChunks.clear();columnsDirty=true;conservativeNeeded=true;roofPublicationNeeded=true;workAnchor.reset();localAnchor.reset();}
 void release();
};
