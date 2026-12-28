// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "StatsPanel.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>
#include <string_view>

namespace {
using Color = StatsPanel::Pixel;
constexpr Color Background{13, 21, 32, 255}, Accent{115, 234, 198, 255};
constexpr Color Label{169, 194, 212, 255}, Value{246, 250, 253, 255};

// Original 5x7 bitmap glyphs, most significant column on the left.
using Glyph = std::array<unsigned char, 7>;
Glyph glyph(char c) {
    switch (c) {
    case '0': return {14,17,19,21,25,17,14};
    case '1': return {4,12,4,4,4,4,14};
    case '2': return {14,17,1,2,4,8,31};
    case '3': return {30,1,1,14,1,1,30};
    case '4': return {2,6,10,18,31,2,2};
    case '5': return {31,16,16,30,1,1,30};
    case '6': return {6,8,16,30,17,17,14};
    case '7': return {31,1,2,4,8,8,8};
    case '8': return {14,17,17,14,17,17,14};
    case '9': return {14,17,17,15,1,2,12};
    case 'B': return {30,17,17,30,17,17,30};
    case 'J': return {7,2,2,2,18,18,12};
    case 'A': return {14,17,17,31,17,17,17};
    case 'D': return {30,17,17,17,17,17,30};
    case 'F': return {31,16,16,30,16,16,16};
    case 'M': return {17,27,21,21,17,17,17};
    case 'P': return {30,17,17,30,16,16,16};
    case 'Q': return {14,17,17,17,21,18,13};
    case 'R': return {30,17,17,30,20,18,17};
    case 'S': return {15,16,16,14,1,1,30};
    case 'U': return {17,17,17,17,17,17,14};
    case 'W': return {17,17,17,21,21,21,10};
    case 'X': return {17,17,10,4,10,17,17};
    case 'Y': return {17,17,10,4,4,4,4};
    case 'Z': return {31,1,2,4,8,16,31};
    case 'V': return {17,17,17,17,17,10,4};
    case 'I': return {14,4,4,4,4,4,14};
    case 'T': return {31,4,4,4,4,4,4};
    case 'C': return {14,17,16,16,16,17,14};
    case 'H': return {17,17,17,31,17,17,17};
    case 'K': return {17,18,20,24,20,18,17};
    case 'N': return {17,25,21,19,17,17,17};
    case 'O': return {14,17,17,17,17,17,14};
    case 'L': return {16,16,16,16,16,16,31};
    case 'E': return {31,16,16,30,16,16,31};
    case 'G': return {14,17,16,23,17,17,15};
    case '-': return {0,0,0,14,0,0,0};
    case '.': return {0,0,0,0,0,6,6};
    default: return {};
    }
}

void text(StatsPanel& panel, int x, int y, std::string_view value, Color ink) {
    for (char c : value) {
        const auto rows = glyph(c);
        for (int j = 0; j < 7; ++j)
            for (int i = 0; i < 5; ++i)
                if (rows[j] & (16 >> i)) panel.pixels[(y+j)*panel.width+x+i] = ink;
        x += 6;
    }
}
std::string number(double value, int decimals) {
    if (!std::isfinite(value)) return "--";
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::fixed << std::setprecision(decimals) << value;
    auto result = out.str();
    if (result == "-0.0" || result == "-0") result.erase(0,1);
    return result;
}
} // namespace

PanelArea statsPanelArea(int width, int height, bool large) {
    // Keep the center clear even in small windows.
    if (width < StatsPanel::width + 12 || height < 2 * (StatsPanel::height + 12)) return {};
    const int scale = std::min({std::clamp(height / 480, 1, 3) + int(large), width / (StatsPanel::width+12),
                                height / (2*(StatsPanel::height+12))});
    return {width - scale*(StatsPanel::width+6), 6*scale, scale};
}

