// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "terrain/Ore.hpp"
#include "Sampler.hpp"
#include "terrain/GeologyFields.hpp"
#include "terrain/NoiseFields.hpp"
#include <algorithm>
#include <cmath>
namespace studio {
static Column groundColumn(const Recipe &r, int x, int z) {
    const int shift = (gradientNoise2D(r.seed ^ 0xb91u, x, z, 120) - 32768) * r.bend / 32768;
    const int cross = r.schema>=3 ? (gradientNoise2D(r.seed ^ 0x6a1u, x, z, 210) - 32768) * r.bend / 65536 : 0;
    const auto f = sampleGeologyFields(r.seed, x + cross, z + (r.schema>=3?shift/2:shift), true, r.schema>=3, r.schema>=4, r.schema>=4, r.schema>=4?&r.springs:nullptr);
    auto climate = [](int value) { return std::clamp(value, 0, 255); };
    const int heat = climate(f.temperature + r.temperature);
    const int humidity = climate(f.moisture + r.moisture);
    const int inland = climate(gradientNoise2D(r.seed ^ 0x9eb3u, x, z, 450) / 256 + r.continental);
    const int valley = climate(272 - 5 * std::min(f.riverDistance, f.basinDistance) + humidity / 3);
    const int peak = climate(f.highlandWeight + (inland - 128) / 2 + (128 - heat) / 2);
    std::array<int, 3> weights = {1 + (255 - peak) * (255 - valley), 1 + 255 * valley,
                                  1 + peak * (255 - valley)};
    int total = 0, lift = 0, soil = 0;
    for (int i = 0; i < 3; ++i) {
        if (!r.zones[i].enabled)
            weights[i] = 0;
        total += weights[i];
        soil += weights[i] * r.zones[i].soil;
        lift += weights[i] * r.zones[i].lift;
    }
    const int dominant = int(std::max_element(weights.begin(), weights.end()) - weights.begin());
    int sum = 0;
    for (auto &o : r.surface)
        if (o.enabled)
            sum += (gradientNoise2D(r.seed ^ (o.id * 0x9e3779b9u), x, z, o.spacing) - 32768) * o.amplitude;
    // Grade the bed into a dry rim before fading into the regional relief.
    const int d = std::min(f.riverDistance, f.basinDistance - r.lake);
    const int w = r.width;
    const int bank = std::clamp(d - 4, 0, 32);
    int y = f.height + lift / std::max(total, 1) +
            ((f.height - 12) * (r.relief - 100) / 100 + sum / 32768) * bank / 32;
    // Three signed control points define a piecewise linear elevation remap.
    const int band = std::clamp(y, 0, 160), left = std::min(1, band / 80), t = band - 80 * left;
    y += (r.curve[left] * (80 - t) + r.curve[left + 1] * t) / 80;
    // Approximate fluvial incision with a ridged tributary field weighted by moisture.
    if (r.erosion) {
        const int flow = std::max(0, 16384 - std::abs(gradientNoise2D(r.seed ^ 0xa17u, x, z, 72) - 32768));
        const int loss = int(std::int64_t(flow) * flow * r.erosion * (humidity + 64) * 30 /
                             (16384LL * 16384 * 100 * 320));
        y -= loss;
    }
    if(r.schema>=4){
        // Preserve the coastal datum through the wet cross-section. Fade authored
        // relief back in over the dry banks, even at a rotated island boundary.
        const int edge=f.bankDistance+14-w;
        int blend=std::clamp(edge,0,32);
        if(f.ocean||f.wetRock||f.springVent||f.sourceZone)blend=0;
        // Fade authored erosion and uplift to zero at the actual warped shoreline.
        const int coast=std::clamp(f.coastDistance,0,80);
        blend=blend*coast*coast*(240-2*coast)/(80*80*80);
        int floor=f.height+(y-f.height)*blend/32;
        if(!f.ocean && !f.drainageCandidate && edge>=0){
            floor=std::max(floor,std::min(0,(96-f.coastDistance)/3));
            if(!f.sourceZone && edge<32 && r.springs.adaptive){
                const int shelf=f.waterY+1+edge/9;
                floor=std::max(floor,shelf-edge*edge*edge/800);
            }else if(!f.sourceZone && edge<4)floor=std::max(floor,f.waterY+1);
        }
        if(!f.sourceZone&&!f.ocean&&!f.wetRock&&!f.springVent && edge<0)
            floor=std::min(floor,f.waterY-std::max(1,r.depth+std::min(0,-edge-3)));
        if(!f.sourceZone&&f.drainageCandidate&&!f.ocean&&!f.wetRock&&!f.springVent)
            floor=std::min(floor,f.waterY-std::max(1,r.depth));
        floor=std::clamp(floor,-220,230);
        int top=geologyWaterHeight(f,floor);
        if(edge<0&&!f.springVent&&!f.sourceZone)top=std::max(top,f.waterY);
        Column c{floor,top,sum/32768,f.highlandWeight,(soil+total/2)/std::max(total,1),
                 heat,humidity,inland,dominant,weights};
        c.sealY=f.sealY;
        if(!f.ocean && edge>=0 && edge<3)c.sealY=std::min(c.sealY,f.waterY-r.depth-3);
        c.fallBase=f.fallBase;
        c.recess=f.recess;
        c.lake=f.lake;
        c.fractured=f.fractured;
        c.vent=f.springVent;
        c.bar=f.bar;
        c.branch=f.branch;
        c.seep=f.seep;
        c.inlet=f.inlet;
        if(f.sourceZone && r.springs.groundwater)c.recharge=f.recharge;
        c.perched=f.perched;
        c.aquiferTop=f.aquiferTop;
        c.aquiferBottom=f.aquiferBottom;
        c.wetRock=f.wetRock;
        return c;
    }
    const int bed = f.waterY - r.depth;
    const int distance = std::max(0, d);
    if (r.schema >= 3 && distance <= w) {
        // The thalweg and both banks share one local water datum.
        const int t = distance * 256 / w;
        const int blend = t * t * (768 - 2 * t) / 65536;
        y = bed + ((r.depth + 2) * blend + 128) / 256;
    } else if (r.schema >= 3) {
        // Blend the dry shoulder into the relief with zero derivative at both ends.
        const int crest = f.waterY + 2;
        const int edge = crest;
        const int span = std::clamp(32 + std::abs(y - crest), 32, 64);
        const int t = std::min(256, (distance - w) * 256 / span);
        const int blend = t * t * (768 - 2 * t) / 65536;
        y = edge + (y - edge) * blend / 256;
    } else if (distance < w + 14) {
        const int crest = f.waterY + 2;
        int grade = bed + (distance * distance * (r.depth + 2)) / (w * w);
        if (distance <= w) {
            // A high bank can displace water. The center follows the drainage datum.
            y = std::max(grade, bed + (y - bed) * distance / w);
        } else {
            const int skirt = crest - (distance - w) / 5;
            y = std::max(y, skirt);
        }
    }
    y = std::clamp(y, -220, 230);
    return {y,
            d <= w ? std::max(y, f.waterY) : y,
            sum / 32768,
            f.highlandWeight,
            (soil + total / 2) / std::max(total, 1),
            heat,
            humidity,
            inland,
            dominant,
            weights};
}
Column column(const Recipe &r, int x, int z) {
    Column c=groundColumn(r,x,z);
    if(r.schema>=3){
        c.oak=sampleOak(r.seed,x,z,[&](int rx,int rz,unsigned roll,int& root){
            const auto site=groundColumn(r,rx,rz);
            int sum=0,trees=0;
            for(int i=0;i<3;++i){
                trees+=site.weights[i]*r.zones[i].canopy;
                sum+=site.weights[i];
            }
            root=site.height;
            return int(roll)*sum<trees && cell(r,site,rx,root,rz)==BlockType::Grass;
        });
    }
    return c;
}
// Each species gets an independent candidate in every 8-cube. Resolve
// overlaps rare-first. The authored count is a target per 32-cube.
static BlockType deposit(const Habitat& h,unsigned seed,int x,int y,int z){
    if(!h.ores||y<=-254)return BlockType::Stone;
    const auto mix=[](unsigned n){n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16);};
    unsigned base=seed^mix(unsigned(x)>>3)^mix((unsigned(y)>>3)+913u)^mix((unsigned(z)>>3)+8171u);
    for(int i=7;i>=0;--i){
        const auto& d=h.deposits[i];
        if(!d.enabled||y<d.low||y>d.high)continue;
        unsigned roll=mix(base+unsigned(i)*0x9e3779b9u);
        if(int(roll&63)>=d.veins)continue;
        int a=(x&7)-3-int((roll>>6)&1), b=(y&7)-3-int((roll>>7)&1), c=(z&7)-3-int((roll>>8)&1);
        if(roll&512)std::swap(a,c);
        int slope=2*b+((roll&1024)?a:-a);
        if(a*a+4*c*c+slope*slope>d.size*d.size)continue;
        if(int(mix(roll^unsigned((x&7)+8*(y&7)+64*(z&7)))%100)<d.fill)
            return BlockType(int(BlockType::CoalOre)+i);
    }
    return BlockType::Stone;
}
BlockType cell(const Recipe &r, Column c, int x, int y, int z) {
    if (y > 256 || y < -256)
        return BlockType::Air;
    if(c.fallBase!=-300 && y>c.fallBase && y<c.water)return BlockType::WaterFalling;
    if(c.recess!=-300 && y>=c.recess && y<=c.height-2)return BlockType::Air;
    if (y > c.height)
        return y <= c.water ? BlockType::Water : c.oak.at(y);
    const int d = c.height - y;
    if(c.perched && y==c.aquiferBottom-1)return BlockType::MossyStone;
    if(y<=c.aquiferTop && y>=c.aquiferBottom)return BlockType::Water;
    if(c.vent && d<=5){
        if(d==2)return BlockType::Air;
        if(d==3||d==4)return BlockType::Water;
        return BlockType::MossyStone;
    }
    if(c.wetRock && d<=2)return d==0?BlockType::MossyStone:BlockType::Stone;
    // Let density reach the dry flanks of ridges without puncturing the surface or the river bed.
    const int reach =
        (r.arch && c.height == c.water && c.height > 38) ? std::min(100, r.arch * (c.height - 38) / 50) : 0;
    const int roof = std::max(1, r.roof - (r.roof - 1) * reach / 100);
    if (d >= roof && y > -256 && y < c.sealY) {
        int density = 0;
        for (auto &o : r.caves)
            if (o.enabled && o.amplitude)
                density +=
                    (gradientNoise3D(r.seed ^ 0x4356u ^ (o.id * 0x9e3779b9u), x, y, z, o.spacing) - 32768) *
                    o.amplitude;
        const int tunnel = reach * std::max(0, 32 - d) / 200;
        if (density > std::max(0, r.threshold - tunnel) * 32768)
            return BlockType::Air;
    }
    if(r.schema>=4 && d>=std::max(c.soil,9))return deposit(r.zones[c.zone],r.seed,x,y,z);
    if (d >= c.soil)
        return embeddedOre(BlockType::Stone, r.seed, x, y, z, c.height);
    if(c.bar && d<2+c.bar/2)
        return c.bar>=3 && gradientNoise2D(r.seed^0xe3175u,x,z,36)>36000?BlockType::Gravel:BlockType::Sand;
    if (c.water > c.height)
        return BlockType::Sand;
    const int seam = (gradientNoise2D(r.seed ^ 0xe86u, x, z, 28) - 32768) / 3000;
    if (c.height >= r.rock + seam)
        return BlockType::Stone;
    if (d == 0 && c.height >= r.rock + seam - 3)
        return BlockType::Gravel;
    return d ? BlockType::Dirt : BlockType::Grass;
}
int plantKind(const Recipe &r, Column c, int x, int z) {
    if (cell(r, c, x, c.height, z) != BlockType::Grass)
        return -1;
    unsigned hash = r.seed ^ std::uint32_t(x) * 0x9e3779b9u ^ std::uint32_t(z) * 0x85ebca6bu;
    hash ^= hash >> 16;
    hash *= 0x7feb352du;
    hash ^= hash >> 15;
    hash *= 0x846ca68bu;
    hash ^= hash >> 16;
    int total = 0, ground = 0, trees = 0;
    for (int i = 0; i < 3; i++) {
        total += c.weights[i];
        ground += r.zones[i].cover * c.weights[i];
        trees += r.zones[i].canopy * c.weights[i];
    }
    if (!total)
        return -1;
    if (r.schema<3 && int(hash % 500) < trees / total)
        return 5;
    if (int((hash >> 10) % 100) >= ground / total)
        return -1;
    return (hash >> 20) % 8 < 5 ? 0 : (hash >> 24) % 4 + 1;
}
} // namespace studio
