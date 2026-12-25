// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "persistence/Save.hpp"
#include <cassert>
#include <limits>
int main(){
WorldSave s; assert(validWorldSave(s));
s.edits={{{-1,0,1},BlockType::Air},{{0,0,1},BlockType::Slate}};
assert(validWorldSave(s));s.edits.push_back(s.edits.back());assert(!validWorldSave(s));
s.edits.clear();s.settings.profile=static_cast<TerrainProfile>(999);assert(!validWorldSave(s));
}
