// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include <vector>
inline constexpr int AtlasColumns=4,AtlasRows=18,AtlasGutter=2,AtlasTileCount=69,AtlasActiveLayers=69;
constexpr int atlasPitch(int side){return side+2*AtlasGutter;}
constexpr int atlasWidth(int side){return AtlasColumns*atlasPitch(side);}
constexpr int atlasHeight(int side){return AtlasRows*atlasPitch(side);}
// Produces bottom-first RGBA layers for OpenGL. Failure preserves output.
bool loadAtlasLayers(const char* path,int side,std::vector<unsigned char>& output);
