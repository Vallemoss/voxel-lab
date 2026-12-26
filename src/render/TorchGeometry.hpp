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
std::vector<TorchInstance> gatherWorldTorches(const World&);
std::array<float,3> torchFlameCenter(BlockType);