StatsPanel makeStatsPanel(const FrameStatistics& stats, const std::array<double, 3>& feet,const DebugView* debug,const StreamingDiagnostics* streaming) {
    StatsPanel panel;
    panel.pixels.fill(Background);
    for (int y = 0; y < panel.height; ++y)
        panel.pixels[y*panel.width] = Accent;
    const auto field = [&](int end, int y, std::string value, int limit, Color color) {
        if (value.size() > static_cast<std::size_t>(limit)) value = "--";
        text(panel, end - 6*static_cast<int>(value.size()), y, value, color);
    };
    text(panel, 7, 5, "FPS", Accent);
    field(79, 5, stats.sampleCount ? number(framesPerSecond(stats), 1) : "--", 8, Accent);
    field(141, 5, stats.sampleCount ? number(averageFrameMilliseconds(stats), 2) : "--", 9, Value);
    text(panel, 146, 5, "MS", Label);
    text(panel, 7, 16, "XYZ", Label);
    for (int i = 0; i < 3; ++i) {
        auto pos = number(feet[i], 1);
        if (pos.size() > 6) pos = number(feet[i], 0);
        field(74 + i*42, 16, pos, 6, Value);
    }
    if(streaming){
        const auto& s=*streaming;
        text(panel,7,27,"REQ",Label);field(42,27,std::to_string(s.requested),2,Value);
        text(panel,50,27,"LOD",Label);field(92,27,std::to_string(s.presented),2,Value);
        text(panel,105,27,"RES",Label);field(158,27,std::to_string(s.resident),2,Value);
        text(panel,7,38,"NATIVE",Label);field(104,38,std::to_string(s.nativeColumns),6,Value);field(158,38,s.nativeReady?"READY":"WAIT",5,Value);
        text(panel,7,49,"FAR",Label);field(79,49,std::to_string(s.farPending),7,Value);text(panel,90,49,"JOBS",Label);field(158,49,std::to_string(s.jobs),4,Value);
        text(panel,7,60,"REUSE",Label);field(79,60,std::to_string(s.reused),7,Value);text(panel,90,60,"CAN",Label);field(158,60,std::to_string(s.cancelled),6,Value);
        return panel;
    }
    if(debug&&debug->valid){
        text(panel,7,27,"CHK",Label);text(panel,7,38,"REG",Label);
        for(int i=0;i<3;++i){const std::array<int,3> ch{debug->chunk.x,debug->chunk.y,debug->chunk.z},rg{debug->region.x,debug->region.y,debug->region.z};
            field(74+i*42,27,std::to_string(ch[i]),6,Value);field(74+i*42,38,std::to_string(rg[i]),6,Value);}
        text(panel,7,49,"FACE",Label);field(104,49,debug->facing,8,Value);text(panel,110,49,"P",Label);field(158,49,number(debug->pitch,1),6,Value);
        text(panel,7,60,"LOCAL",Label);field(158,60,std::to_string(debug->local.x)+" "+std::to_string(debug->local.y)+" "+std::to_string(debug->local.z),15,Value);
        return panel;
    }
    text(panel, 7, 27, "QUADS", Label);
    field(158, 27, stats.sampleCount ? std::to_string(stats.lastFrame.indicesSubmitted / 6) : "--", 15, Value);
    text(panel, 7, 38, "DRAWS", Label);
    field(158, 38, stats.sampleCount ? std::to_string(stats.lastFrame.drawCalls) : "--", 15, Value);
    if(stats.lastFrame.viewDistanceChunks){
        text(panel,7,49,"REQ",Label);field(42,49,std::to_string(stats.lastFrame.viewDistanceChunks),2,Value);
        text(panel,50,49,"CPU",Label);field(92,49,std::to_string(stats.lastFrame.horizonPreparedChunks),2,Value);
        text(panel,105,49,"LOD",Label);field(158,49,std::to_string(stats.lastFrame.horizonCoverageChunks),2,Value);
        text(panel,7,60,"RES",Label);field(79,60,std::to_string(stats.lastFrame.horizonFallbackChunks),6,Value);
        text(panel,90,60,"WAIT",Label);field(158,60,std::to_string(stats.lastFrame.horizonPending),6,Value);
    }
    return panel;
}
