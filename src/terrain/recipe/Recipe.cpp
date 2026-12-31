// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "Recipe.hpp"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
namespace studio {
static bool stackValid(const std::vector<Octave> &stack) {
    if (stack.size() > 8)
        return false;
    for (const auto &o : stack)
        if (o.spacing < 2 || o.spacing > 512 || o.amplitude < 0 || o.amplitude > 100 || o.id < 1 ||
            o.id > 99999 ||
            std::count_if(stack.begin(), stack.end(), [&](auto &t) { return o.id == t.id; }) != 1)
            return false;
    return true;
}
bool save(const std::filesystem::path &path, const Recipe &r) {
    if (!valid(r))
        return false;
    auto tmp = path;
    tmp += ".tmp";
    std::ofstream out(tmp, std::ios::binary);
    out << "VLS " << r.schema << ' ' << r.biomeId << ' ' << std::quoted(r.name) << '\n'
        << r.seed << ' ' << r.x << ' ' << r.z << ' ' << r.relief << ' ' << r.bend << ' ' << r.depth << ' '
        << r.threshold << ' ' << r.roof << '\n';
    for (const auto *stack : {&r.surface, &r.caves}) {
        out << stack->size() << '\n';
        for (auto &o : *stack)
            out << o.id << ' ' << o.spacing << ' ' << o.amplitude << ' ' << o.enabled << '\n';
    }
    out << r.temperature << ' ' << r.moisture << ' ' << r.continental << ' ' << r.erosion << ' ' << r.rock
        << ' ' << r.arch << ' ' << r.lake << ' ' << r.width << '\n';
    for (auto v : r.curve)
        out << v << ' ';
    out << '\n';
    for (const auto &h : r.zones)
        out << std::quoted(h.label) << ' ' << h.enabled << ' ' << h.lift << ' ' << h.soil << ' ' << h.cover
            << ' ' << h.canopy << '\n';
    if(r.schema>=4){
        out<<"ORES1\n";
        for(auto& h:r.zones){
            out<<h.ores<<'\n';
            for(auto& d:h.deposits)
                out<<d.enabled<<' '<<d.low<<' '<<d.high<<' '<<d.veins<<' '<<d.size<<' '<<d.fill<<'\n';
        }
    }
    if(r.schema>=4){
        out<<"SPRINGS1\n";
        for(auto s:r.springs.sizes)
            out<<s.weight<<' '<<s.discharge<<' '<<s.radius<<' '<<s.damp<<'\n';
    }
    if(r.schema>=4){
        auto& s=r.springs;
        out<<"GRADE1 "<<s.fallChance<<' '<<s.grade<<' '<<s.height<<' '<<s.width<<' '<<s.ledge
           <<' '<<s.plunge<<' '<<s.shape<<'\n';
        out<<"WATER1 "<<s.lakeChance<<' '<<s.groundwater<<'\n';
        out<<"AQUIFER1 "<<s.rechargePercent<<' '<<s.joints<<' '<<s.perched<<' '<<s.seeps<<'\n';
    }
    out.close();
    if (!out)
        return false;
#ifdef _WIN32
    return MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    std::error_code ec;
    std::filesystem::rename(tmp, path, ec);
    return !ec;
#endif
}
bool load(const std::filesystem::path &path, Recipe &dst) {
    std::error_code ec;
    if (std::filesystem::file_size(path, ec) > 4096 || ec)
        return false;
    std::ifstream in(path, std::ios::binary);
    Recipe r;
    std::string magic, key;
    int version;
    long long seed;
    if (!(in >> magic >> version >> key >> std::quoted(r.name) >> seed >> r.x >> r.z >> r.relief >>
          r.bend >> r.depth >> r.threshold >> r.roof) ||
        magic != "VLS" || (version < 1 || version > 4) || key != r.biomeId || seed < 0 ||
        seed > UINT32_MAX)
        return false;
    r.schema = std::max(2, version);
    r.seed = std::uint32_t(seed);
    for (auto *stack : {&r.surface, &r.caves}) {
        int n;
        if (!(in >> n) || n < 0 || n > 8)
            return false;
        stack->resize(n);
        for (auto &o : *stack)
            if (!(in >> o.id >> o.spacing >> o.amplitude >> o.enabled))
                return false;
    }
    if (version >= 2) {
        if (!(in >> r.temperature >> r.moisture >> r.continental >> r.erosion >> r.rock >> r.arch >>
              r.lake >> r.width))
            return false;
        for (auto &v : r.curve)
            if (!(in >> v))
                return false;
        for (auto &h : r.zones)
            if (!(in >> std::quoted(h.label) >> h.enabled >> h.lift >> h.soil >> h.cover >> h.canopy))
                return false;
    }
    if(version>=4 && !(in>>std::ws).eof()){
        std::string tag;
        if(!(in>>tag)||tag!="ORES1")return false;
        for(auto& h:r.zones){
            if(!(in>>h.ores))return false;
            for(auto& d:h.deposits)
                if(!(in>>d.enabled>>d.low>>d.high>>d.veins>>d.size>>d.fill))return false;
        }
    }
    if(version>=4 && !(in>>std::ws).eof()){
        std::string tag;
        if(!(in>>tag)||tag!="SPRINGS1")return false;
        for(auto& s:r.springs.sizes)
            if(!(in>>s.weight>>s.discharge>>s.radius>>s.damp))return false;
    }
    if(version>=4 && !(in>>std::ws).eof()){
        std::string tag;
        auto& s=r.springs;
        if(!(in>>tag>>s.fallChance>>s.grade>>s.height>>s.width>>s.ledge>>s.plunge>>s.shape)||tag!="GRADE1")
            return false;
    }
    if(version>=4 && !(in>>std::ws).eof()){
        std::string tag;
        if(!(in>>tag>>r.springs.lakeChance>>r.springs.groundwater)||tag!="WATER1")return false;
    }
    if(version>=4 && !(in>>std::ws).eof()){
        std::string tag;
        auto& s=r.springs;
        if(!(in>>tag>>s.rechargePercent>>s.joints>>s.perched>>s.seeps)||tag!="AQUIFER1")return false;
    }
    if (!(in >> std::ws).eof() || !valid(r))
        return false;
    dst = std::move(r);
    return true;
}

static bool labelValid(const std::string &s) {
    if (s.empty() || s.size() > 96 || s.find_first_not_of(' ') == std::string::npos)
        return false;
#ifdef _WIN32
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), int(s.size()), nullptr, 0))
        return false;
