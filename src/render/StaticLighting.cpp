// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "StaticLighting.hpp"
#include "Renderer.hpp"
#include "SceneSpace.hpp"
#include <algorithm>
#include <chrono>
#include <climits>
#include <cmath>
#include <queue>
#include <tuple>
namespace {
using Clock=std::chrono::steady_clock;
double elapsed(Clock::time_point start){return std::chrono::duration<double,std::milli>(Clock::now()-start).count();}
bool same(const TerrainSettings& a,const TerrainSettings& b){return a.seed==b.seed&&a.profile==b.profile&&a.minimumSurfaceY==b.minimumSurfaceY&&a.maximumSurfaceY==b.maximumSurfaceY;}
ChunkKey key(GridPosition p){return {p.x,p.y,p.z};}
double distance(GridPosition p,const std::array<double,3>& eye){return std::sqrt(std::pow(p.x-eye[0],2)+std::pow(p.y-eye[1],2)+std::pow(p.z-eye[2],2));}
// The odd 69-wide R16UI index has 138-byte rows; default alignment4
// would pad each row and read beyond the tightly packed CPU vector.
struct PackedUpload {
 static constexpr std::array<GLenum,6> names{GL_UNPACK_ALIGNMENT,GL_UNPACK_ROW_LENGTH,GL_UNPACK_IMAGE_HEIGHT,GL_UNPACK_SKIP_PIXELS,GL_UNPACK_SKIP_ROWS,GL_UNPACK_SKIP_IMAGES};
 std::array<GLint,6> previous{};
 PackedUpload(){for(std::size_t i=0;i<names.size();++i){glGetIntegerv(names[i],&previous[i]);glPixelStorei(names[i],i==0?1:0);}}
 ~PackedUpload(){for(std::size_t i=0;i<names.size();++i)glPixelStorei(names[i],previous[i]);}
};
void parameters(GLenum target){glTexParameteri(target,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(target,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexParameteri(target,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(target,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);}
}
void StaticLighting::touch(const LightVolume& field){
 const auto first=splitBlockPosition(field.minimum).chunk,last=splitBlockPosition({field.minimum.x+32,field.minimum.y+32,field.minimum.z+32}).chunk;
 for(int z=first.z;z<=last.z;++z)for(int y=first.y;y<=last.y;++y)for(int x=first.x;x<=last.x;++x){const ChunkKey k{x,y,z};dirtyPages.insert(k);if(auto it=pages.find(k);it!=pages.end())it->second.ready=false;}
 mappingDirty=true;
}
void StaticLighting::invalidate(GridPosition p){
 for(auto d:{GridPosition{},GridPosition{1,0,0},GridPosition{-1,0,0},GridPosition{0,1,0},GridPosition{0,-1,0},GridPosition{0,0,1},GridPosition{0,0,-1}}){const long long x=static_cast<long long>(p.x)+d.x,y=static_cast<long long>(p.y)+d.y,z=static_cast<long long>(p.z)+d.z;if(x<INT_MIN||x>INT_MAX||y<INT_MIN||y>INT_MAX||z<INT_MIN||z>INT_MAX)continue;editedRegions.insert(key(splitChunkPosition(splitBlockPosition({int(x),int(y),int(z)}).chunk).region));}
 for(auto& [k,source]:sources){(void)k;const auto a=source.torch.position;if(std::abs(static_cast<long long>(p.x)-a.x)<=16&&std::abs(static_cast<long long>(p.y)-a.y)<=16&&std::abs(static_cast<long long>(p.z)-a.z)<=16&&source.field){touch(*source.field);source.field.reset();}}
}
bool StaticLighting::initializeTextures(){
 if(pageTexture)return true;
 PackedUpload packed;
 GLint layers=0;glGetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS,&layers);pageCapacity=std::min(int(requestedPageLimit),layers);if(pageCapacity<1)return false;
 glGenTextures(1,&pageTexture);glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_2D_ARRAY,pageTexture);parameters(GL_TEXTURE_2D_ARRAY);glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,16,256,pageCapacity,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
 glGenTextures(1,&indexTexture);glActiveTexture(GL_TEXTURE6);glBindTexture(GL_TEXTURE_3D,indexTexture);parameters(GL_TEXTURE_3D);glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_WRAP_R,GL_CLAMP_TO_EDGE);
 std::vector<std::uint16_t> index(StaticLightIndexSide*StaticLightIndexSide*StaticLightIndexSide);glTexImage3D(GL_TEXTURE_3D,0,GL_R16UI,StaticLightIndexSide,StaticLightIndexSide,StaticLightIndexSide,0,GL_RED_INTEGER,GL_UNSIGNED_SHORT,index.data());glActiveTexture(GL_TEXTURE0);return glGetError()==GL_NO_ERROR;
}
bool StaticLighting::update(RendererState& r,const World& world,const TerrainRegionSet* terrain,std::array<double,3> eye,std::size_t budget,double milliseconds){
 for(double p:eye)if(!std::isfinite(p)||p<INT_MIN+1024.||p>INT_MAX-1024.)return false;
 if(budget>StaticLightSourceLimit||!std::isfinite(milliseconds)||milliseconds<0)return false;
 const auto start=Clock::now();stats.discoveryMilliseconds=stats.buildMilliseconds=stats.pageMilliseconds=0;stats.scannedCells=stats.composedCells=0;
 const auto currentSettings=terrain?terrain->settings:TerrainSettings{};
 const auto chunk=key(splitBlockPosition({int(std::floor(eye[0]+.5)),int(std::floor(eye[1]+.5)),int(std::floor(eye[2]+.5))}).chunk);
 const bool moved=!eyeChunk||*eyeChunk!=chunk;
 if(resetNeeded||worldIdentity!=&world||sourceIdentity!=terrain||!settings||!same(*settings,currentSettings)){
  catalog.clear();sources.clear();pages.clear();selected.clear();dirtyPages.clear();eyeChunk.reset();mappingDirty=true;resetNeeded=false;++sceneRevision;
  worldIdentity=&world;sourceIdentity=terrain;settings=currentSettings;
 }
 if(!initializeTextures())return false;
 bool catalogChanged=false;std::set<RegionKey> present;
 const auto scan=[&](const auto& regions){for(const auto& [regionKey,region]:regions){
  present.insert(regionKey);auto it=catalog.find(regionKey);
  if(it!=catalog.end()&&it->second.identity==&region&&!editedRegions.contains(regionKey)&&(!moved||it->second.count<=StaticLightSourceLimit))continue;
  Catalog next;next.identity=&region;
  using Candidate=std::tuple<double,ChunkKey,BlockType>;std::priority_queue<Candidate> nearest;
  for(int cy=0;cy<2;++cy)for(int cz=0;cz<2;++cz)for(int cx=0;cx<2;++cx){const auto& c=region.chunks[cx+2*(cz+2*cy)];stats.scannedCells+=c.blocks.size();
   for(int i=0;i<int(c.blocks.size());++i)if(isTorch(c.blocks[i])){
    GridPosition p{region.position.x*32+cx*16+i%16,region.position.y*32+cy*16+i/256,region.position.z*32+cz*16+(i/16)%16};
    const auto support=torchSupport(c.blocks[i]);const long long sx=static_cast<long long>(p.x)+support.x,sy=static_cast<long long>(p.y)+support.y,sz=static_cast<long long>(p.z)+support.z;
    if(sx<INT_MIN||sx>INT_MAX||sy<INT_MIN||sy>INT_MAX||sz<INT_MIN||sz>INT_MAX){++next.unsupported;continue;}
    auto q=queryBlock(world,int(sx),int(sy),int(sz));
    if(q.status!=BlockQueryStatus::Available&&terrain){const auto rk=key(splitChunkPosition(splitBlockPosition({int(sx),int(sy),int(sz)}).chunk).region);auto stored=terrain->inactive.find(rk);if(stored!=terrain->inactive.end())q={BlockQueryStatus::Available,getRegionBlock(stored->second,int(sx),int(sy),int(sz))};else{BlockType t;if(sampleTerrainBlock(terrain->settings,{int(sx),int(sy),int(sz)},t))q={BlockQueryStatus::Available,t};}}
    if(q.status!=BlockQueryStatus::Available||!isOpaqueFullCube(q.type)){++next.unsupported;continue;}++next.count;
    double rank=distance(p,eye);if(sources.contains(key(p)))rank=std::max(0.,rank-8.);
    nearest.emplace(rank,key(p),c.blocks[i]);if(nearest.size()>StaticLightSourceLimit)nearest.pop();
   }
  }
  while(!nearest.empty()){const auto& [rank,p,type]=nearest.top();(void)rank;next.torches.push_back({{p[0],p[1],p[2]},type});nearest.pop();}
  catalog.insert_or_assign(regionKey,std::move(next));catalogChanged=true;
 }};
 scan(world.regions);if(terrain)scan(terrain->inactive);
 for(auto it=catalog.begin();it!=catalog.end();)if(!present.contains(it->first)){it=catalog.erase(it);catalogChanged=true;}else ++it;
 editedRegions.clear();stats.knownSources=stats.catalogCandidates=stats.catalogDrops=stats.unsupportedSources=0;for(const auto& [k,c]:catalog){(void)k;stats.knownSources+=c.count;stats.catalogCandidates+=c.torches.size();stats.catalogDrops+=c.count-c.torches.size();stats.unsupportedSources+=c.unsupported;}
 if(catalogChanged||moved||!eyeChunk){
  std::vector<TorchInstance> candidates;stats.outsideWindow=0;
  for(const auto& [k,c]:catalog){(void)k;for(auto t:c.torches){const auto p=t.position,cc=splitBlockPosition(p).chunk;
   if(p.x<INT_MIN+16||p.x>INT_MAX-16||p.y<INT_MIN+16||p.y>INT_MAX-16||p.z<INT_MIN+16||p.z>INT_MAX-16||std::abs(static_cast<long long>(cc.x)-chunk[0])>32||std::abs(static_cast<long long>(cc.y)-chunk[1])>32||std::abs(static_cast<long long>(cc.z)-chunk[2])>32){++stats.outsideWindow;continue;}
   candidates.push_back(t);
  }}
  auto rank=[&](TorchInstance t){return std::max(0.,distance(t.position,eye)-(sources.contains(key(t.position))?8.:0.));};
  std::sort(candidates.begin(),candidates.end(),[&](auto a,auto b){return std::tuple{rank(a),key(a.position)}<std::tuple{rank(b),key(b.position)};});
  stats.sourceOverflow=candidates.size()>StaticLightSourceLimit?candidates.size()-StaticLightSourceLimit:0;
  if(candidates.size()>StaticLightSourceLimit)candidates.resize(StaticLightSourceLimit);
  std::set<ChunkKey> wanted;for(auto t:candidates)wanted.insert(key(t.position));
  for(auto it=sources.begin();it!=sources.end();)if(!wanted.contains(it->first)){if(it->second.field)touch(*it->second.field);it=sources.erase(it);++stats.sourceEvictions;}else ++it;
  for(auto t:candidates){auto [it,inserted]=sources.try_emplace(key(t.position),Source{t,{},{}});if(!inserted&&it->second.torch.type!=t.type){if(it->second.field)touch(*it->second.field);it->second={t,{},{}};}}
  std::sort(candidates.begin(),candidates.end(),[](auto a,auto b){return key(a.position)<key(b.position);});
  const bool changed=selected.size()!=candidates.size()||!std::equal(selected.begin(),selected.end(),candidates.begin(),[](auto a,auto b){return samePosition(a.position,b.position)&&a.type==b.type;});
  selected=std::move(candidates);if(changed)++sceneRevision;
 }
 stats.discoveryMilliseconds=elapsed(start);stats.selectedSources=sources.size();
 const auto buildStart=Clock::now();std::size_t built=0;
 std::vector<Source*> pending;for(auto& [k,s]:sources)if(!s.field){(void)k;pending.push_back(&s);}
 std::sort(pending.begin(),pending.end(),[&](auto a,auto b){return distance(a->torch.position,eye)<distance(b->torch.position,eye);});
 for(auto* source:pending){if(built>=budget||(built&&milliseconds>0&&elapsed(buildStart)>=milliseconds))break;
  const auto anchor=source->torch.position;std::map<ChunkKey,Chunk> chunks;std::set<ChunkKey> unavailable;
  const LightRead read=[&](GridPosition p){BlockQuery q;
   if(!terrain)q=queryBlock(world,p.x,p.y,p.z);
   else{const auto a=splitBlockPosition(p);const auto k=key(a.chunk);auto it=chunks.find(k);if(it==chunks.end()){if(unavailable.contains(k))return BlockQuery{};Chunk c;if(!readTerrainVisualChunk(*terrain,a.chunk,c)){unavailable.insert(k);return BlockQuery{};}it=chunks.emplace(k,std::move(c)).first;}q={BlockQueryStatus::Available,getChunkBlock(it->second,a.local.x,a.local.y,a.local.z)};}
   if((isTorch(q.type)&&!samePosition(p,anchor))||q.type==BlockType::Lava)q.type=BlockType::Air;
   return q;
  };
  source->field=buildLightVolume({anchor.x-16,anchor.y-16,anchor.z-16},read,[](int,int){return INT_MAX;});source->pageKeys.clear();const auto& f=*source->field;
  for(int z=0;z<33;++z)for(int y=0;y<33;++y)for(int x=0;x<33;++x){const auto& v=f.cells[x+33*(y+33*z)];if(v[1]||v[2]||v[3]){
    // Every trilinear tap needs known occupancy, including zero-light Air on
    // either side of signed brick seams. Preserve a one-cell halo.
    const auto first=splitBlockPosition({f.minimum.x+x-1,f.minimum.y+y-1,f.minimum.z+z-1}).chunk;
    const auto last=splitBlockPosition({f.minimum.x+x+1,f.minimum.y+y+1,f.minimum.z+z+1}).chunk;
    for(int zz=first.z;zz<=last.z;++zz)for(int yy=first.y;yy<=last.y;++yy)for(int xx=first.x;xx<=last.x;++xx)source->pageKeys.insert({xx,yy,zz});
   }}
  touch(*source->field);++built;++stats.sourceBuilds;
 }
 stats.pendingSources=pending.size()-built;stats.buildMilliseconds=elapsed(buildStart);
 const auto pageStart=Clock::now();
 if(mappingDirty||moved||!dirtyPages.empty()){
  PackedUpload packed;
  std::set<ChunkKey> desired;
  for(const auto& [k,source]:sources)if(source.field){(void)k;desired.insert(source.pageKeys.begin(),source.pageKeys.end());}
  std::vector<ChunkKey> ordered(desired.begin(),desired.end());
  const auto rank=[&](ChunkKey k){return std::max(0.,distance({k[0]*16+8,k[1]*16+8,k[2]*16+8},eye)-(pages.contains(k)?16.:0.));};
  std::sort(ordered.begin(),ordered.end(),[&](auto a,auto b){return std::tuple{rank(a),a}<std::tuple{rank(b),b};});stats.pageOverflow=ordered.size()>std::size_t(pageCapacity)?ordered.size()-pageCapacity:0;if(ordered.size()>std::size_t(pageCapacity))ordered.resize(pageCapacity);std::set<ChunkKey> keep(ordered.begin(),ordered.end());
  for(auto it=pages.begin();it!=pages.end();)if(!keep.contains(it->first)){it=pages.erase(it);++stats.pageEvictions;}else ++it;
  std::vector<bool> used(pageCapacity);for(auto& [k,p]:pages){(void)k;used[p.slot]=true;}
  for(auto k:ordered)if(!pages.contains(k)){const auto free=std::find(used.begin(),used.end(),false);const int slot=int(free-used.begin());used[slot]=true;auto [it,inserted]=pages.try_emplace(k);(void)inserted;it->second.slot=slot;dirtyPages.insert(k);}
  glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_2D_ARRAY,pageTexture);
  std::size_t composed=0;const auto composeStart=Clock::now();
  for(auto pending=dirtyPages.begin();pending!=dirtyPages.end();){const auto k=*pending;auto it=pages.find(k);if(it==pages.end()){pending=dirtyPages.erase(pending);continue;}
   if(composed>=32||(composed&&milliseconds>0&&elapsed(composeStart)>=milliseconds))break;
   auto& page=it->second;for(auto& v:page.cells)v={16,0,0,0};
   for(const auto& [sourceKey,source]:sources)if(source.field){(void)sourceKey;const auto& f=*source.field;
    if(k[0]*16>f.minimum.x+32||k[0]*16+15<f.minimum.x||k[1]*16>f.minimum.y+32||k[1]*16+15<f.minimum.y||k[2]*16>f.minimum.z+32||k[2]*16+15<f.minimum.z)continue;
    for(int z=0;z<16;++z)for(int y=0;y<16;++y)for(int x=0;x<16;++x){const GridPosition p{k[0]*16+x,k[1]*16+y,k[2]*16+z};const auto xx=static_cast<long long>(p.x)-f.minimum.x,yy=static_cast<long long>(p.y)-f.minimum.y,zz=static_cast<long long>(p.z)-f.minimum.z;if(xx<0||xx>=33||yy<0||yy>=33||zz<0||zz>=33)continue;
     const auto i=std::size_t(xx+33*(yy+33*zz));auto& v=page.cells[x+16*(y+16*z)];++stats.composedCells;v[0]=f.blocked[i]?16:0;for(int c=1;c<4;++c)v[c]=std::max(v[c],f.cells[i][c]);
    }
   }
   // Page texture uses x + 16*(y + 16*z), preserving world-axis ordering.
   glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,page.slot,16,256,1,GL_RGBA,GL_UNSIGNED_BYTE,page.cells.data());++stats.pageUploads;page.ready=true;++composed;pending=dirtyPages.erase(pending);
  }
  std::vector<std::uint16_t> index(StaticLightIndexSide*StaticLightIndexSide*StaticLightIndexSide);
  const ChunkKey minimum{chunk[0]-StaticLightIndexSide/2,chunk[1]-StaticLightIndexSide/2,chunk[2]-StaticLightIndexSide/2};
  for(const auto& [k,p]:pages){const int x=k[0]-minimum[0],y=k[1]-minimum[1],z=k[2]-minimum[2];if(p.ready&&x>=0&&x<StaticLightIndexSide&&y>=0&&y<StaticLightIndexSide&&z>=0&&z<StaticLightIndexSide)index[x+StaticLightIndexSide*(y+StaticLightIndexSide*z)]=std::uint16_t(p.slot+1);}
  glActiveTexture(GL_TEXTURE6);glBindTexture(GL_TEXTURE_3D,indexTexture);glTexSubImage3D(GL_TEXTURE_3D,0,0,0,0,StaticLightIndexSide,StaticLightIndexSide,StaticLightIndexSide,GL_RED_INTEGER,GL_UNSIGNED_SHORT,index.data());
  const auto m=worldToRenderPoint({minimum[0]*16.,minimum[1]*16.,minimum[2]*16.});r.staticLightMinimum={float(m[0]),float(m[1]),float(m[2])};mappingDirty=false;
 }
 eyeChunk=chunk;stats.pages=pages.size();stats.pendingPages=dirtyPages.size();stats.pageCapacity=pageCapacity;stats.cpuPayloadBytes=pages.size()*sizeof(Page);for(const auto& [k,s]:sources){(void)k;if(s.field)stats.cpuPayloadBytes+=s.field->cells.size()*sizeof(LightPixel)+s.field->blocked.size();}for(const auto& [k,c]:catalog){(void)k;stats.cpuPayloadBytes+=c.torches.size()*sizeof(TorchInstance);}stats.gpuPayloadBytes=std::size_t(pageCapacity)*ChunkCellCount*sizeof(LightPixel)+2*StaticLightIndexSide*StaticLightIndexSide*StaticLightIndexSide;stats.pageMilliseconds=elapsed(pageStart);
 r.staticLightPages=pageTexture;r.staticLightIndex=indexTexture;r.staticLightReady=!pages.empty();glActiveTexture(GL_TEXTURE0);return glGetError()==GL_NO_ERROR;
}
LightPixel StaticLighting::sample(GridPosition p)const{
 const auto a=splitBlockPosition(p);auto it=pages.find(key(a.chunk));if(it==pages.end()||!it->second.ready)return {};return it->second.cells[a.local.x+16*(a.local.y+16*a.local.z)];
}
void StaticLighting::release(){glDeleteTextures(1,&pageTexture);glDeleteTextures(1,&indexTexture);pageTexture=indexTexture=0;catalog.clear();sources.clear();pages.clear();selected.clear();dirtyPages.clear();editedRegions.clear();eyeChunk.reset();settings.reset();worldIdentity=nullptr;sourceIdentity=nullptr;resetNeeded=true;mappingDirty=true;stats={};}
