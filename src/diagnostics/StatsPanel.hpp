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

struct StreamingDiagnostics {
 int requested=0,presented=-1,resident=-1;
 std::size_t nativeColumns=0,farPending=0,jobs=0,reused=0,cancelled=0;
 bool nativeReady=false;
};

struct PanelArea {
    int x, y, scale;
};

PanelArea statsPanelArea(int width, int height, bool large = false);
StatsPanel makeStatsPanel(const FrameStatistics& stats, const std::array<double, 3>& feet,const DebugView* debug=nullptr,const StreamingDiagnostics* streaming=nullptr);

#endif
