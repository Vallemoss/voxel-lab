// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "World.hpp"
// Unknown support is retained until the owning region is available.
std::size_t removeUnsupportedTorches(World&,GridPosition changedCell);
