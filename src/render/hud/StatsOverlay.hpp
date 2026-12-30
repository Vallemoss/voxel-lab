// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_STATS_OVERLAY_HPP
#define VOXEL_LAB_STATS_OVERLAY_HPP

#include "diagnostics/StatsPanel.hpp"
#include <glad/gl.h>

// Only the interactive application owns this optional pass. Destroy before context teardown.
class StatsOverlay {
    GLuint texture = 0, buffer = 0;
public:
    StatsOverlay() = default;
    StatsOverlay(const StatsOverlay&) = delete;
    StatsOverlay& operator=(const StatsOverlay&) = delete;
    bool refresh(const StatsPanel& panel);
    void draw(int width, int height, bool large = false) const;
    void release();
};
#endif
