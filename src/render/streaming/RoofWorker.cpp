// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.
#include "render/lighting/SkyColumn.hpp"
#include "RoofWorker.hpp"
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <climits>
#include <algorithm>
namespace {
BlockQuery lightingCell(const TerrainRegionSet* source,const World& world,GridPosition p,int height){
 auto q=queryBlock(world,p.x,p.y,p.z);if(q.status==BlockQueryStatus::Available)return q;
 if(source)return {BlockQueryStatus::Available,readTerrainVisualCell(*source,p,height)};
 return q;
}
}
int sampleSkyRoofColumn(const World& world,const TerrainRegionSet* source,int x,int z){
 int height=-257,top=-257;
 if(source){if(!sampleTerrainHeight(source->settings,x,z,height))return INT_MAX;top=height;}
 const auto consider=[&](const auto& regions){for(const auto& [key,r]:regions){(void)key;
  const long long rx=static_cast<long long>(r.position.x)*32,rz=static_cast<long long>(r.position.z)*32;
  if(x>=rx&&x<rx+32&&z>=rz&&z<rz+32)top=std::max(top,r.position.y*32+31);
 }};
 consider(world.regions);if(source)consider(source->inactive);
 top=std::min(top,256);
 return highestSkyBlock(top,[&](int y){return lightingCell(source,world,{x,y,z},height);});
}
struct RoofWorker::State {
 mutable std::mutex mutex;std::condition_variable wake;bool stop=false,busy=false;
 std::optional<RoofRequest> request;std::optional<RoofResult> result;
 std::atomic<std::size_t> remaining{0};std::atomic<std::uint64_t> revision{0};std::map<std::array<int,2>,int> roofs;
 std::thread thread;
 State():thread([this]{run();}){}
 ~State(){{std::lock_guard lock(mutex);stop=true;++revision;}wake.notify_all();thread.join();}
 void run(){for(;;){
  std::unique_lock lock(mutex);wake.wait(lock,[&]{return stop||request.has_value();});if(stop)return;
  auto job=std::move(*request);request.reset();lock.unlock();
  const auto begin=std::chrono::steady_clock::now();RoofResult next;next.anchor=job.anchor;next.revision=job.revision;
  try{
   if(job.reset)roofs.clear();
   if(roofs.empty()&&job.seed.size()==RoofWorkerSide*RoofWorkerSide)for(int z=0;z<RoofWorkerSide;++z)for(int x=0;x<RoofWorkerSide;++x)roofs.emplace(std::array{job.seedMinimum.x+x,job.seedMinimum.z+z},job.seed[x+RoofWorkerSide*z]);
   for(auto p:job.edits)roofs.erase(p);
   next.heights.resize(RoofWorkerSide*RoofWorkerSide);
   for(int z=0;z<RoofWorkerSide&&!next.cancelled;++z)for(int x=0;x<RoofWorkerSide;++x){
    if(revision.load()!=job.revision){next.cancelled=true;break;}
    const int xx=job.anchor.x-RoofWorkerSide/2+x,zz=job.anchor.z-RoofWorkerSide/2+z;const auto key=std::array{xx,zz};
    auto found=roofs.find(key);if(found==roofs.end()){const int h=sampleSkyRoofColumn(job.snapshot->active,job.procedural?job.snapshot.get():nullptr,xx,zz);found=roofs.emplace(key,h).first;++next.reads;}
    next.heights[x+RoofWorkerSide*z]=found->second;--remaining;
   }
   if(job.solveSection&&!next.cancelled&&job.procedural){
    const auto c=splitBlockPosition(job.anchor).chunk;
    bool complete=true;
    auto page=solveSkySection({c.x,c.y,c.z},[&](int x,int y,int z,std::span<BlockType> out){
     if(!complete||revision.load()!=job.revision){complete=false;return INT_MAX;}
     const int roof=next.heights[(x-job.anchor.x+RoofWorkerSide/2)+RoofWorkerSide*(z-job.anchor.z+RoofWorkerSide/2)];
     if(roof==INT_MAX){complete=false;return INT_MAX;}
     if(roof<y){std::fill(out.begin(),out.end(),BlockType::Air);return roof;}
     if(!sampleTerrainRange(job.snapshot->settings,x,z,y,out)){complete=false;return INT_MAX;}
     if(!job.snapshot->active.regions.empty())for(auto& cell:out){
      auto q=queryBlock(job.snapshot->active,x,y++,z);
      if(q.status==BlockQueryStatus::Available)cell=q.type;
     }
     return roof;
    });
    if(complete&&!page.levels.empty())next.section=std::move(page);
   }
   // Bound retained columns even after cancellation, without copying the cache.
   const int x0=job.anchor.x-RoofWorkerSide/2,z0=job.anchor.z-RoofWorkerSide/2;
   for(auto it=roofs.begin();it!=roofs.end();)if(it->first[0]<x0||it->first[0]>=x0+RoofWorkerSide||it->first[1]<z0||it->first[1]>=z0+RoofWorkerSide)it=roofs.erase(it);else ++it;
   next.cacheColumns=roofs.size();
  }catch(...){next.failed=true;}
  if(next.cancelled||next.failed)next.heights.clear();
  remaining=0;
  next.milliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
  lock.lock();result.emplace(std::move(next));
 }}
};
RoofWorker::RoofWorker():state(std::make_unique<State>()){}RoofWorker::~RoofWorker()=default;
bool RoofWorker::submit(RoofRequest request){std::lock_guard lock(state->mutex);if(state->stop||state->busy||!request.snapshot||request.anchor.x<INT_MIN+RoofWorkerSide/2||request.anchor.x>INT_MAX-RoofWorkerSide/2||request.anchor.z<INT_MIN+RoofWorkerSide/2||request.anchor.z>INT_MAX-RoofWorkerSide/2)return false;state->remaining=RoofWorkerSide*RoofWorkerSide;state->busy=true;state->request.emplace(std::move(request));state->wake.notify_one();return true;}
std::optional<RoofResult> RoofWorker::poll(){std::lock_guard lock(state->mutex);if(!state->result)return {};auto result=std::move(state->result);state->result.reset();state->busy=false;return result;}
void RoofWorker::cancel(std::uint64_t revision){state->revision.store(revision);}
std::size_t RoofWorker::outstanding()const{std::lock_guard lock(state->mutex);return state->busy?1:0;}

std::size_t RoofWorker::remaining()const{return state->remaining.load();}
