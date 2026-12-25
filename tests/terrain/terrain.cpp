// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "terrain/Terrain.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <map>
#include <utility>
#include <vector>
namespace voxel_tests::terrain {
#ifdef NDEBUG
#error "Terrain tests require active assertions"
#endif

namespace {
int heightAt(const TerrainSettings& settings,int x,int z) {
    int height=-1;assert(sampleTerrainHeight(settings,x,z,height));return height;
}
void settingsAndPreservation() {
    assert(TerrainAlgorithmVersion==1 && TerrainLatticeSpacing==16 && TerrainMaximumSurfaceY==31);
    assert(validTerrainSettings({}));
    for (const auto& settings:std::vector<TerrainSettings>{{0,-1,20},{0,10,9},{0,0,32},{0,32,32}}) {
        assert(!validTerrainSettings(settings));int unchanged=123;
        assert(!sampleTerrainHeight(settings,0,0,unchanged) && unchanged==123);
        BlockType type=BlockType::Dirt;
        assert(!sampleTerrainBlock(settings,{0,0,0},type) && type==BlockType::Dirt);
    }
    for (int flat:{0,8,31}) {
        TerrainSettings settings{0xffffffffu,flat,flat};assert(validTerrainSettings(settings));
        for (int coordinate:{std::numeric_limits<int>::min(),-17,-1,0,1,16,std::numeric_limits<int>::max()})
            assert(heightAt(settings,coordinate,coordinate)==flat);
    }
}
void fixedVersionVectors() {
    struct Vector {std::uint32_t seed;int x;int z;int expected;};
    const int low=std::numeric_limits<int>::min(),high=std::numeric_limits<int>::max();
    // Frozen version-1 fixtures include lattice/chunk borders and both integer extremes.
    const Vector cases[]={{0,0,0,8},{1337,0,0,16},{1337,-1,0,16},{1337,15,16,16},
        {1337,16,16,16},{1337,-16,-16,16},{1337,-17,15,18},{42,7,-9,14},
        {0xffffffffu,low,high,17},{1337,high,low,8},{1337,low,low,12},{1337,high,high,12}};
    for (const auto& v:cases)assert(heightAt({v.seed,8,20},v.x,v.z)==v.expected);
}
void rangeAndLocalVariation() {
    for (const auto& settings:std::vector<TerrainSettings>{{1337,8,20},{42,0,31},{0xffffffffu,3,24}}) {
        for (int x=-65;x<=65;++x)for (int z=-65;z<=65;++z) {
            const int h=heightAt(settings,x,z);
            assert(h>=settings.minimumSurfaceY && h<=settings.maximumSurfaceY);
            const int dx=heightAt(settings,x+1,z)-h,dz=heightAt(settings,x,z+1)-h;
            // For this fixed lattice spacing and a maximum span of 31, adjacent
            // interpolated columns differ by at most three integer height units.
            assert(dx>=-3 && dx<=3 && dz>=-3 && dz<=3);
        }
    }
    std::size_t changed=0;
    for (int x=-24;x<=24;++x)for (int z=-24;z<=24;++z)
        if (heightAt({1337,8,20},x,z)!=heightAt({42,8,20},x,z))++changed;
    assert(changed>0); // Quantization can leave individual columns equal for different seeds.
}
void samplingOrderAndBorders() {
    using Key=std::pair<int,int>;
    const TerrainSettings settings;
    std::map<Key,int> expected,chunkOrder;
    for (int x=-32;x<32;++x)for (int z=-32;z<32;++z)expected[{x,z}]=heightAt(settings,x,z);
    std::vector<Key> chunks;
    for (int x=-2;x<2;++x)for (int z=-2;z<2;++z)chunks.emplace_back(x,z);
    std::reverse(chunks.begin(),chunks.end());
    for (const auto& [chunkX,chunkZ]:chunks)for (int localZ=15;localZ>=0;--localZ)for (int localX=15;localX>=0;--localX) {
        const int x=chunkX*16+localX,z=chunkZ*16+localZ;
        chunkOrder[{x,z}]=heightAt(settings,x,z);
    }
    assert(chunkOrder==expected);
    // Adjacent columns need not have equal heights. Ownership/order cannot alter
    // the result for the same global coordinate, including negative borders.
    for (int x:{-32,-17,-16,-1,0,15,16,31})for (int z:{-32,-17,-16,-1,0,15,16,31})
        assert((chunkOrder.at({x,z})==heightAt(settings,x,z)));
}
void blockLayers() {
    for (int x=-20;x<=20;++x)for (int z=-20;z<=20;++z) {
        const int height=heightAt({},x,z);
        for (int y=-1;y<=32;++y) {
            BlockType block=BlockType::Dirt;assert(sampleTerrainBlock({},{x,y,z},block));
            const auto expected=(y<0 || y>height)?BlockType::Air:(y==height?BlockType::Grass:BlockType::Dirt);
            assert(block==expected);
        }
    }
    BlockType block=BlockType::Dirt;
    assert(sampleTerrainBlock({},{0,std::numeric_limits<int>::min(),0},block) && block==BlockType::Air);
    assert(sampleTerrainBlock({},{0,std::numeric_limits<int>::max(),0},block) && block==BlockType::Air);
    assert(sampleTerrainBlock({7,0,0},{-1,0,-1},block) && block==BlockType::Grass);
    assert(sampleTerrainBlock({7,0,0},{-1,-1,-1},block) && block==BlockType::Air);
}
} // namespace

int run() {
    settingsAndPreservation();fixedVersionVectors();rangeAndLocalVariation();samplingOrderAndBorders();blockLayers();
    std::cout<<"Terrain sample: seed 1337; H(0,0)="<<heightAt({},0,0)<<"; H(-17,15)="<<heightAt({},-17,15)<<'\n';
    std::cout<<"Terrain tests passed; seeded heights, signed borders, fixed vectors, sampling order and block layers"<<'\n';
return 0;
}
const bool registered=test_harness::add("terrain",run);
}
