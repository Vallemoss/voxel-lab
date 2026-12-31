// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "Equipment.hpp"
#include <algorithm>

namespace survival {
struct Inventory {
    static constexpr unsigned Base=24, Extra=8;
    std::array<Stack,Base+Extra> slots{};
    std::array<Stack,unsigned(Slot::Count)> equipment{};
    unsigned capacity()const{
        return Base+(equipment[unsigned(Slot::Pack)].empty()?0:Extra);
    }
    // Swap with a storage slot. Removing a pack must leave every extension slot empty.
    bool equip(unsigned index,Slot slot){
        if(index>=capacity()||!accepts(slot,slots[index].item))return false;
        auto next=*this;
        std::swap(next.slots[index],next.equipment[unsigned(slot)]);
        if(!next.valid())return false;
        *this=next;
        return true;
    }
    bool operator==(const Inventory&)const=default;
    bool valid()const{
        for(unsigned i=0;i<equipment.size();++i)
            if(!equipment[i].valid()||!accepts(Slot(i),equipment[i].item))return false;
        for(unsigned i=0;i<slots.size();++i)
            if(!slots[i].valid()||(i>=capacity()&&!slots[i].empty()))return false;
        return true;
    }
    unsigned count(Item id)const{
        unsigned total=0;
        for(unsigned i=0;i<capacity();++i)if(slots[i].item==id)total+=slots[i].amount;
        return total;
    }
    bool takeOne(Item id){
        if(id==Item::Empty)return false;
        for(unsigned i=0;i<capacity();++i)if(slots[i].item==id){
            if(--slots[i].amount==0)slots[i]={};
            return true;
        }
        return false;
    }
    // All-or-nothing insertion, including partially occupied stacks.
    bool insert(Stack value){
        if(!value.valid()||value.empty())return false;
        auto next=slots;
        for(unsigned i=0;i<capacity();++i){
            auto& dest=next[i];
            if(dest.item!=value.item)continue;
            const auto added=std::min(value.amount,stackLimit(value.item)-dest.amount);
            dest.amount+=added;
            value.amount-=added;
            if(!value.amount){slots=next;return true;}
        }
        for(unsigned i=0;i<capacity();++i)if(next[i].empty()){
            next[i]=value;slots=next;return true;
        }
        return false;
    }
    bool transfer(unsigned from,unsigned to,unsigned amount){
        if(from>=capacity()||to>=capacity()||from==to||!amount)return false;
        auto& a=slots[from];auto& b=slots[to];
        if(amount>a.amount)return false;
        if(!b.empty()&&(a.item!=b.item||stackLimit(a.item)==1)){
            if(amount!=a.amount)return false;
            std::swap(a,b);
            return true;
        }
        if(amount>stackLimit(a.item)-b.amount)return false;
        b={a.item,b.amount+amount,a.uses};
        a.amount-=amount;
        if(!a.amount)a={};
        return true;
    }
    bool craftPlanks(){
        auto next=*this;
        if(!next.takeOne(Item::Log)||!next.insert(fresh(Item::Planks,4)))return false;
        *this=next;
        return true;
    }
};
}
