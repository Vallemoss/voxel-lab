// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "HorizonCache.hpp"
#include <algorithm>
#include <cmath>

// Distances to the first unavailable column in +X, -X, +Z and -Z.
struct FlightRange {
    int view = 0, prefetch = 0, retention = 0;
    std::array<float,4> ready{}, visible{};
    std::array<float,2> heading{};
    std::map<HorizonKey,double> since;
    double clock=0, oldest=0, lastWait=0;
    HorizonKey previous{};
    std::array<float,2> lastLook{};
    std::uint64_t plan=0;
    std::array<double,2> travel{};
    double lastCrossing=-1;
    void prioritize(HorizonCache& c) {
        if(plan==c.revision && (c.cursor==c.queue.size() ||
           std::hypot(lastLook[0]-heading[0],lastLook[1]-heading[1])<.8f))return;
        struct Ranked { double score,start; HorizonRequest job; bool taken=false; };
        std::vector<Ranked> ranked;
        ranked.reserve(c.queue.size()-c.cursor);
        std::map<HorizonKey,double> pending;
        const int mx=plan?c.centerX-previous[0]:0, mz=plan?c.centerZ-previous[1]:0;
        if(mx||mz){
            const auto length=std::hypot(mx,mz);
            travel={mx/length,mz/length};
            lastCrossing=clock;
        }
        // A glance to the side should not discard recent forward motion.
        const double weight=std::clamp(1.-(clock-lastCrossing)/.5,0.,1.);
        for(auto i=c.cursor;i<c.queue.size();++i){
            auto job=c.queue[i];
            auto it=since.find(job.key);
            const double start=it==since.end()?clock:it->second;
            pending.emplace(job.key,start);
            const int x=job.key[0]-c.centerX,z=job.key[1]-c.centerZ;
            const double distance=std::max(1.,std::hypot(x,z));
            const double look=(heading[0]*x+heading[1]*z)/distance;
            const double motion=weight*(x*travel[0]+z*travel[1])/distance;
            const double score=std::max(std::abs(x),std::abs(z))<=2?std::hypot(x,z)-10000:
                distance-4*motion-3*look-std::min(100.,(clock-start)*3.);
            ranked.push_back({score,start,job});
        }
        // Every eighth dispatch goes to an old request, including the rear.
        std::stable_sort(ranked.begin(),ranked.end(),[](auto a,auto b){return a.score<b.score;});
        auto tail=std::find_if(ranked.begin(),ranked.end(),[](auto a){return a.score>-1000;});
        std::vector<Ranked*> byAge;
        byAge.reserve(ranked.end()-tail);
        for(auto it=tail;it!=ranked.end();++it)byAge.push_back(&*it);
        std::stable_sort(byAge.begin(),byAge.end(),[](auto a,auto b){return a->start<b->start;});
        auto next=ranked.begin();
        auto oldestJob=byAge.begin();
        for(auto i=c.cursor;i<c.queue.size();++i){
            while(next->taken)++next;
            auto* choice=&*next;
            if(next>=tail && i%8==7){
                while(oldestJob!=byAge.end()&&(*oldestJob)->taken)++oldestJob;
                if(oldestJob!=byAge.end())choice=*oldestJob++;
            }
            c.queue[i]=choice->job;
            choice->taken=true;
        }
        since.swap(pending);
        previous={c.centerX,c.centerZ};
        lastLook=heading;
        plan=c.revision;
    }
    void reset(int radius) {
        view = viewRadiusBlocks(radius);
        prefetch = view;
        retention = view;
        ready.fill(float(view));
    }
    void exclude(HorizonKey key, double x, double z) {
        const double left=16.*key[0]-.5-x, bottom=16.*key[1]-.5-z;
        const double right=left+16, top=bottom+16;
        const double dx=std::max({0.,left,-right}), dz=std::max({0.,bottom,-top});
        const float bound=float(std::max(.25,std::sqrt(dx*dx+dz*dz)-2.));
        // A corner column can constrain more than one wedge.
        const bool intersects[]{right>=dz,-left>=dz,top>=dx,-bottom>=dx};
        for(int i=0;i<4;++i) if(intersects[i]) ready[i]=std::min(ready[i],bound);
    }
};
