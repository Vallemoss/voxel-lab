// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "HorizonWorker.hpp"
#include "CaveColumnCache.hpp"
#include <thread>
#include <chrono>
#include <mutex>
#include <condition_variable>
#include <algorithm>
#include <stdexcept>
struct HorizonWorker::State {
 mutable std::mutex mutex;std::condition_variable wake;bool stop=false;
 std::array<std::optional<HorizonBuildRequest>,8> queue;
 std::array<std::optional<HorizonBuildResult>,8> results;
 std::multiset<HorizonKey> activeKeys;
 std::size_t head=0,queued=0,resultHead=0,ready=0,count=0,limit=2;std::vector<std::thread> threads;
 State(std::size_t workers,std::size_t slots):limit(slots){
  if(workers<1||workers>3||slots<workers||slots>8)throw std::invalid_argument("Horizon worker capacity");
  try{for(std::size_t i=0;i<workers;++i)threads.emplace_back([this]{run();});}
  catch(...){{std::lock_guard lock(mutex);stop=true;}wake.notify_all();for(auto& t:threads)t.join();throw;}
 }
 ~State(){{std::lock_guard lock(mutex);stop=true;}wake.notify_all();for(auto& t:threads)t.join();}
 void run(){
  CaveColumnCache caveColumns;
  for(;;){
   std::unique_lock lock(mutex);wake.wait(lock,[&]{return stop||queued;});if(stop)return;
   auto request=std::move(*queue[head]);queue[head].reset();head=(head+1)%8;--queued;activeKeys.insert(request.key);lock.unlock();
   const auto started=std::chrono::steady_clock::now();HorizonMesh mesh;
   try{mesh=request.exactVoxels?buildExactColumnMesh(request.settings,request.key[0],request.key[1],request.source.get(),&caveColumns):request.volume?buildCaveHorizonMesh(request.settings,request.key[0],request.key[1],request.source.get(),&caveColumns):buildHorizonMesh(request.settings,request.key[0],request.key[1],request.step,request.source.get());}catch(...){}
   lock.lock();activeKeys.erase(activeKeys.find(request.key));
   HorizonBuildResult result{request.key,request.step,request.revision,std::move(mesh),std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count()};
   result.settings=request.settings;result.editRevision=request.editRevision;result.owner=request.owner;result.volume=request.volume;result.exactVoxels=request.exactVoxels;
   results[(resultHead+ready)%8].emplace(std::move(result));++ready;
  }
 }
};
HorizonWorker::HorizonWorker(std::size_t workers,std::size_t slots):state(std::make_unique<State>(workers,slots)){}
std::size_t HorizonWorker::capacity()const{return state->limit;}
HorizonWorker::~HorizonWorker()=default;
bool HorizonWorker::submit(HorizonBuildRequest request){
 if(!validTerrainSettings(request.settings)||(request.step!=1&&request.step!=2&&request.step!=4)||(request.volume&&!request.exactVoxels&&!hasSignedTerrain(request.settings.profile))||(request.exactVoxels&&request.step!=1))return false;
 if(request.source){
  auto& a=request.settings;auto& b=request.source->settings;
  if(a.seed!=b.seed||a.profile!=b.profile||a.minimumSurfaceY!=b.minimumSurfaceY||a.maximumSurfaceY!=b.maximumSurfaceY)return false;
 }

 std::lock_guard lock(state->mutex);if(state->stop||state->count==state->limit)return false;
 state->queue[(state->head+state->queued)%8].emplace(std::move(request));++state->queued;++state->count;state->wake.notify_one();return true;
}
std::optional<HorizonBuildResult> HorizonWorker::poll(){
 std::lock_guard lock(state->mutex);if(!state->ready)return {};
 auto result=std::move(state->results[state->resultHead]);state->results[state->resultHead].reset();state->resultHead=(state->resultHead+1)%8;--state->ready;--state->count;return result;
}
std::size_t HorizonWorker::outstanding()const{std::lock_guard lock(state->mutex);return state->count;}
std::size_t HorizonWorker::discardBefore(std::uint64_t revision){
 std::lock_guard lock(state->mutex);std::size_t dropped=0,n=0;
 std::array<std::optional<HorizonBuildRequest>,8> queue;
 for(std::size_t i=0;i<state->queued;++i){auto& q=state->queue[(state->head+i)%8];if(q->revision<revision)++dropped;else queue[n++]=std::move(q);}
 state->queue=std::move(queue);state->head=0;state->queued=n;n=0;
 std::array<std::optional<HorizonBuildResult>,8> results;
 for(std::size_t i=0;i<state->ready;++i){auto& q=state->results[(state->resultHead+i)%8];if(q->revision<revision)++dropped;else results[n++]=std::move(q);}
 state->results=std::move(results);state->resultHead=0;state->ready=n;state->count-=dropped;return dropped;
}
namespace {
template<class T> bool compatible(const T& q,const HorizonCache& c,const TerrainRegionSet* owner){
 return q.exactVoxels==c.exactVoxels&&q.owner==owner&&q.editRevision==c.editRevision&&q.volume==c.volumeMode&&q.settings.seed==c.settings.seed&&q.settings.profile==c.settings.profile&&q.settings.minimumSurfaceY==c.settings.minimumSurfaceY&&q.settings.maximumSurfaceY==c.settings.maximumSurfaceY;
}
}
bool horizonResultCompatible(const HorizonBuildResult& q,const HorizonCache& c,const TerrainRegionSet* owner){return compatible(q,c,owner);}
std::size_t HorizonWorker::discardIncompatible(const HorizonCache& c,const TerrainRegionSet* owner){
 std::lock_guard lock(state->mutex);std::size_t dropped=0,n=0;
 std::array<std::optional<HorizonBuildRequest>,8> queue;
 for(std::size_t i=0;i<state->queued;++i){auto& q=state->queue[(state->head+i)%8];if(!compatible(*q,c,owner))++dropped;else queue[n++]=std::move(q);}
 state->queue=std::move(queue);state->head=0;state->queued=n;n=0;
 std::array<std::optional<HorizonBuildResult>,8> results;
 for(std::size_t i=0;i<state->ready;++i){auto& q=state->results[(state->resultHead+i)%8];if(!compatible(*q,c,owner))++dropped;else results[n++]=std::move(q);}
 state->results=std::move(results);state->resultHead=0;state->ready=n;state->count-=dropped;return dropped;
}
std::set<HorizonKey> HorizonWorker::pendingKeys()const{
 std::lock_guard lock(state->mutex);std::set<HorizonKey> keys;keys.insert(state->activeKeys.begin(),state->activeKeys.end());
 for(std::size_t i=0;i<state->queued;++i)keys.insert(state->queue[(state->head+i)%8]->key);
 for(std::size_t i=0;i<state->ready;++i)keys.insert(state->results[(state->resultHead+i)%8]->key);
 return keys;
}
std::shared_ptr<const TerrainRegionSet> snapshotHorizonSource(const TerrainRegionSet& source,HorizonKey key,bool retainEmpty){
 std::shared_ptr<TerrainRegionSet> snapshot;
 const auto minX=std::int64_t(key[0])*16-4,maxX=std::int64_t(key[0])*16+19,minZ=std::int64_t(key[1])*16-4,maxZ=std::int64_t(key[1])*16+19;
 const auto divide=[](std::int64_t v){auto q=v/32;if(v%32<0)--q;return int(q);};
 const int firstX=divide(minX),lastX=divide(maxX),firstZ=divide(minZ),lastZ=divide(maxZ);
 for(const auto* map:{&source.active.regions,&source.inactive}){
  for(auto it=map->lower_bound({firstX,INT32_MIN,INT32_MIN});it!=map->end()&&it->first[0]<=lastX;++it){
   const auto& address=it->first;if(address[2]<firstZ||address[2]>lastZ)continue;
   if(!snapshot)snapshot=std::make_shared<TerrainRegionSet>(source.settings);
   if(map==&source.active.regions)snapshot->active.regions.emplace(address,it->second);else snapshot->inactive.emplace(address,it->second);
  }
 }
 if(!snapshot&&retainEmpty)snapshot=std::make_shared<TerrainRegionSet>(source.settings);
 return snapshot;
}
