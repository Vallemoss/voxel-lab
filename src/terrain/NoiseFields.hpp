// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include <cstdint>
// Deterministic Q16 gradient fields. Public block coordinates remain signed integers.
inline constexpr int NoiseOne=65536;
int gradientNoise2D(std::uint32_t seed,int x,int z,int spacing);
int gradientNoise3D(std::uint32_t seed,int x,int y,int z,int spacing);
int fractalNoise2D(std::uint32_t seed,int x,int z,int spacing,int octaves=4);
