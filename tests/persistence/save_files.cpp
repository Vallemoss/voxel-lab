// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "persistence/Save.hpp"
#include <cassert>
#include <chrono>
#include <limits>
namespace voxel_tests::exclusive_files {
int run(){
auto root=std::filesystem::temp_directory_path()/("voxel-io-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
assert(std::filesystem::create_directory(root));WorldSave s,out;
s.edits={{{-1,2,3},BlockType::Stone}};
assert(writeWorldSave(root/"save.vlw",s));assert(!writeWorldSave(root/"save.vlw",WorldSave{}));
assert(readWorldSave(root/"save.vlw",out));assert(encodeWorldSave(out)==encodeWorldSave(s));
assert(!readWorldSave(root/"missing.vlw",out));assert(!writeWorldSave(root/"absent"/"save",s));
assert(std::filesystem::remove(root/"save.vlw"));assert(std::filesystem::remove(root));
return 0;
}
const bool registered=test_harness::add("exclusive_files",run);
}