#endif
    return std::none_of(s.begin(), s.end(), [](unsigned char c) { return c < 32 || c == 127; });
}
bool valid(const Recipe &r) {
    const auto& a=r.springs;
    if(a.rechargePercent<0 || a.rechargePercent>200)return false;
    if(a.lakeChance<0||a.lakeChance>100||a.fallChance<0||a.fallChance>100||a.grade<0||a.grade>150||a.height<4||a.height>48||
        a.width<1||a.width>4||a.ledge<1||a.ledge>3||a.plunge<2||a.plunge>7||a.shape<0||a.shape>4)return false;
    for(auto s:r.springs.sizes)
        if(s.weight<0||s.weight>100||s.discharge<1||s.discharge>6||
           s.radius<2||s.radius>7||s.damp<1||s.damp>8)return false;
    bool active = false;
    for (const auto &h : r.zones) {
        if (!labelValid(h.label) || h.lift < -50 || h.lift > 50 || h.soil < 1 || h.soil > 12 ||
            h.cover < 0 || h.cover > 100 || h.canopy < 0 || h.canopy > 100)
            return false;
        for(auto& d:h.deposits)
            if(d.low<-253||d.high>256||d.low>d.high||d.veins<0||d.veins>64||
               d.size<1||d.size>4||d.fill<0||d.fill>100)return false;
        active |= h.enabled;
    }
    if (!active || !labelValid(r.name))
        return false;
    for (int v : {r.temperature, r.moisture, r.continental})
        if (v < -100 || v > 100)
            return false;
    for (int v : r.curve)
        if (v < -50 || v > 50)
            return false;
    if (r.erosion < 0 || r.erosion > 100 || r.rock < 20 || r.rock > 220 || r.arch < 0 || r.arch > 100 ||
        r.lake < 0 || r.lake > 40 || r.width < 4 || r.width > 30)
        return false;

    return (r.schema == 2 || r.schema == 3 || r.schema == 4) && stackValid(r.surface) && stackValid(r.caves) && r.relief >= 20 && r.relief <= 180 &&
           r.bend >= 0 && r.bend <= 120 && r.depth >= 0 && r.depth <= 20 && r.threshold >= 0 &&
           r.threshold <= 75 && r.roof >= 2 && r.roof <= 24 && r.x >= -1000000 && r.x <= 1000000 &&
           r.z >= -1000000 && r.z <= 1000000;
}
} // namespace studio
