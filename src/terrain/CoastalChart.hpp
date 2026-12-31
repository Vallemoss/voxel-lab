// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include "Drainage.hpp"
#include "Springs.hpp"
#include "NoiseFields.hpp"
#include <vector>

namespace drainage {
// Minimum uncut relief under the crest, its shoulders and the source.
int rockSupport(unsigned seed,int x,int z,int table);
struct Catchment {
    int moisture=0, relief=0, aspect=0, lakeFloor=0, inlet=0, saddle=0;
    bool tributary=false;
};
int uncutHeight(unsigned seed,int x,int z);

// Local coordinates relative to a source. Upstream is positive.
struct Headwater {
    double across=0, upstream=0, phase=0;
    int table=0;
    bool nearby=false;
    int rise=0,rock=0,support=0;
    int recharge=0, lithology=0, lakeSupport=0;
    Catchment basin{};
    bool contactSafe=true;
};
int shoulderRise(const Headwater&,const SpringRules&,double bank);
struct Sample {
    Headwater head;
    double bank=128, center=128;
    int seaDistance=0, water=0, shoulder=0;
    double innerBend=0;
    unsigned tested=0;
};

// Build the curves once per worker and index short reaches by their footprint.
// Project onto segments, so steep tributaries keep a circular cross section.
struct Chart {
    static constexpr int bin=128, side=span/bin;
    struct Reach {double x,z,dx,dz,inverse,r,dr,bend;};
    std::array<std::vector<Reach>,side*side> bins;
    struct Spring {double x, phase; int z,rise,rock,support,recharge,lithology,lakeSupport; Catchment basin;};
    std::array<std::vector<Spring>,side*side> springs;
    unsigned rotation=0;
    static int cell(double p){return std::clamp(int((p+half)/bin),0,side-1);}

    void build(const Network& net,unsigned seed,int tx,int tz) {
        rotation=net.rotation;
        for(auto& list:bins)list.clear();
        for(auto& list:springs)list.clear();
        for(int i=0;i<net.count;i++){
            auto c=net.streams[i];
            const double sx=net.center(i,c.start);
            // Preserve the original toe and lip measurements for legacy saves.
            const auto point=[&](int up,int sideOffset=0){
                int a=int(std::round(sx))+sideOffset,b=c.start-up;
                for(unsigned r=0;r<rotation;++r){int temp=a;a=-b;b=temp;}
                return std::array<int,2>{int(std::int64_t(tx)*span+a),int(std::int64_t(tz)*span+b)};
            };
            const auto toe=point(0),lip=point(18);
            const auto relief=[&](auto p){
                return fractalNoise2D(seed^0x49311u,p[0],p[1],192,3)/2600+
                       gradientNoise2D(seed^0x3741u,p[0],p[1],72)/2700;
            };
            const int rise=relief(lip)-relief(toe);
            const int rock=gradientNoise2D(seed^0x831c1u,lip[0],lip[1],768)*3/NoiseOne;
            // Evaluate once per source. A neighboring peak alone cannot support a fall.
            int support=200;
            for(int up:{5,18,25})for(int offset:{-7,0,7}){
                const auto p=point(up,offset);
                support=std::min(support,rockSupport(seed,p[0],p[1],cascadeLevel(c.start)));
            }
            // One recharge estimate per source, sampled on the uphill side.
            int lakeSupport=support;
            if(support>=24){
                for(int up:{28,38,50})for(int sideOffset:{-14,0,14}){
                    auto p=point(up,sideOffset);
                    lakeSupport=std::min(lakeSupport,rockSupport(seed,p[0],p[1],cascadeLevel(c.start)));
                }
            }
            // Keep the basin inside one source ownership cell. A neighbouring
            // spring can otherwise truncate the opposite shore at the bisector.
            if(lakeSupport>0)for(int j=0;j<net.count;++j){
                if(j==i)continue;
                const auto& other=net.streams[j];
                const double centerZ=c.start-35;
                if(std::hypot(sx-net.center(j,other.start),centerZ-other.start)<86.)lakeSupport=0;
                for(int z=std::max(other.start,c.start-75);z<=std::min(other.end,c.start+5);z+=4){
                    if(std::hypot(sx-net.center(j,z),centerZ-z)<32.+net.radius(j,z))lakeSupport=0;
                }
            }
            const auto catchment=point(32);
            const int recharge=std::clamp(gradientNoise2D(seed^0x8a615u,catchment[0],catchment[1],512)*255/NoiseOne,0,255);
            const int lithology=gradientNoise2D(seed^0x831c1u,lip[0],lip[1],768)*3/NoiseOne;
            // Approximate local contributing terrain with a fan of uphill samples.
            // The chart owns this work so sampling a voxel never retraces a slope.
            Catchment basin;
            basin.tributary=c.parent>=0;
            if(lakeSupport>0){
                const auto p=point(35);
                basin.lakeFloor=uncutHeight(seed,p[0],p[1]);
                // Prefer the lowest pass on the downstream rim. Feed the
                // opposite shore through a shallow upland swale.
                auto pass=[&](int up,int stride){
                    int cost=INT32_MAX,best=0;
                    for(int k=-2;k<=2;++k){
                        auto q=point(up,k*stride);
                        int score=4*uncutHeight(seed,q[0],q[1])+std::abs(k);
                        if(score<cost){cost=score;best=k*stride;}
                    }
                    return best;
                };
                basin.saddle=pass(25,2);
                basin.inlet=pass(54,4);
            }
            int weight=0, highest=-1;
            for(int up:{24,40,56})for(int offset:{-16,0,16}){
                const auto p=point(up,offset);
                const int relief=std::clamp(uncutHeight(seed,p[0],p[1])-cascadeLevel(c.start),0,128);
                const int contribution=1+relief/12;
                const int wet=gradientNoise2D(seed^0x8a615u,p[0],p[1],512)*255/NoiseOne;
                basin.moisture+=wet*contribution;
                weight+=contribution;
                basin.relief+=relief;
                if(relief>highest){highest=relief;basin.aspect=offset/16;}
            }
            basin.relief/=9;
            basin.moisture=std::clamp(basin.moisture/weight+basin.relief/3-12,0,255);
            for(int j=cell(c.start-96);j<=cell(c.start+96);++j)
                for(int k=cell(sx-96);k<=cell(sx+96);++k)
                    springs[j*side+k].push_back({sx,c.phase,c.start,rise,rock,support,recharge,lithology,lakeSupport,basin});
            for(int z=c.start;z<c.end;z+=8){
                int next=std::min(z+8,c.end);
                double x=net.center(i,z), to=net.center(i,next);
                double dx=to-x, dz=next-z, r=net.radius(i,z);
                // Signed change of tangent across a 32-block span.
                double bend=0;
                if(z>=c.start+16 && z+16<=c.end){
                    double left=x-net.center(i,z-16),right=net.center(i,z+16)-x;
                    bend=16.*(right-left)/std::sqrt((256.+left*left)*(256.+right*right));
                }
                Reach line{x,double(z),dx,dz,1./(dx*dx+dz*dz),r,net.radius(i,next)-r,bend};
                for(int j=cell(z-112);j<=cell(next+112);j++)
                    for(int k=cell(std::min(x,to)-112);k<=cell(std::max(x,to)+112);k++)
                        bins[j*side+k].push_back(line);
            }
        }
    }

