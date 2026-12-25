// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_STATS_PANEL_HPP
#define VOXEL_LAB_STATS_PANEL_HPP

#include "Performance.hpp"
#include "DebugView.hpp"
#include <array>
#include <cstdint>

struct StatsPanel {
    static constexpr int width = 164, height = 71;
    using Pixel = std::array<std::uint8_t, 4>;
    // Top row first. OpenGL flips the source rectangle during the blit.
    std::array<Pixel, width * height> pixels{};
};

struct PanelArea {
    int x, y, scale;
};

PanelArea statsPanelArea(int width, int height, bool large = false);
StatsPanel makeStatsPanel(const FrameStatistics& stats, const std::array<double, 3>& feet,const DebugView* debug=nullptr);

#endif
