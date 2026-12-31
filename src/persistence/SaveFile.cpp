// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "SavePublish.hpp"
#include <fstream>
#include <chrono>

namespace {
namespace fs=std::filesystem;
bool writeBytes(const fs::path& file,std::span<const unsigned char> bytes){
    std::ofstream out(file,std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
    out.close();
    return bool(out);
}
struct Staging {
    fs::path folder, file;
    ~Staging(){
        std::error_code ec;
        fs::remove(file,ec);
        fs::remove(folder,ec);
    }
};
}

bool save_detail::publish(const fs::path& path,const WorldSave* expected,const WorldSave& next,Writer writer){
    const auto bytes=encodeWorldSave(next);
    if(bytes.empty()||path.empty())return false;
    std::error_code ec;
    auto parent=path.parent_path();
    if(parent.empty())parent=".";
    if(!fs::is_directory(parent,ec))return false;
    const auto folder=parent/("voxel-save-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if(!fs::create_directory(folder,ec))return false;
    const Staging stage{folder,folder/"payload"};
    WorldSave verified;
    if(!writer(stage.file,bytes)||!readWorldSave(stage.file,verified)||encodeWorldSave(verified)!=bytes)return false;

    if(!expected){
        fs::create_hard_link(stage.file,path,ec);
        return !ec;
    }
    if(!fs::is_regular_file(fs::symlink_status(path,ec)))return false;
    const auto previous=encodeWorldSave(*expected);
    WorldSave current;
    if(previous.empty()||!readWorldSave(path,current)||encodeWorldSave(current)!=previous)return false;
    if(bytes==previous)return true;

    // Never reuse another file's backup name. The old inode survives replacement.
    for(unsigned n=0;n<10000;++n){
        auto backup=path;
        backup+=n?".bak."+std::to_string(n):".bak";
        fs::create_hard_link(path,backup,ec);
        if(ec==std::errc::file_exists)continue;
        if(ec||!readWorldSave(backup,current)||encodeWorldSave(current)!=previous)return false;
        fs::rename(stage.file,path,ec);
        return !ec;
    }
    return false;
}

bool writeWorldSave(const fs::path& path,const WorldSave& save){
    return save_detail::publish(path,nullptr,save,writeBytes);
}
bool replaceWorldSave(const fs::path& path,const WorldSave& expected,const WorldSave& next){
    return save_detail::publish(path,&expected,next,writeBytes);
}
bool readWorldSave(const std::filesystem::path& path,WorldSave& output) {
    std::error_code ec;const auto size=std::filesystem::file_size(path,ec);
    if(ec || size>28+SaveEditLimit*13+SessionBytes+GroundBytesLimit)return false;
    std::ifstream in(path,std::ios::binary);
    std::vector<unsigned char> bytes(static_cast<std::size_t>(size));
    in.read(reinterpret_cast<char*>(bytes.data()),bytes.size());
    if(!in || in.peek()!=std::char_traits<char>::eof())return false;
    return decodeWorldSave(bytes,output);
}
