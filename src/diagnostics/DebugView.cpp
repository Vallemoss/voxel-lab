// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "DebugView.hpp"
#include <cmath>
#include <limits>
#include <sstream>
DebugView inspectDebugView(const std::array<double,3>& feet,const std::array<double,3>& direction,double pitch){
 DebugView result;std::array<int,3> cell{};
 for(int i=0;i<3;++i){double n=std::floor(feet[i]+0.5);if(!std::isfinite(n)||n<std::numeric_limits<int>::min()||n>std::numeric_limits<int>::max()||!std::isfinite(direction[i]))return result;cell[i]=int(n);}
 if(!std::isfinite(pitch)||std::hypot(direction[0],direction[1],direction[2])==0)return result;
 result.block={cell[0],cell[1],cell[2]};auto block=splitBlockPosition(result.block);result.chunk=block.chunk;result.local=block.local;result.region=splitChunkPosition(block.chunk).region;
 result.facing=std::abs(direction[0])>=std::abs(direction[2])?(direction[0]>=0?"EAST":"WEST"):(direction[2]>=0?"SOUTH":"NORTH");
 if(std::hypot(direction[0],direction[2])<0.001)result.facing=direction[1]>=0?"UP":"DOWN";
 result.pitch=pitch;result.valid=true;return result;
}
std::string formatDebugView(const DebugView& view){
 if(!view.valid)return "Invalid debug view";
 std::ostringstream out;auto field=[&](const char* name,GridPosition p){out<<name<<' '<<p.x<<','<<p.y<<','<<p.z<<" | ";};
 field("Block",view.block);field("Chunk",view.chunk);field("Local",view.local);field("Region",view.region);out<<"Facing "<<view.facing<<" | pitch "<<view.pitch;return out.str();
}
std::vector<std::array<float,3>> makeChunkBorderLines(GridPosition center,int spacing){
 if(spacing!=16&&spacing!=32)return {};
 const std::array<double,3> low{(double(center.x)-1)*32-.5,double(center.y)*32-.5,(double(center.z)-1)*32-.5};
 std::vector<std::array<float,3>> lines;const int n=64/spacing+1;lines.reserve(6*n*n);
 for(int axis=0;axis<3;++axis)for(int i=0;i<n;++i)for(int j=0;j<n;++j){
  const int b=(axis+1)%3,c=(axis+2)%3;auto start=low,end=low;
  start[b]+=i*spacing;start[c]+=j*spacing;end=start;end[axis]+=64;
  lines.push_back({float(start[0]),float(start[1]-8),float(start[2])});
  lines.push_back({float(end[0]),float(end[1]-8),float(end[2])});
 }
 return lines;
}
