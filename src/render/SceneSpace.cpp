// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "SceneSpace.hpp"
#include "world/World.hpp"

namespace {
std::array<double, 3> worldOffset() {
    return {TestSceneOrigin.x + (TestSceneWidth - 1) * 0.5,
        static_cast<double>(TestSceneOrigin.y), TestSceneOrigin.z + (TestSceneDepth - 1) * 0.5};
}
} // namespace

std::array<double, 3> renderToWorldPoint(const std::array<double, 3>& point) {
    const auto offset = worldOffset();
    return {point[0] + offset[0], point[1] + offset[1], point[2] + offset[2]};
}

std::array<double, 3> worldToRenderPoint(const std::array<double, 3>& point) {
    const auto offset = worldOffset();
    return {point[0] - offset[0], point[1] - offset[1], point[2] - offset[2]};
}