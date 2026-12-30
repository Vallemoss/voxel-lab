// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "world/Torch.hpp"
#include "world/World.hpp"
#include <vector>
struct TorchInstance {GridPosition position;BlockType type;};
struct TorchVertex {float x,y,z,u,v,nx,ny,nz;};
std::vector<TorchVertex> buildTorchBody(BlockType type);
std::vector<TorchVertex> buildTorchFlame(BlockType type,unsigned frame);
struct TorchVisualBounds {std::array<float,3> min,max;};
struct TorchHeldPose {float x,y,z,scale,rollDegrees;};
TorchVisualBounds torchVisualBounds();
TorchHeldPose torchHeldPose(int width,int height);
std::vector<TorchInstance> gatherWorldTorches(const World&);
std::array<float,3> torchFlameCenter(BlockType);
