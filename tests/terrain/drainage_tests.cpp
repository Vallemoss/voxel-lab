// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "TestHarness.hpp"
#include "terrain/Drainage.hpp"
#include <cassert>
namespace voxel_tests::drainage_routes {
int run(){
    for(unsigned seed:{0u,42u,1337u,2026u,UINT32_MAX}){
        drainage::Network net(seed);
        assert(net.count>=9 && net.count<=17);
        for(int i=0;i<net.count;i++){
            const auto& c=net.streams[i];
            assert(c.start<c.end && c.parent<i && net.radius(i,c.start)<2);
            for(int z=c.start;z<c.end;z++)
                assert(drainage::level(z+1)<=drainage::level(z));
            if(!i){assert(drainage::level(c.end)==0);continue;}
            auto& parent=net.streams[c.parent];
            assert(c.end>parent.start && c.end<parent.end);
            assert(net.center(i,c.end)==net.center(c.parent,c.end));
            assert(std::abs(net.center(i,c.end-1)-net.center(c.parent,c.end-1))<.04);
        }
    }
    return 0;
}
const bool registered=test_harness::add("drainage_routes",run);
}
