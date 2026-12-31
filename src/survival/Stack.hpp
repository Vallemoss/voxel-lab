// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "Catalog.hpp"

namespace survival {
// Provisional use counts. Action costs and wear belong to the mining stage.
constexpr unsigned durability(Item item){
    if(!known(item))return 0;
    const auto id=unsigned(item);
    if(id>=301&&id<=333)return std::array{0u,64u,128u,256u}[id%10];
    return id>=401&&id<=404 ? 160u : 0u;
}
constexpr unsigned stackLimit(Item item){
    if(!known(item)||item==Item::Empty)return 0;
    return durability(item)||item==Item::Pack ? 1u : 64u;
}
struct Stack {
    Item item=Item::Empty;
    unsigned amount=0, uses=0;
    bool operator==(const Stack&)const=default;
    constexpr bool empty()const{return item==Item::Empty;}
    constexpr bool valid()const{
        if(empty())return !amount&&!uses;
        const auto limit=durability(item);
        return amount>0 && amount<=stackLimit(item) && uses<=limit && (limit==0||uses>0);
    }
};
constexpr Stack fresh(Item item,unsigned count=1){return {item,count,durability(item)};}
}
