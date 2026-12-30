// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "TestHarness.hpp"
#include "terrain/CoastalChart.hpp"
#include <cassert>
#include <iostream>
#include "terrain/GeologySoil.hpp"
#include "terrain/GeologyFields.hpp"
namespace voxel_tests::drainage_routes {
// Walk a four-connected path in actual voxel water. A diagonal touch is
// insufficient. At a drop the two wet intervals must overlap vertically.
void trace(const drainage::Network& net,int id,const TerrainSettings& settings){
    const auto& c=net.streams[id];
    int x=int(std::round(net.center(id,c.start)));
    int previous=INT32_MAX;
    auto visit=[&](int u,int v){
        const int expected=drainage::level(v);
        for(unsigned j=0;j<net.rotation;j++){int tmp=u;u=-v;v=tmp;}
        auto f=sampleGeologyFields(settings,u,v);
        assert(f.waterY<=previous && f.height<f.waterY);
        assert(f.waterY==expected);
        BlockType b;
        assert(sampleTerrainBlock(settings,{u,f.waterY,v},b) && isWater(b));
        if(f.waterY>0)
            assert(sampleTerrainBlock(settings,{u,f.waterY-1,v},b) && isWater(b));
        previous=f.waterY;
    };
    visit(x,c.start);
    for(int z=c.start+1;z<=c.end;z++){
        int next=int(std::round(net.center(id,z)));
        int mid=x+(next-x)/2;
        while(x!=mid){x+=x<mid?1:-1;visit(x,z-1);}
        visit(x,z);
        while(x!=next){x+=x<next?1:-1;visit(x,z);}
    }
}
int run(){
    for(unsigned seed:{0u,42u,1337u,2026u,UINT32_MAX}){
        drainage::Network net(seed);
        for(int x:{-2049,-2048,2047,2048})
            assert(drainage::sample(seed,x,0).seaDistance<-200);
        for(int x:{INT32_MIN,INT32_MAX})
            assert(drainage::sample(seed,x,0).seaDistance>1400);
        assert(net.count>=9 && net.count<=17);
        for(int i=0;i<net.count;i++){
            trace(net,i,terrainPreset(TerrainProfile::GeologyV4,seed));
            const auto& c=net.streams[i];
            for(int z=c.start;z<=c.end;z++){
                int x=int(std::round(net.center(i,z))),v=z;
                for(unsigned j=0;j<net.rotation;j++){int tmp=x;x=-v;v=tmp;}
                auto s=drainage::sample(seed,x,v);
                assert(s.bank<0 && s.tested<300 && s.water==drainage::level(z));
                if(z==c.start)assert(s.seaDistance>0);
                if(!i && z==c.end)assert(s.seaDistance<0);
            }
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
    for(int x:{0,32,-32,0})for(unsigned seed:{42u,1337u,42u}){
        auto s=terrainPreset(TerrainProfile::GeologyV4,seed);
        auto cached=sampleGeologyFields(s,x,-42),direct=sampleGeologyFields(seed,x,-42,true,true,true);
        assert(cached.height==direct.height && cached.bankDistance==direct.bankDistance);
    }
    for(auto profile:{TerrainProfile::GeologyV3,TerrainProfile::GeologyV4}){
        int dry=0,gravel=0,wetGravel=0,wet=0;
        for(unsigned seed:{42u,1337u,2026u}){
            auto settings=terrainPreset(profile,seed);
            for(int z=-1300;z<=1300;z+=19)for(int x=-1120;x<=1120;x+=17){
                auto f=sampleGeologyFields(settings,x,z);
                auto s=sampleGeologySoil(settings,x,z,f.height);
                if(s.waterHeight>f.height){
                    ++wet;
                    wetGravel+=s.surface==BlockType::Gravel;
                    continue;
                }
                ++dry;
                if(s.surface!=BlockType::Gravel)continue;
                ++gravel;
                if(profile==TerrainProfile::GeologyV4)
                    assert(f.bankDistance<=5 || (s.curvature>=4 && s.slope>=3 && s.slope<=7));
            }
        }
        std::cout<<terrainName(profile)<<" dry gravel "<<gravel<<"/"<<dry
                 <<" wet gravel "<<wetGravel<<"/"<<wet<<std::endl;
        if(profile==TerrainProfile::GeologyV4)assert(gravel*50<dry && wetGravel>0);
    }
    return 0;
}
const bool registered=test_harness::add("drainage_routes",run);
}
