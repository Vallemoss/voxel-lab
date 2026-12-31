// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "Shortcuts.hpp"
#include "Material.hpp"
#include <cmath>

namespace survival {
struct Session {
    Inventory inventory;
    Shortcuts shortcuts;
    std::array<double,3> feet{};
    double phase=.45;
    float yaw=0, pitch=0;
    unsigned health=100, stamina=100, mana=100;
    bool invertY=false, toggleSprint=false, tapMining=false;
    Tool manualTool=Tool::Hand;
    bool hasMiningPreferences()const{return tapMining||manualTool!=Tool::Hand;}
    bool operator==(const Session&)const=default;

    bool valid()const{
        for(double coord:feet)if(!std::isfinite(coord)||std::abs(coord)>100000000)return false;
        return std::abs(feet[1])<=1024 && std::abs(yaw)<=180 && std::abs(pitch)<=89 &&
            phase>=0 && phase<1 && health<=100 && stamina<=100 && mana<=100 &&
            inventory.valid()&&shortcuts.valid()&&unsigned(manualTool)<=unsigned(Tool::Axe);
    }
};
}
