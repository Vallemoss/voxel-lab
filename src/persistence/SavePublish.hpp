// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "Save.hpp"

namespace save_detail {
using Writer=bool(*)(const std::filesystem::path&, std::span<const unsigned char>);
bool publish(const std::filesystem::path&,const WorldSave*,const WorldSave&,Writer);
}
