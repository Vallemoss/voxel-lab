// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "Save.hpp"
#include <array>
bool validWorldSave(const WorldSave& save) {
    if(!save.ground.valid()||(!save.session&&save.ground.nextId!=1))return false;
    if(save.session&&!save.session->valid())return false;
    if (!validTerrainSettings(save.settings) || save.edits.size()>SaveEditLimit) return false;
    std::array<int,3> previous{};
    bool first=true;
    for (const auto& e:save.edits) {
        if(hasSignedTerrain(save.settings.profile) && (e.position.y < -256 || e.position.y > 256))return false;
        if (!isKnownBlock(e.type)) return false;
        const std::array<int,3> key{e.position.x,e.position.y,e.position.z};
        if (!first && key<=previous) return false;
        previous=key;first=false;
    }
    return true;
}

#include <bit>
namespace {
// Detect accidental corruption across both the terrain and player payloads.
std::uint32_t checksum(std::span<const unsigned char> bytes){
    std::uint32_t hash=2166136261u;
    for(auto b:bytes)hash=(hash^b)*16777619u;
    return hash;
}
}
std::vector<unsigned char> encodeWorldSave(const WorldSave& save) {
    if (!validWorldSave(save)) return {};
    std::vector<unsigned char> bytes{'V','L','W','S'};
    auto put=[&](std::uint32_t n){for(int i=0;i<4;++i)bytes.push_back(static_cast<unsigned char>(n>>(i*8)));};
    const bool extended=save.ground.nextId!=1||(save.session&&save.session->hasMiningPreferences());
    put(extended?3:save.session?2:1);
    put(static_cast<std::uint32_t>(save.settings.profile));put(save.settings.seed);
    put(save.settings.minimumSurfaceY);put(save.settings.maximumSurfaceY);
    put(static_cast<std::uint32_t>(save.edits.size()));
    for (const auto& e:save.edits) {
        put(std::bit_cast<std::uint32_t>(static_cast<std::int32_t>(e.position.x)));
        put(std::bit_cast<std::uint32_t>(static_cast<std::int32_t>(e.position.y)));
        put(std::bit_cast<std::uint32_t>(static_cast<std::int32_t>(e.position.z)));
        bytes.push_back(static_cast<unsigned char>(e.type));
    }
    if(save.session){
        const auto& state=*save.session;
        const auto& keys=state.shortcuts;
        auto number=[&](double v){
            const auto bits=std::bit_cast<std::uint64_t>(v);
            put(std::uint32_t(bits));
            put(std::uint32_t(bits>>32));
        };
        for(auto coord:state.feet)number(coord);
        number(state.phase);
        put(std::bit_cast<std::uint32_t>(state.yaw));
        put(std::bit_cast<std::uint32_t>(state.pitch));
        put(state.health);put(state.stamina);put(state.mana);
        put(unsigned(keys.combat)|(keys.automaticTools<<1)|(state.invertY<<2)|(state.toggleSprint<<3)|
            (state.tapMining<<4)|(unsigned(state.manualTool)<<5));
        put(keys.buildSlot);put(keys.combatSlot);
        for(auto id:keys.abilities)put(id);
        auto stack=[&](survival::Stack value){put(unsigned(value.item));put(value.amount);put(value.uses);};
        for(auto value:state.inventory.slots)stack(value);
        for(auto value:state.inventory.equipment)stack(value);
        if(extended){
            put(save.ground.nextId);
            put(static_cast<std::uint32_t>(save.ground.entries.size()));
            for(const auto& e:save.ground.entries){
                put(e.id);
                stack(e.stack);
                for(auto coord:e.position)number(coord);
                for(auto speed:e.velocity)number(speed);
                put(e.delay);
            }
        }
        put(checksum(bytes));
    }
    return bytes;
}

bool decodeWorldSave(std::span<const unsigned char> bytes, WorldSave& output) {
    if(bytes.size()<28 || bytes[0]!='V' || bytes[1]!='L' || bytes[2]!='W' || bytes[3]!='S')return false;
    std::size_t at=4;
    auto get=[&](){std::uint32_t v=0;for(int i=0;i<4;++i)v|=std::uint32_t(bytes[at++])<<(8*i);return v;};
    const auto version=get();
    if(version!=1&&version!=2&&version!=3)return false;
    WorldSave next;
    next.settings.profile=static_cast<TerrainProfile>(get());next.settings.seed=get();
    const auto low=get(),high=get(),count=get();
    if(count>SaveEditLimit)return false;
    const auto base=28+std::size_t(count)*13+(version>=2?SessionBytes:0);
    if(version==3){
        if(bytes.size()<base+8||bytes.size()>base+GroundBytesLimit)return false;
    }else if(bytes.size()!=base)return false;
    next.settings.minimumSurfaceY=std::bit_cast<std::int32_t>(low);next.settings.maximumSurfaceY=std::bit_cast<std::int32_t>(high);
    next.edits.reserve(count);
    for(std::uint32_t i=0;i<count;++i) {
        GridPosition p;
        p.x=std::bit_cast<std::int32_t>(get());p.y=std::bit_cast<std::int32_t>(get());p.z=std::bit_cast<std::int32_t>(get());
        next.edits.push_back({p,static_cast<BlockType>(bytes[at++])});
    }
    if(version>=2){
        auto& state=next.session.emplace();
        auto& keys=state.shortcuts;
        auto number=[&](){
            const auto lowBits=get();
            return std::bit_cast<double>(lowBits|(std::uint64_t(get())<<32));
        };
        for(auto& coord:state.feet)coord=number();
        state.phase=number();
        state.yaw=std::bit_cast<float>(get());
        state.pitch=std::bit_cast<float>(get());
        state.health=get();state.stamina=get();state.mana=get();
        const unsigned flags=get();
        if(flags>(version==3?127u:15u))return false;
        state.tapMining=flags&16;
        state.manualTool=survival::Tool(flags>>5);
        keys.combat=flags&1;keys.automaticTools=flags&2;
        state.invertY=flags&4;state.toggleSprint=flags&8;
        keys.buildSlot=get();keys.combatSlot=get();
        for(auto& id:keys.abilities)id=get();
        auto stack=[&](survival::Stack& value){
            const auto id=get();
            if(id>65535)return false;
            value={survival::Item(id),get(),get()};
            return value.valid();
        };
        for(auto& value:state.inventory.slots)if(!stack(value))return false;
        for(auto& value:state.inventory.equipment)if(!stack(value))return false;
        if(version==3){
            next.ground.nextId=get();
            const auto n=get();
            if(next.ground.nextId==1&&!state.hasMiningPreferences())return false;
            if(n>survival::DropLimit||bytes.size()!=base+8+n*DropBytes)return false;
            next.ground.entries.reserve(n);
            for(unsigned i=0;i<n;++i){
                auto& e=next.ground.entries.emplace_back();
                e.id=get();
                if(!stack(e.stack))return false;
                for(auto& coord:e.position)coord=number();
                for(auto& speed:e.velocity)speed=number();
                e.delay=get();
            }
        }
        if(get()!=checksum(bytes.first(bytes.size()-4)))return false;
    }
    if(!validWorldSave(next))return false;
    output=std::move(next);return true;
}
