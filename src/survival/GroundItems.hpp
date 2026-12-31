// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "Inventory.hpp"
#include "player/Collision.hpp"
#include "player/PlayerPhysics.hpp"
#include "world/World.hpp"
#include <cmath>
#include <vector>

namespace survival {
inline constexpr unsigned DropLimit=256;
inline constexpr double DropRadius=.14;

constexpr BlockType pickupMaterial(Item id){
    if(id>=Item::Coal&&id<=Item::RawPlatinum)
        return BlockType(unsigned(BlockType::CoalOre)+unsigned(id)-unsigned(Item::Coal));
    return placedBlock(id);
}

struct Drop {
    unsigned id=0;
    Stack stack;
    CollisionVector position{},velocity{};
    unsigned delay=0;
    bool operator==(const Drop&)const=default;

    bool valid()const{
        if(!id||!stack.valid()||stack.empty()||delay>120||pickupMaterial(stack.item)==BlockType::Air)return false;
        for(auto v:position)if(!std::isfinite(v)||std::abs(v)>100000000)return false;
        for(auto v:velocity)if(!std::isfinite(v)||std::abs(v)>32)return false;
        return std::abs(position[1])<=1024;
    }
    Aabb bounds()const{
        Aabb box;
        for(int a=0;a<3;++a){
            box.min[a]=position[a]-DropRadius;
            box.max[a]=position[a]+DropRadius;
        }
        return box;
    }
};

inline double squaredDistance(const CollisionVector& a,const CollisionVector& b){
    double d=0;
    for(int i=0;i<3;++i)d+=(a[i]-b[i])*(a[i]-b[i]);
    return d;
}

inline unsigned roomFor(const Inventory& bag,Item item){
    unsigned room=0;
    for(unsigned i=0;i<bag.capacity();++i){
        const auto& slot=bag.slots[i];
        if(slot.empty()||slot.item==item)room+=stackLimit(item)-slot.amount;
    }
    return room;
}

struct GroundItems {
    std::vector<Drop> entries;
    unsigned nextId=1;
    bool operator==(const GroundItems&)const=default;
    bool valid()const{
        if(!nextId||entries.size()>DropLimit)return false;
        unsigned previous=0;
        for(const auto& entry:entries){
            if(!entry.valid()||entry.id<=previous||entry.id>=nextId)return false;
            previous=entry.id;
        }
        return true;
    }
    // Called on a transaction copy with the center of the cell to be vacated.
    bool emit(GridPosition cell,Stack stack){
        const CollisionVector p{double(cell.x),double(cell.y),double(cell.z)};
        if(!stack.valid()||stack.empty()||pickupMaterial(stack.item)==BlockType::Air)return false;
        for(auto& e:entries){
            if(e.stack.item!=stack.item||squaredDistance(e.position,p)>1.01)continue;
            const auto added=std::min(stack.amount,stackLimit(stack.item)-e.stack.amount);
            e.stack.amount+=added;
            stack.amount-=added;
            if(!stack.amount)return true;
        }
        if(entries.size()>=DropLimit||nextId==0||nextId==UINT32_MAX)return false;
        const double sign=(nextId&1)?1.0:-1.0;
        entries.push_back({nextId++,stack,p,{.95*sign,2.4,-.68*sign},18});
        return true;
    }
    bool overlaps(GridPosition cell)const{
        for(const auto& e:entries){
            const auto& p=e.position;
            constexpr double limit=.5+DropRadius;
            if(std::abs(p[0]-cell.x)<limit&&std::abs(p[1]-cell.y)<limit&&std::abs(p[2]-cell.z)<limit)return true;
        }
        return false;
    }

    unsigned advance(const World& world,Inventory& bag,CollisionVector feet,unsigned ticks){
        if(!ticks||entries.empty())return 0;
        feet[1]+=.65;
        unsigned collected=0;
        for(auto& e:entries){
            if(squaredDistance(feet,e.position)>48*48)continue;
            if(queryWorldBox(world,e.bounds()).status!=CollisionStatus::Clear)continue;
            for(unsigned k=0;k<ticks;++k){
                if(e.delay)--e.delay;
                const auto distance=squaredDistance(feet,e.position);
                const unsigned room=(!e.delay&&distance<2.25*2.25)?roomFor(bag,e.stack.item):0;
                if(room&&distance<.85*.85){
                    const unsigned count=std::min(room,e.stack.amount);
                    if(bag.insert(fresh(e.stack.item,count))){
                        collected+=count;
                        e.stack.amount-=count;
                    }
                    break;
                }
                if(room){
                    const double gain=std::min(12.,6./std::sqrt(distance));
                    for(int a=0;a<3;++a)e.velocity[a]=(feet[a]-e.position[a])*gain;
                }else e.velocity[1]=std::max(-16.,e.velocity[1]-PlayerGravity*PlayerPhysicsTick);
                for(int axis:{1,0,2}){
                    if(!e.velocity[axis])continue;
                    const double step=e.velocity[axis]*PlayerPhysicsTick;
                    const auto sweep=sweepWorldAxis(world,e.bounds(),axis,step);
                    e.position[axis]+=sweep.distance;
                    if(sweep.distance!=step){
                        e.velocity[axis]=0;
                        if(axis==1&&!room)e.velocity={};
                    }
                }
            }
        }
        std::erase_if(entries,[](const Drop& e){return e.stack.amount==0;});
        return collected;
    }
};
}
