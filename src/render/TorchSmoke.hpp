// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.
#pragma once
#include "TorchGeometry.hpp"
#include <span>
inline constexpr unsigned SmokeSourceLimit=24,SmokeParticleLimit=48;
inline constexpr double SmokeDistance=24,SmokeLifetime=.86;
struct TorchSmokeParticle {
 std::array<double,3> position;float diameter,alpha;unsigned frame;double distanceSquared;
 bool operator==(const TorchSmokeParticle&)const=default;
};
struct TorchSmokeBatch {std::array<TorchSmokeParticle,SmokeParticleLimit> particles{};unsigned count=0,sources=0;};
TorchSmokeBatch gatherTorchSmoke(std::span<const TorchInstance>,std::array<double,3> eye,double activeSeconds,unsigned limit=SmokeParticleLimit,unsigned sourceLimit=SmokeSourceLimit);
