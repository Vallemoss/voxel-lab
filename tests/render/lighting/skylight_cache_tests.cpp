// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "TestHarness.hpp"
#include "render/lighting/SkylightCache.hpp"
#include <cassert>
#include <climits>
namespace {int run(){
 const LightRead read=[](GridPosition p){return BlockQuery{BlockQueryStatus::Available,p.y==4&&(p.x!=0||p.z!=0)?BlockType::Stone:BlockType::Air};};
 const SkyRead sky=[](int x,int z){return x==0&&z==0?INT_MIN:4;};
 auto field=buildLightVolume({-16,-16,-16},read,sky);
 SkylightCache cache;cache.publish(field);
 const auto lit=cache.sample({4,2,0});assert(lit&&*lit>0&&*lit<15);
 auto away=buildLightVolume({8,-16,-16},read,sky);cache.publish(away);
 assert(cache.sample({4,2,0})==lit);
 cache.invalidate({0,4,0});assert(!cache.sample({4,2,0}));
 auto closed=buildLightVolume({-16,-16,-16},[](GridPosition p){return BlockQuery{BlockQueryStatus::Available,p.y==4?BlockType::Stone:BlockType::Air};},[](int,int){return 4;});
 cache.publish(closed);assert(cache.sample({4,2,0})==0);
 SkylightCache bounded(2);bounded.publish(field);bounded.publish(away);assert(bounded.pages.size()==2);
 cache.clear();assert(cache.pages.empty()&&!cache.sample({0,0,0}));return 0;
}const bool registered=test_harness::add("world_anchored_sky_survives_camera_retreat_and_invalidates_closed_shafts",run);}
