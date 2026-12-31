// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include <cassert>
#include "persistence/SavePublish.hpp"
#include <fstream>
#include <chrono>
namespace {
int run(){
namespace fs=std::filesystem;
    const auto root=fs::temp_directory_path()/("voxel-generations-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directory(root));
    const auto file=root/"world.vlw";
    WorldSave v1,v2,check;
    v2.session.emplace().health=43;
    assert(writeWorldSave(file,v1));
    for(auto fault:{false,true}){
        const auto fullDisk=+[](const fs::path&,std::span<const unsigned char>){return false;};
        const auto torn=+[](const fs::path& p,std::span<const unsigned char> bytes){
            std::ofstream out(p,std::ios::binary);
            out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size()/2);
            return true;
        };
        assert(!save_detail::publish(file,&v1,v2,fault?torn:fullDisk));
        assert(readWorldSave(file,check)&&!check.session);
    }
    assert(replaceWorldSave(file,v1,v2));
    assert(readWorldSave(root/"world.vlw.bak",check)&&!check.session);
    assert(!replaceWorldSave(file,v1,v2));
    auto v3=v2;
    v3.session->health=44;
    assert(replaceWorldSave(file,v2,v3));
    assert(readWorldSave(root/"world.vlw.bak.1",check)&&check.session==v2.session);
    assert(readWorldSave(file,check)&&check.session==v3.session);
    {std::ofstream out(file,std::ios::binary);out<<"VLWSx";}
    assert(!replaceWorldSave(file,v3,v2)&&fs::file_size(file)==5);
    for(auto name:{"world.vlw","world.vlw.bak","world.vlw.bak.1"})assert(fs::remove(root/name));
    assert(fs::remove(root));
    return 0;
}
const bool registered=test_harness::add("recovery_generations",run);
}
