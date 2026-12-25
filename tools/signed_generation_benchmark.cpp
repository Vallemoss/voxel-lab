// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "terrain/TerrainChunk.hpp"
#include <chrono>
#include <cstdint>
#include <iostream>
int main(){auto s=terrainPreset(TerrainProfile::Reaches,1337);std::cout<<"round,generation_ms,checksum\n";
 for(int round=-1;round<9;++round){std::uint64_t sum=1469598103934665603ull;auto start=std::chrono::steady_clock::now();
 for(int y:{-4,-3,0,1})for(int z=-2;z<2;++z)for(int x=-2;x<2;++x){Chunk c;if(sampleTerrainChunk(s,{x,y,z},c)!=TerrainChunkStatus::Ready)return 1;for(auto b:c.blocks){sum^=static_cast<unsigned>(b);sum*=1099511628211ull;}}
 auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();if(round>=0)std::cout<<round<<','<<ms<<','<<sum<<'\n';}}