    Sample evaluate(int x,int z,bool headwaters=false,const SpringRules* rules=nullptr) const {
        Sample s;
        s.water=level(z);
        for(const auto& a:bins[cell(z)*side+cell(x)]){
            ++s.tested;
            double u=x-a.x,v=z-a.z;
            double t=std::clamp((u*a.dx+v*a.dz)*a.inverse,0.,1.);
            u-=t*a.dx;v-=t*a.dz;
            double d2=u*u+v*v;
            if(d2>112.*112.)continue;
            double d=std::sqrt(d2);
            const double bank=d-a.r-t*a.dr;
            if(bank<s.bank){
                s.bank=bank;
                s.innerBend=(u*a.dz-v*a.dx>0?1.:-1.)*a.bend;
            }
            s.center=std::min(s.center,d);
        }
        if(headwaters){
            double best=rules && rules->adaptive?64.*64.:32.*32.;
            double second=96.*96.;
            for(const auto& source:springs[cell(z)*side+cell(x)]){
                double u=x-source.x,v=source.z-z,d2=u*u+v*v;
                if(d2>=96.*96.)continue;
                Headwater h{u,v,source.phase,rules?cascadeLevel(source.z):level(source.z),
                            true,source.rise,source.rock,source.support,source.recharge,source.lithology,source.lakeSupport,source.basin};
                if(rules && rules->catchments)h.recharge=std::min(255,h.basin.moisture*rules->rechargePercent/100);
                // Only the nearest vent owns water, but every slope contributes.
                if(rules && s.bank>0)s.shoulder=std::max(s.shoulder,shoulderRise(h,*rules,s.bank));
                if(d2<best){second=best;best=d2;s.head=h;}
                else second=std::min(second,d2);
            }
            // Leave a solid wall at the bisector between neighbouring sources.
            if(rules && rules->catchments && second<64.*64.)
                s.head.contactSafe=std::sqrt(second)-std::sqrt(best)>3.;
        }
        return s;
    }
};

inline Sample sample(unsigned seed,int x,int z,bool headwaters=false,const SpringRules* rules=nullptr){
    auto tile=[](int a){return int(std::floor((double(a)+half)/span));};
    int tx=tile(x),tz=tile(z);
    int u=int(x-std::int64_t(tx)*span),v=int(z-std::int64_t(tz)*span);
    struct Entry {unsigned seed=0;int x=0,z=0;bool valid=false;Chart chart;};
    // Adjacent tiles occupy different slots, including negative coordinates.
    thread_local std::array<Entry,4> cache;
    auto& e=cache[(unsigned(tx)&1u)+2*(unsigned(tz)&1u)];
    if(!e.valid||e.seed!=seed||e.x!=tx||e.z!=tz){
        e.valid=false;
        e.chart.build(Network(seed,tx,tz),seed,tx,tz);
        e.seed=seed;e.x=tx;e.z=tz;e.valid=true;
    }
    for(unsigned i=0;i<e.chart.rotation;++i){int tmp=u;u=v;v=-tmp;}
    auto result=e.chart.evaluate(u,v,headwaters,rules);
    if(rules)result.water=cascadeLevel(v);
    int coast=(gradientNoise2D(seed^0x71dd1u,x,z,512)-32768)/174
             +(gradientNoise2D(seed^0x2ab76u,x,z,112)-32768)/850;
    // The open shelf wraps every island. All tile edges meet in deep water.
    result.seaDistance=1660+std::clamp(coast,-145,145)-int(std::sqrt(double(u*u+v*v)));
    return result;
}
}
