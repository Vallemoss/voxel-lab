// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "Recipe.hpp"
#include <algorithm>
namespace studio {
bool valid(const Recipe &r) {
    return !r.name.empty() && r.name.size() <= 96 && r.name.find_first_not_of(' ') != std::string::npos &&
           std::none_of(r.name.begin(), r.name.end(), [](unsigned char c) { return c < 32 || c == 127; }) &&
           r.x >= -1000000 && r.x <= 1000000 && r.z >= -1000000 && r.z <= 1000000;
}
} // namespace studio
