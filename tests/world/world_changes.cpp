// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "world/World.hpp"
#include "render/geometry/Mesh.hpp"
#include <cassert>
#include <iostream>
#include <limits>
#include <map>
namespace voxel_tests::world_changes {
#ifdef NDEBUG
#error "World change tests require active assertions"
#endif

namespace {

bool contains(const WorldChanges& changes, GridPosition chunk) {
    return changes.chunks.contains({chunk.x, chunk.y, chunk.z});
}

void testBlockFootprint() {
    WorldChanges changes;
    markBlockChanged(changes, {1,1,1});
    assert(changes.chunks.size()==1 && contains(changes,{0,0,0}));
    for (int axis=0;axis<3;++axis) {
        for (int sign : {-1,1}) {
            changes.chunks.clear();
            GridPosition block={1,1,1},neighbor={0,0,0};
            int* coordinate=axis==0?&block.x:(axis==1?&block.y:&block.z);
            int* direction=axis==0?&neighbor.x:(axis==1?&neighbor.y:&neighbor.z);
            *coordinate=sign<0?0:ChunkSize-1;*direction=sign;
            markBlockChanged(changes,block);
            assert(changes.chunks.size()==2 && contains(changes,{0,0,0}) && contains(changes,neighbor));
        }
    }
    changes.chunks.clear();markBlockChanged(changes,{0,0,0});
    assert(changes.chunks.size()==4);
    assert(contains(changes,{0,0,0}) && contains(changes,{-1,0,0}));
    assert(contains(changes,{0,-1,0}) && contains(changes,{0,0,-1}));
    assert(!contains(changes,{-1,-1,0}) && !contains(changes,{-1,-1,-1}));
    changes.chunks.clear();markBlockChanged(changes,{-1,1,1});
    assert(changes.chunks.size()==2 && contains(changes,{-1,0,0}) && contains(changes,{0,0,0}));
    changes.chunks.clear();markBlockChanged(changes,{RegionWidth*ChunkSize-1,1,1});
    assert(contains(changes,{RegionWidth-1,0,0}) && contains(changes,{RegionWidth,0,0}));
    changes.chunks.clear();
    for (int i=0;i<100;++i) markBlockChanged(changes,{1,1,1});
    assert(changes.chunks.size()==1);
}

void testRegionFootprintAndLimits() {
    World world;
    assert(ensureRegion(world,{0,0,0}));
    const std::size_t expected=RegionChunkCount+2*(RegionWidth*RegionHeight+RegionWidth*RegionDepth+RegionHeight*RegionDepth);
    assert(world.changes.chunks.size()==expected);
    assert(contains(world.changes,{-1,0,0}) && contains(world.changes,{RegionWidth,0,0}));
    assert(contains(world.changes,{0,-1,0}) && contains(world.changes,{0,RegionHeight,0}));
    assert(contains(world.changes,{0,0,-1}) && contains(world.changes,{0,0,RegionDepth}));
    assert(!contains(world.changes,{-1,-1,0}) && !contains(world.changes,{RegionWidth,RegionHeight,RegionDepth}));
    for(int y=0;y<RegionHeight;++y) for(int z=0;z<RegionDepth;++z) for(int x=0;x<RegionWidth;++x)
        assert(contains(world.changes,{x,y,z}));
    world.changes.chunks.clear();
    assert(ensureRegion(world,{0,0,0}));
    assert(!removeRegion(world,{1,0,0}));
    assert(!setBlock(world,-1,1,1,BlockType::Dirt));
    assert(setBlock(world,1,1,1,BlockType::Air));
    queryBlock(world,1,1,1);getBlock(world,-1,1,1);countBlocks(world);
    assert(world.changes.chunks.empty());
    assert(setBlock(world,1,1,1,BlockType::Grass));
    assert(world.changes.chunks.size()==1);
    world.changes.chunks.clear();
    assert(setBlock(world,1,1,1,BlockType::Grass) && world.changes.chunks.empty());
    assert(setBlock(world,1,1,1,BlockType::Dirt) && world.changes.chunks.size()==1);
    for(std::size_t i=1;i<WorldRegionLimit;++i) assert(ensureRegion(world,{static_cast<int>(i),0,0}));
    world.changes.chunks.clear();
    assert(!ensureRegion(world,{static_cast<int>(WorldRegionLimit),0,0}) && world.changes.chunks.empty());
    assert(removeRegion(world,{0,0,0}) && world.changes.chunks.size()==expected);
    world.changes.chunks.clear();
    assert(!removeRegion(world,{0,0,0}) && world.changes.chunks.empty());

    WorldChanges edge;
    const int low=std::numeric_limits<int>::min(),high=std::numeric_limits<int>::max();
    markBlockChanged(edge,{high,1,1});
    assert(edge.chunks.size()==1 && contains(edge,{high/ChunkSize,0,0}));
    edge.chunks.clear();markBlockChanged(edge,{low,1,1});
    assert(edge.chunks.size()==1 && contains(edge,{low/ChunkSize,0,0}));
    edge.chunks.clear();markRegionChanged(edge,{high,high,high});
    assert(edge.chunks.empty());
}

void testNeighborAvailability() {
    World world;assert(ensureRegion(world,{-1,0,0}));
    assert(setBlock(world,-1,1,1,BlockType::Grass));
    auto mesh=buildChunkMesh(world,{-1,0,0});
    assert(mesh.indices.size()==36 && mesh.missingNeighborFaces==1);
    world.changes.chunks.clear();assert(ensureRegion(world,{0,0,0}));
    assert(contains(world.changes,{-1,0,0}));
    mesh=buildChunkMesh(world,{-1,0,0});
    assert(mesh.indices.size()==36 && mesh.missingNeighborFaces==0);
    world.changes.chunks.clear();assert(setBlock(world,0,1,1,BlockType::Dirt));
    assert(contains(world.changes,{-1,0,0}) && contains(world.changes,{0,0,0}));
    assert(buildChunkMesh(world,{-1,0,0}).indices.size()==30);
    assert(buildChunkMesh(world,{0,0,0}).indices.size()==30);
    world.changes.chunks.clear();assert(removeRegion(world,{0,0,0}));
    assert(contains(world.changes,{-1,0,0}) && contains(world.changes,{0,0,0}));
    mesh=buildChunkMesh(world,{-1,0,0});
    assert(mesh.indices.size()==36 && mesh.missingNeighborFaces==1);
    assert(buildChunkMesh(world,{0,0,0}).status==SurfaceStatus::RegionMissing);
}

using CpuCache=std::map<ChunkKey,ChunkMeshData>;

void updateCpuCache(CpuCache& cache,World& world) {
    for(const auto& key:world.changes.chunks) {
        cache.erase(key);
        auto mesh=buildChunkMesh(world,{key[0],key[1],key[2]});
        if(mesh.status==SurfaceStatus::Ready && !mesh.indices.empty()) cache.emplace(key,std::move(mesh));
    }
    world.changes.chunks.clear();
}

void assertSameMesh(const ChunkMeshData& a,const ChunkMeshData& b) {
    assert(a.vertices.size()==b.vertices.size() && a.indices==b.indices);
    assert(a.opaqueBlocks==b.opaqueBlocks && a.representedBlocks==b.representedBlocks);
    assert(a.missingNeighborFaces==b.missingNeighborFaces && a.coordinateBoundaryFaces==b.coordinateBoundaryFaces);
    for(std::size_t i=0;i<a.materials.size();++i)
        assert(a.materials[i].firstIndex==b.materials[i].firstIndex && a.materials[i].indexCount==b.materials[i].indexCount);
    for(std::size_t i=0;i<a.vertices.size();++i) {
        const auto& av=a.vertices[i];const auto& bv=b.vertices[i];
        assert(av.x==bv.x && av.y==bv.y && av.z==bv.z && av.u==bv.u && av.v==bv.v);
    }
}

// Compare an incremental cache with rebuilding every present chunk from current data
void assertFullRebuild(const CpuCache& cache,const World& world) {
    std::size_t nonempty=0;
    for(const auto& region:world.regions) {
        for(int y=0;y<RegionHeight;++y) for(int z=0;z<RegionDepth;++z) for(int x=0;x<RegionWidth;++x) {
            const ChunkKey key={region.first[0]*RegionWidth+x,region.first[1]*RegionHeight+y,region.first[2]*RegionDepth+z};
            const auto mesh=buildChunkMesh(world,{key[0],key[1],key[2]});
            if(mesh.indices.empty()) {assert(!cache.contains(key));continue;}
            ++nonempty;assert(cache.contains(key));assertSameMesh(cache.at(key),mesh);
        }
    }
    assert(cache.size()==nonempty);
}

void testRegionSeamsOnEveryAxis() {
    const int sizes[3]={RegionWidth,RegionHeight,RegionDepth};
    for(int axis=0;axis<3;++axis) for(int sign : {-1,1}) {
        GridPosition first={1,1,1},second={1,1,1};
        int* a=axis==0?&first.x:(axis==1?&first.y:&first.z);
        int* b=axis==0?&second.x:(axis==1?&second.y:&second.z);
        *b=sign*sizes[axis]*ChunkSize;*a=*b-1;
        World world;CpuCache cache;
        const auto owner=splitBlockPosition(first).chunk,neighbor=splitBlockPosition(second).chunk;
        const auto ownerRegion=splitChunkPosition(owner).region,neighborRegion=splitChunkPosition(neighbor).region;
        assert(!samePosition(ownerRegion,neighborRegion));
        assert(ensureRegion(world,ownerRegion) && ensureRegion(world,neighborRegion));
        assert(setBlock(world,first.x,first.y,first.z,BlockType::Grass));
        assert(setBlock(world,second.x,second.y,second.z,BlockType::Dirt));
        updateCpuCache(cache,world);assertFullRebuild(cache,world);
        assert(buildChunkMesh(world,owner).indices.size()==30 && buildChunkMesh(world,neighbor).indices.size()==30);
        assert(setBlock(world,second.x,second.y,second.z,BlockType::Air));
        assert(contains(world.changes,owner) && contains(world.changes,neighbor));
        updateCpuCache(cache,world);assertFullRebuild(cache,world);
        assert(buildChunkMesh(world,owner).indices.size()==36);
        assert(removeRegion(world,neighborRegion));
        assert(contains(world.changes,owner) && contains(world.changes,neighbor));
        updateCpuCache(cache,world);assertFullRebuild(cache,world);
        assert(buildChunkMesh(world,owner).missingNeighborFaces==1);
        assert(ensureRegion(world,neighborRegion));
        updateCpuCache(cache,world);assertFullRebuild(cache,world);
        assert(buildChunkMesh(world,owner).missingNeighborFaces==0);
    }
}

void testIncrementalSequences() {
    World world;CpuCache cache;assert(initializeTestWorld(world));
    updateCpuCache(cache,world);assertFullRebuild(cache,world);assert(cache.size()==4);
    assert(setBlock(world,0,TestSceneOrigin.y+2,0,BlockType::Air));
    assert(world.changes.chunks.size()==3); // Owner, -X and -Z; not a diagonal
    updateCpuCache(cache,world);assertFullRebuild(cache,world);
    assert(setBlock(world,-1,TestSceneOrigin.y,-1,BlockType::Air));
    assert(world.changes.chunks.size()==3); // Owner, +X and +Z; Y is inside the chunk
    updateCpuCache(cache,world);assertFullRebuild(cache,world);
    assert(removeRegion(world,{-1,0,-1}));
    updateCpuCache(cache,world);assertFullRebuild(cache,world);assert(cache.size()==3);
    assert(ensureRegion(world,{-1,0,-1}));
    updateCpuCache(cache,world);assertFullRebuild(cache,world);assert(cache.size()==3);
    assert(setBlock(world,-1,TestSceneOrigin.y,-1,BlockType::Dirt));
    updateCpuCache(cache,world);assertFullRebuild(cache,world);assert(cache.size()==4);
    assert(ensureRegion(world,{2,0,2}));
    assert(setBlock(world,2*RegionWidth*ChunkSize,1,2*RegionDepth*ChunkSize,BlockType::Grass));
    updateCpuCache(cache,world);assertFullRebuild(cache,world);assert(cache.size()==5);
    assert(initializeTestWorld(world));
    updateCpuCache(cache,world);assertFullRebuild(cache,world);assert(cache.size()==4);
    clearWorld(world);updateCpuCache(cache,world);assert(cache.empty() && countRegions(world)==0);
    assertFullRebuild(cache,world);
    assert(initializeTestWorld(world));world.changes.chunks.clear();
    markAllChunksChanged(world);updateCpuCache(cache,world);assertFullRebuild(cache,world);
}

} // namespace

int run() {
    testBlockFootprint();testRegionFootprintAndLimits();testNeighborAvailability();testRegionSeamsOnEveryAxis();testIncrementalSequences();
    std::cout<<"World change tests passed; deduplication, face neighbors, region transitions, resets and incremental equivalence"<<'\n';
return 0;
}
const bool registered=test_harness::add("world_changes",run);
}
