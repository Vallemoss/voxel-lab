// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include <imgui.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <set>
#include "Preview.hpp"
namespace studio {
// Drive the real bed control in a hidden window. No system input or user files.
struct DragCheck {
    bool enabled = false;
    ImVec2 min{}, max{};
    int step = 0, drafts = 0;
    double begin = 0, released = 0, first = 0;
    std::set<int> footprints;
    void target() {
        if (!enabled)
            return;
        min = ImGui::GetItemRectMin();
        max = ImGui::GetItemRectMax();
    }
    void feed(bool ready) {
        if (!enabled || !ready || step > 60)
            return;
        auto &io = ImGui::GetIO();
        auto now = glfwGetTime();
        if (step == 0)
            begin = now;
        if (step < 60) {
            io.AddMousePosEvent(min.x + (max.x - min.x) * (.035f + .014f * step), (min.y + max.y) * .5f);
            if (!step)
                io.AddMouseButtonEvent(0, true);
        } else {
            io.AddMouseButtonEvent(0, false);
            released = now;
        }
        ++step;
    }
    void received(const Preview &p) {
        if (!enabled || step > 60 || p.step == 1)
            return;
        if (!drafts)
            first = glfwGetTime() - begin;
        ++drafts;
        footprints.insert(p.wet);
    }
    bool done(const Snapshot &p, const Recipe &current) const {
        return step > 60 && p && p->step == 1 && p->recipe == current;
    }
    int report(const Recipe &r) const {
        std::cout << "frames,drafts,footprints,first_ms,drag_ms,settle_ms,depth\n"
                  << 60 << ',' << drafts << ',' << footprints.size() << ',' << first * 1000 << ','
                  << (released - begin) * 1000 << ',' << (glfwGetTime() - released) * 1000 << ',' << r.depth
                  << '\n';
        return footprints.size() >= 2 && r.depth > 12 ? 0 : 10;
    }
};
} // namespace studio
