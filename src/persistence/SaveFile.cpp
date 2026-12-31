// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Save.hpp"
#include <fstream>
#include <chrono>
bool writeWorldSave(const std::filesystem::path& path,const WorldSave& save) {
    const auto bytes=encodeWorldSave(save);
    if(bytes.empty() || path.empty())return false;
    std::error_code ec;
    auto parent=path.parent_path();if(parent.empty())parent=".";
    if(!std::filesystem::is_directory(parent,ec))return false;
    auto temporary=parent/("voxel-save-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if(!std::filesystem::create_directory(temporary,ec))return false;
    const auto file=temporary/"payload";
    {std::ofstream out(file,std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());out.close();
     if(!out){std::filesystem::remove(file,ec);std::filesystem::remove(temporary,ec);return false;}}
    // An exclusive link publishes the complete file and refuses an existing destination.
    std::filesystem::create_hard_link(file,path,ec);
    const bool success=!ec;
    std::filesystem::remove(file,ec);std::filesystem::remove(temporary,ec);return success;
}
bool readWorldSave(const std::filesystem::path& path,WorldSave& output) {
    std::error_code ec;const auto size=std::filesystem::file_size(path,ec);
    if(ec || size>28+SaveEditLimit*13+SessionBytes)return false;
    std::ifstream in(path,std::ios::binary);
    std::vector<unsigned char> bytes(static_cast<std::size_t>(size));
    in.read(reinterpret_cast<char*>(bytes.data()),bytes.size());
    if(!in || in.peek()!=std::char_traits<char>::eof())return false;
    return decodeWorldSave(bytes,output);
}
