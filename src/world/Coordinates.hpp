// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_COORDINATES_HPP
#define VOXEL_LAB_COORDINATES_HPP

struct GridPosition {
    int x = 0;
    int y = 0;
    int z = 0;
};

struct ChunkAddress {
    GridPosition chunk;
    GridPosition local;
};

struct RegionAddress {
    GridPosition region;
    GridPosition localChunk;
};

bool samePosition(const GridPosition& first, const GridPosition& second);
ChunkAddress splitBlockPosition(const GridPosition& block);
RegionAddress splitChunkPosition(const GridPosition& chunk);

#endif