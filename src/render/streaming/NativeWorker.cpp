// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "NativeWorker.hpp"
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
struct NativeWorker::State {
 mutable std::mutex mutex;std::condition_variable wake;
 bool stop=false,busy=false;std::optional<NativeBuildRequest> request;
 std::optional<NativeBuildResult> result;std::thread thread;
 State():thread([this]{run();}){}
 ~State(){{std::lock_guard lock(mutex);stop=true;}wake.notify_one();thread.join();}
 void run(){for(;;){
  std::unique_lock lock(mutex);wake.wait(lock,[&]{return stop||request.has_value();});if(stop)return;
  auto job=std::move(*request);request.reset();lock.unlock();
  NativeBuildResult next;next.column=job.column;next.revision=job.revision;
  const auto start=std::chrono::steady_clock::now();
  try{next.cache=std::move(job.cache);next.cache.verticalBatching=true;Chunk chunk;
   next.ready=readTerrainVisualChunk(*job.source,{job.column[0],0,job.column[1]},chunk,&next.cache);
   if(next.ready&&job.meshes){
    next.slices.resize(33);
    for(int i=0;i<33;++i){auto& slice=next.slices[i];const GridPosition key{job.column[0],i-16,job.column[1]};
     slice.opaque=buildTerrainVisualMesh(*job.source,key,&next.cache);
     slice.fluid=buildFluidSurface(*job.source,key,&next.cache);
     if(slice.opaque.status!=SurfaceStatus::Ready||slice.opaque.missingNeighborFaces||!slice.fluid.ready){next.ready=false;break;}
    }
   }
  }catch(...){next.ready=false;}
  next.milliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
  lock.lock();result.emplace(std::move(next));
 }}
};
NativeWorker::NativeWorker():state(std::make_unique<State>()){}
NativeWorker::~NativeWorker()=default;
bool NativeWorker::submit(NativeBuildRequest job){
 if(!job.source||!validTerrainSettings(job.source->settings)||!hasSignedTerrain(job.source->settings.profile))return false;
 for(int v:job.column)if(v<=INT32_MIN/16||v>=INT32_MAX/16)return false;
 std::lock_guard lock(state->mutex);if(state->stop||state->busy)return false;
 state->busy=true;state->request.emplace(std::move(job));state->wake.notify_one();return true;
}
std::optional<NativeBuildResult> NativeWorker::poll(){
 std::lock_guard lock(state->mutex);if(!state->result)return {};
 auto next=std::move(state->result);state->result.reset();state->busy=false;return next;
}
bool NativeWorker::outstanding() const {std::lock_guard lock(state->mutex);return state->busy;}
