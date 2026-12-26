// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "LightVolume.hpp"
#include "TerrainVisual.hpp"
#include <glad/gl.h>
#include <map>
#include <climits>
#include <chrono>
struct RendererState;
// Covers all 96-cell plants, their half-cell geometry, and four-cell camera anchors.
inline constexpr int RoofSide=209;
// Main-thread owner. Caches column visibility independently from dynamic emission.
class LocalLighting {
 GLuint volumeTexture=0,previousTexture=0,roofTexture=0;
 double transitionSeconds=.15;
 std::map<std::array<int,2>,int> roofs;
 std::map<ChunkKey,Chunk> cellChunks;
 GridPosition lastMinimum{},lastRoofMinimum{};
 std::optional<GridPosition> lastHeld;
 bool ready=false,columnsDirty=false,deferRoof=false,conservativeNeeded=true,roofPublicationNeeded=true;
 std::vector<std::array<int,2>> editedRoofs;
 std::vector<std::array<int,2>> roofQueue;
 std::optional<GridPosition> workAnchor,localAnchor,requestedAnchor;std::size_t roofCursor=0,localCursor=0;double workSeconds=0;std::chrono::steady_clock::time_point workStarted;
 bool conservative(RendererState&,GridPosition anchor,bool full=true);
 int highest(const TerrainRegionSet*,const World&,int x,int z);
public:
 double lastBuildMilliseconds=0,lastRoofMilliseconds=0,lastFieldMilliseconds=0,lastUploadMilliseconds=0;
 std::size_t rebuilds=0,columnReads=0,propagationSteps=0,pendingColumns=0,workFrames=0;
 double completionSeconds=0;bool roofReady=false;
 bool updateBounded(RendererState&,const World&,const TerrainRegionSet*,std::array<double,3> eye,bool held,bool dirty,double activeSeconds=.15,std::size_t columnBudget=512,double milliseconds=1);
 bool update(RendererState&,const World&,const TerrainRegionSet*,std::array<double,3> eye,bool held,bool dirty,double activeSeconds=.15);
 void invalidate(GridPosition p){
  roofs.erase({p.x,p.z});columnsDirty=true;editedRoofs.push_back({p.x,p.z});roofPublicationNeeded=true;workAnchor.reset();localAnchor.reset();
  for(auto d:{GridPosition{},GridPosition{1,0,0},GridPosition{-1,0,0},GridPosition{0,1,0},GridPosition{0,-1,0},GridPosition{0,0,1},GridPosition{0,0,-1}}){
   const long long x=static_cast<long long>(p.x)+d.x,y=static_cast<long long>(p.y)+d.y,z=static_cast<long long>(p.z)+d.z;
   if(x<INT_MIN||x>INT_MAX||y<INT_MIN||y>INT_MAX||z<INT_MIN||z>INT_MAX)continue;
   const auto c=splitBlockPosition({int(x),int(y),int(z)}).chunk;cellChunks.erase({c.x,c.y,c.z});
  }
 }
 void invalidateAll(){roofs.clear();cellChunks.clear();columnsDirty=true;conservativeNeeded=true;roofPublicationNeeded=true;workAnchor.reset();localAnchor.reset();}
 void release();
};
