// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/geometry/Bounds.hpp"
#include "render/geometry/Mesh.hpp"
#include "player/PlayerTestScene.hpp"
#include "render/SceneSpace.hpp"
#include "player/Collision.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
namespace voxel_tests::bounds {
#ifdef NDEBUG
#error "Bounds tests require active assertions"
#endif

namespace {
bool same(const Bounds3& a,const Bounds3& b) {return a.present==b.present&&a.min==b.min&&a.max==b.max;}
void regionFor(World& world,int x,int y,int z) {
    assert(ensureRegion(world,splitChunkPosition(splitBlockPosition({x,y,z}).chunk).region));
}
void block(World& world,int x,int y,int z) {
    regionFor(world,x,y,z);assert(setBlock(world,x,y,z,BlockType::Dirt));
}
void validateMesh(const ChunkMeshData& mesh) {
    if(mesh.vertices.empty()){assert(!mesh.localBounds.present);return;}
    assert(validBounds(mesh.localBounds));
    BoundsPoint lo{mesh.vertices[0].x,mesh.vertices[0].y,mesh.vertices[0].z},hi=lo;
    for(const auto& v:mesh.vertices) {
        const BoundsPoint p{v.x,v.y,v.z};assert(containsPoint(mesh.localBounds,p));
        for(int axis=0;axis<3;++axis){lo[axis]=std::min(lo[axis],p[axis]);hi[axis]=std::max(hi[axis],p[axis]);}
    }
    assert(mesh.localBounds.min==lo&&mesh.localBounds.max==hi);
}
void numericContracts() {
    Bounds3 bounds;assert(!validBounds(bounds)&&!containsPoint(bounds,{0,0,0}));
    assert(includePoint(bounds,{0,0,0})&&validBounds(bounds));
    assert(bounds.min==bounds.max&&containsPoint(bounds,{0,0,0}));
    assert(includePoint(bounds,{-2,1,3})&&includePoint(bounds,{4,1,-5}));
    assert((bounds.min==BoundsPoint{-2,0,-5})&&(bounds.max==BoundsPoint{4,1,3}));
    assert(containsPoint(bounds,bounds.min)&&containsPoint(bounds,bounds.max));
    assert(!containsPoint(bounds,{std::nextafter(4.0,5.0),0,0}));
    const auto saved=bounds;
    assert(!includePoint(bounds,{0,std::numeric_limits<double>::quiet_NaN(),0})&&same(bounds,saved));
    assert(!includePoint(bounds,{0,0,std::numeric_limits<double>::infinity()})&&same(bounds,saved));
    Bounds3 translated;assert(translateBounds(bounds,{-16,8,32},translated));
    assert((translated.min==BoundsPoint{-18,8,27})&&(translated.max==BoundsPoint{-12,9,35}));
    const auto previous=translated;
    assert(!translateBounds({}, {},translated)&&same(translated,previous));
    const double huge=std::numeric_limits<double>::max();Bounds3 extreme{{huge,0,0},{huge,0,0},true};
    assert(!translateBounds(extreme,{huge,0,0},translated)&&same(translated,previous));
    Bounds3 inverted{{1,0,0},{0,0,0},true};assert(!validBounds(inverted));
    assert(!includePoint(inverted,{2,2,2}));
}
void localAndTranslatedGeometry() {
    World world;assert(ensureRegion(world,{-1,0,-1}));
    auto empty=buildChunkMesh(world,{-1,0,-1});assert(empty.status==SurfaceStatus::Ready&&!empty.localBounds.present);
    assert(setBlock(world,-1,8,-1,BlockType::Grass));
    const auto mesh=buildChunkMesh(world,{-1,0,-1});validateMesh(mesh);
    assert((mesh.localBounds.min==BoundsPoint{14.5,7.5,14.5})&&(mesh.localBounds.max==BoundsPoint{15.5,8.5,15.5}));
    Bounds3 global,rendered;assert(translateBounds(mesh.localBounds,{-16,0,-16},global));
    assert((global.min==BoundsPoint{-1.5,7.5,-1.5}));
    assert(translateBounds(mesh.localBounds,worldToRenderPoint({-16,0,-16}),rendered));
    assert((rendered.min==BoundsPoint{-1.5,-0.5,-1.5})&&(rendered.max==BoundsPoint{-0.5,0.5,-0.5}));
    assert(setBlock(world,-2,11,-1,BlockType::Dirt));
    const auto changed=buildChunkMesh(world,{-1,0,-1});validateMesh(changed);
    assert(changed.localBounds.max[1]==11.5&&mesh.localBounds.max[1]==8.5);
    assert(setBlock(world,-2,11,-1,BlockType::Air));
    assert(same(buildChunkMesh(world,{-1,0,-1}).localBounds,mesh.localBounds));
}
void flatSurfaceAndArena() {
    World world;
    // A full target chunk with five adjacent face layers leaves only the top surface exposed
    for(int y=0;y<ChunkSize;++y)for(int z=0;z<ChunkSize;++z)for(int x=0;x<ChunkSize;++x)block(world,x,y,z);
    for(int a=0;a<ChunkSize;++a)for(int b=0;b<ChunkSize;++b) {
        block(world,-1,a,b);block(world,ChunkSize,a,b);
        block(world,a,-1,b);block(world,a,b,-1);block(world,a,b,ChunkSize);
    }
    const auto top=buildChunkMesh(world,{0,0,0});validateMesh(top);
    assert(top.indices.size()==6*static_cast<std::size_t>(ChunkSize)*ChunkSize);
    assert(top.localBounds.min[1]==15.5&&top.localBounds.max[1]==15.5);
    assert(validBounds(top.localBounds)&&!validAabb({top.localBounds.min,top.localBounds.max}));
    assert(initializePlayerTestWorld(world));
    std::size_t indices=0;
    for(int z:{-1,0})for(int x:{-1,0}) {
        const auto mesh=buildChunkMesh(world,{x,0,z});validateMesh(mesh);indices+=mesh.indices.size();
        assert(mesh.localBounds.min[1]==7.5);
        assert(mesh.localBounds.max[1]==(x==0&&z==-1?9.5:11.5));
    }
    assert(indices==13620);
}
} // namespace

int run() {
    numericContracts();localAndTranslatedGeometry();flatSurfaceAndArena();
    std::cout<<"Bounds tests passed; empty/flat geometry, finite inputs, translations, signed chunks and tight mesh bounds"<<'\n';
return 0;
}
const bool registered=test_harness::add("bounds",run);
}
