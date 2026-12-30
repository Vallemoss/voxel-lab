// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "render/geometry/Mesh.hpp"
#include "render/geometry/PackedVertex.hpp"
#include <limits>
#include "world/World.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
namespace voxel_tests::mesh {
#ifdef NDEBUG
#error "Mesh tests require active assertions"
#endif

namespace {

void place(World& world, GridPosition p, BlockType type) {
    assert(ensureRegion(world, splitChunkPosition(splitBlockPosition(p).chunk).region));
    assert(setBlock(world, p.x, p.y, p.z, type));
}

std::array<float, 3> triangleNormal(const MeshVertex& a, const MeshVertex& b, const MeshVertex& c) {
    const float ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z;
    const float vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
    return {uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
}

void validate(const ChunkMeshData& mesh) {
    assert(mesh.status == SurfaceStatus::Ready);
    assert(mesh.vertices.size() % 4 == 0 && mesh.indices.size() == mesh.vertices.size() / 4 * 6);
    const std::array<std::uint32_t, 6> offsets = {0, 1, 2, 2, 3, 0};
    const std::array<std::array<float, 2>, 4> uv = {{{0,0},{1,0},{1,1},{0,1}}};
    Bounds3 expected;
    for (const auto& vertex : mesh.vertices)
        assert(includePoint(expected, {vertex.x, vertex.y, vertex.z}));
    assert(expected.present == mesh.localBounds.present);
    assert(expected.min == mesh.localBounds.min && expected.max == mesh.localBounds.max);
    std::size_t next = 0;
    for (const IndexRange& range : mesh.materials) {
        assert(range.firstIndex == next && range.indexCount % 6 == 0);
        next += range.indexCount;
    }
    assert(next == mesh.indices.size());
    for (std::size_t q = 0; q < mesh.vertices.size() / 4; ++q) {
        for (std::size_t i = 0; i < offsets.size(); ++i) {
            assert(mesh.indices[q * 6 + i] == q * 4 + offsets[i]);
            assert(mesh.indices[q * 6 + i] < mesh.vertices.size());
        }
        for (std::size_t c = 0; c < 4; ++c) {
            const MeshVertex& v = mesh.vertices[q * 4 + c];
            assert(v.u == uv[c][0] && v.v == uv[c][1]);
            assert(v.x >= -0.5f && v.x <= ChunkSize - 0.5f);
            assert(v.y >= -0.5f && v.y <= ChunkSize - 0.5f);
            assert(v.z >= -0.5f && v.z <= ChunkSize - 0.5f);
        }
        const auto normal = triangleNormal(mesh.vertices[q * 4], mesh.vertices[q * 4 + 1], mesh.vertices[q * 4 + 2]);
        const auto other = triangleNormal(mesh.vertices[q * 4 + 2], mesh.vertices[q * 4 + 3], mesh.vertices[q * 4]);
        assert(normal == other);
        assert(std::abs(normal[0]) + std::abs(normal[1]) + std::abs(normal[2]) == 1.0f);
    }
}

void testEmptyAndMaterials() {
    World world;
    assert(buildChunkMesh(world, {0,0,0}).status == SurfaceStatus::RegionMissing);
    assert(ensureRegion(world, {0,0,0}));
    const auto empty = buildChunkMesh(world, {0,0,0});
    validate(empty); assert(empty.vertices.empty() && empty.representedBlocks == 0);
    place(world, {1,1,1}, BlockType::Grass);
    const auto grass = buildChunkMesh(world, {0,0,0});
    validate(grass);
    assert(grass.vertices.size() == 24 && grass.indices.size() == 36);
    assert(grass.representedBlocks == 1 && grass.opaqueBlocks == 1);
    assert(grass.materials[GrassSideMaterial].indexCount == 24);
    assert(grass.materials[GrassTopMaterial].indexCount == 6);
    assert(grass.materials[DirtMaterial].indexCount == 6);
    std::array<int,6> directions{};
    for (std::size_t q = 0; q < 6; ++q) {
        const auto n = triangleNormal(grass.vertices[q*4], grass.vertices[q*4+1], grass.vertices[q*4+2]);
        const auto& v = grass.vertices[q*4];
        const float facing = (v.x-1)*n[0]+(v.y-1)*n[1]+(v.z-1)*n[2];
        assert(facing == 0.5f);
        const int axis = n[0] != 0 ? 0 : (n[1] != 0 ? 1 : 2);
        ++directions[axis * 2 + (n[axis] < 0 ? 1 : 0)];
        const std::size_t material = n[1] > 0 ? GrassTopMaterial : (n[1] < 0 ? DirtMaterial : GrassSideMaterial);
        const auto& range = grass.materials[material];
        assert(q*6 >= range.firstIndex && q*6 < range.firstIndex+range.indexCount);
    }
    for (int count : directions) assert(count == 1);
    place(world, {1,1,1}, BlockType::Dirt);
    const auto dirt = buildChunkMesh(world, {0,0,0});
    validate(dirt);assert(dirt.indices.size()==36 && dirt.materials[DirtMaterial].indexCount==36);
    assert(dirt.materials[0].indexCount==0 && dirt.materials[1].indexCount==0);
}

void testLocalCoordinatesAndSeam() {
    World world;
    place(world, {-1,1,1}, BlockType::Grass);
    const auto negative = buildChunkMesh(world, {-1,0,0});
    validate(negative);
    for (const auto& v : negative.vertices) assert(v.x >= ChunkSize-1.5f && v.x <= ChunkSize-0.5f);
    place(world, {0,1,1}, BlockType::Dirt);
    const auto left = buildChunkMesh(world, {-1,0,0});
    const auto right = buildChunkMesh(world, {0,0,0});
    validate(left);validate(right);
    assert(left.indices.size()==30 && right.indices.size()==30);
    for (std::size_t q=0;q<left.vertices.size()/4;++q) assert(triangleNormal(left.vertices[q*4],left.vertices[q*4+1],left.vertices[q*4+2])[0]!=1);
    for (std::size_t q=0;q<right.vertices.size()/4;++q) assert(triangleNormal(right.vertices[q*4],right.vertices[q*4+1],right.vertices[q*4+2])[0]!=-1);
}

void testRepresentedBlocks() {
    World world;assert(ensureRegion(world,{0,0,0}));
    for(int y=0;y<ChunkSize;++y) for(int z=0;z<ChunkSize;++z) for(int x=0;x<ChunkSize;++x) assert(setBlock(world,x,y,z,BlockType::Dirt));
    const auto mesh=buildChunkMesh(world,{0,0,0});validate(mesh);
    assert(mesh.opaqueBlocks==ChunkCellCount);
    const std::size_t inner=static_cast<std::size_t>(ChunkSize-2)*(ChunkSize-2)*(ChunkSize-2);
    assert(mesh.representedBlocks==ChunkCellCount-inner);
    assert(mesh.indices.size()==6*static_cast<std::size_t>(ChunkSize)*ChunkSize*6);
}

void testCheckerboardIndices() {
    World world;
    assert(ensureRegion(world, {}));
    for (int y = 0; y < ChunkSize; ++y)
        for (int z = 0; z < ChunkSize; ++z)
            for (int x = 0; x < ChunkSize; ++x)
                if ((x+y+z)%2) assert(setBlock(world,x,y,z,BlockType::Dirt));
    const auto mesh = buildChunkMesh(world, {});
    validate(mesh);
    assert(mesh.vertices.size() == (ChunkCellCount/2)*24);
    assert(mesh.indices.size() == (ChunkCellCount/2)*36);
    assert(mesh.materials[DirtMaterial].indexCount == mesh.indices.size());
}

void testFixture() {
    World world;assert(initializeTestWorld(world));
    const std::array<GridPosition,4> chunks={{{-1,0,-1},{0,0,-1},{-1,0,0},{0,0,0}}};
    std::size_t vertices=0,indices=0,draws=0,blocks=0,missing=0;
    std::array<std::size_t,3> materialIndices{};
    for(const auto& chunk:chunks) {
        const auto mesh=buildChunkMesh(world,chunk);validate(mesh);
        vertices+=mesh.vertices.size();indices+=mesh.indices.size();blocks+=mesh.representedBlocks;missing+=mesh.missingNeighborFaces;
        for(std::size_t m=0;m<BlockMaterialCount;++m) {
            if(mesh.materials[m].indexCount!=0) ++draws;
            materialIndices[m]+=mesh.materials[m].indexCount;
        }
    }
    assert(vertices==312 && indices==468 && draws==12 && blocks==27 && missing==0);
    assert((materialIndices==std::array<std::size_t,3>{144,150,174}));
    std::cout<<"Mesh fixture: 312 vertices; 468 indices; 12 batches; 27 represented blocks"<<'\n';
}

} // namespace

int run() {
    PackedVertex packed{};
    for (int i = 0; i <= ChunkSize; ++i) for (int bits = 0; bits < 4; ++bits) {
        assert(packVertex({i - 0.5f, -0.5f, ChunkSize - 0.5f, float(bits & 1), float(bits >> 1)}, packed));
        assert(packedX(packed) == unsigned(i) && packedY(packed) == 0 && packedZ(packed) == ChunkSize && packedUV(packed) == unsigned(bits));
    }
    assert(!packVertex({0, -0.5f, -0.5f, 0, 0}, packed));
    assert(!packVertex({-0.5f, -0.5f, -0.5f, 0.5f, 0}, packed));
    assert(!packVertex({std::numeric_limits<float>::quiet_NaN(), -0.5f, -0.5f, 0, 1}, packed));
    testEmptyAndMaterials();testLocalCoordinatesAndSeam();testRepresentedBlocks();testCheckerboardIndices();testFixture();
    std::cout<<"Mesh tests passed; local geometry, UVs, outward winding, indices and materials"<<'\n';
return 0;
}
const bool registered=test_harness::add("mesh",run);
}
