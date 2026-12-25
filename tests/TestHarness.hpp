// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include <vector>
#include <string>
#include <utility>
namespace test_harness {
using Case=std::pair<std::string,int(*)()>;
inline std::vector<Case>& cases(){static std::vector<Case> value;return value;}
inline bool add(const char* name,int(*run)()){cases().emplace_back(name,run);return true;}
}
