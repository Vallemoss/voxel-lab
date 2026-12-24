// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_SCENE_SPACE_HPP
#define VOXEL_LAB_SCENE_SPACE_HPP

#include <array>

// Shared inverse translations; keep picking aligned with the renderer's fixture framing
std::array<double, 3> renderToWorldPoint(const std::array<double, 3>& point);
std::array<double, 3> worldToRenderPoint(const std::array<double, 3>& point);

#endif