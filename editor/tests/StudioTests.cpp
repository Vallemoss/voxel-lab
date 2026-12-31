// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include "terrain/recipe/Recipe.hpp"
#include "terrain/CoastalChart.hpp"
#include "terrain/GeologyFields.hpp"
#include <fstream>
#include <iterator>
#include "terrain/recipe/Sampler.hpp"
#include <cassert>
#include <cstring>
#include <string_view>
#ifdef NDEBUG
#error "Studio tests require assertions"
#endif
#include "Preview.hpp"
#include "terrain/recipe/Study.hpp"
#include "terrain/TerrainChunk.hpp"
#include "Worker.hpp"
#include "History.hpp"
#include "Play.hpp"
using namespace studio;
int main() {
    Preview slice;
    slice.side=1;
    slice.blocks.resize(513,BlockType::Air);
    slice.columns.resize(1);
    slice.columns[0].height=0;
    slice.blocks[250]=slice.blocks[257]=BlockType::Water;
    slice.blocks[0]=BlockType::Stone;
    using Section=Preview::Section;
    assert(slice.section(0,-256,0)==Section::Rock);
    assert(slice.section(0,-6,0)==Section::Saturated);
    assert(slice.section(0,-7,0)==Section::Dry);
    assert(slice.section(0,1,0)==Section::SurfaceWater);
    assert(slice.section(0,256,0)==Section::Outside);
    assert(slice.section(-1,0,0)==Section::Outside);
    slice.columns[0].perched=true;
    assert(slice.section(0,-6,0)==Section::Perched);
    Preview locator;
    locator.side=4;
    locator.columns.resize(16);
    locator.columns[2].lake=locator.columns[13].lake=true;
    assert(locator.nextSection(Preview::Feature::Lake,0,1)==13);
    assert(locator.nextSection(Preview::Feature::Lake,0,-1)==13);
    assert(locator.nextSection(Preview::Feature::Lake,3,1)==2);
    assert(locator.nextSection(Preview::Feature::Seep,0,1)==-1);
    Recipe coast;
    coast.schema=4;
    coast.x=-97;
    coast.z=-1097;
    Recipe restored;
    assert(save("coast.vls",coast)&&load("coast.vls",restored)&&restored==coast);
    auto preview=generate(coast,false);
    assert(preview);
    Study coastalStudy{restored,coast.x,coast.z};
    for(int z=-6;z<=6;++z)for(int x=-6;x<=6;++x)
        for(int y=-20;y<80;++y)
            assert(preview->at(64+x,y,64+z)==coastalStudy.block(x,y,z));
    assert(column(coast,2047,0).water==0);
    // Reproduce the authored Vale das Nascentes coast without relying on a local file.
    Recipe shore;
    shore.schema=4;
    shore.relief=40;
    shore.bend=41;
    shore.depth=17;
    shore.threshold=42;
    shore.roof=18;
    shore.surface={{1,193,69},{2,372,43},{3,65,38}};
    shore.caves={{1,384,99},{2,12,66},{3,486,53}};
    shore.temperature=82;
    shore.moisture=94;
    shore.continental=9;
    shore.erosion=44;
    shore.rock=107;
    shore.arch=64;
    shore.lake=31;
    shore.width=9;
    shore.curve={4,-12,20};
    shore.zones[1].lift=6;
    shore.zones[2].lift=18;
    auto beach=generate(shore,false);
    assert(beach && beach->wet==8786);
    for(int z=0;z<127;++z)for(int x=0;x<127;++x){
        const int i=x+128*z;
        const auto& a=beach->columns[i];
        assert(a.height>=0 || a.water==0);
        for(int offset:{1,128}){
            const auto& b=beach->columns[i+offset];
            assert(std::abs(a.height-b.height)<=4);
            if((a.water>a.height)!=(b.water>b.height))
                assert(std::abs(a.height-b.height)<=2);
        }
    }
    // The same highland spillway can use a lake or a buried rock outlet.
    Recipe watershed=coast;
    watershed.springs.lakeChance=100;
    const auto lake=column(watershed,527,-303);
    assert(lake.lake && lake.water==43 && lake.height<lake.water);
    watershed.springs.lakeChance=0;
    assert(!column(watershed,527,-303).lake);
    assert(column(watershed,527,-286).vent);
    bool foundSeam=false;
    for(int z=-958;z<=-945;++z)for(int x=-471;x<=-465;++x){
        const auto seam=column(watershed,x,z);
        if(seam.aquiferTop==-300)continue;
        assert(seam.aquiferTop<seam.height);
        for(int y=seam.aquiferBottom;y<=seam.aquiferTop;++y)
            assert(isWater(cell(watershed,seam,x,y,z)));
        auto dry=watershed;
        dry.springs.groundwater=false;
        assert(column(dry,x,z).aquiferTop==-300);
        foundSeam=true;
    }
    assert(foundSeam);
    // A groundwater band can be thinner than the draft vertical stride.
    auto aquifer=watershed;
    aquifer.x=-468;
    aquifer.z=-948;
    auto draftAquifer=generate(aquifer,true);
    assert(draftAquifer);
    int covered=0, wrong=0;
    for(int i=0;i<draftAquifer->side*draftAquifer->side;++i){
        const auto& col=draftAquifer->columns[i];
        if(col.aquiferTop==-300)continue;
        ++covered;
        int x=i%draftAquifer->side,z=i/draftAquifer->side;
        for(int y=col.aquiferBottom-2;y<=col.aquiferTop+2;++y){
            auto expected=cell(aquifer,col,aquifer.x-64+x*4,y,aquifer.z-64+z*4);
            wrong+=draftAquifer->at(x,y,z)!=expected;
        }
    }
    assert(covered && !wrong);
    auto tuning=watershed;
    tuning.springs.rechargePercent=201;
    assert(!valid(tuning));
    tuning.springs.rechargePercent=0;
    tuning.springs.seeps=tuning.springs.joints=tuning.springs.perched=false;
    assert(save("ground.vls",tuning)&&load("ground.vls",restored)&&restored==tuning);
    // Missing optional records use the basin defaults. Malformed records must
    // leave the previous document untouched.
    std::ifstream saved("ground.vls");
    std::string text((std::istreambuf_iterator<char>(saved)),{});
    const auto offset=text.find("AQUIFER1");
    assert(offset!=std::string::npos);
    std::ofstream("legacy-water.vls")<<text.substr(0,offset);
    assert(load("legacy-water.vls",restored)&&restored==watershed);
    std::ofstream("broken-water.vls")<<text.substr(0,offset)<<"AQUIFER1 201 1 1 1\n";
    assert(!load("broken-water.vls",restored)&&restored==watershed);
    int differences=0;
    for(int z=-969;z<=-940;++z)for(int x=-480;x<=-456;++x){
        auto a=column(watershed,x,z), b=column(tuning,x,z);
        if(a.aquiferTop!=-300){
            assert(a.recharge>=0 && a.recharge<=255);
            if(b.aquiferTop!=-300)assert(b.recharge==0);
        }
        differences+=a.aquiferTop!=b.aquiferTop || a.aquiferBottom!=b.aquiferBottom;
    }
    assert(differences>0);
    Recipe springs=coast;
    springs.springs.shape=4;
    springs.springs.grade=75;
    springs.springs.lakeChance=101;
    assert(!valid(springs));
    springs.springs.lakeChance=85;
    springs.springs.groundwater=false;
    springs.springs.height=48;
    springs.springs.fallChance=100;
    springs.springs.sizes[0].weight=0;
    springs.springs.sizes[1].weight=0;
    assert(springs.springs.select(12)==2);
    for(const auto& [x,z]:{std::pair{-468,-926},std::pair{-428,-795}}){
        auto low=sampleGeologyFields(1337,x,z,true,true,true,true,&springs.springs);
        assert(low.sourceZone && !low.fallKind);
    }
    assert(save("springs.vls",springs)&&load("springs.vls",restored)&&restored==springs);
    // Exercise the authored presets at one eligible vent, independent of spawn.
    drainage::Network network(springs.seed);
    bool checked=false;
    for(int i=0;i<network.count&&!checked;++i){
        int z=network.streams[i].start;
        int x=int(std::round(network.center(i,z))),dx=0,dz=-1;
        for(unsigned j=0;j<network.rotation;++j){
            int t=x;x=-z;z=t;
            t=dx;dx=-dz;dz=t;
        }
        auto field=sampleGeologyFields(springs.seed,x+dx*6,z+dz*6,true,true,true,true,&springs.springs);
        if(!field.fallKind)continue;
        checked=true;
        springs.x=x;springs.z=z;
        for(int kind=1;kind<=4;++kind){
            springs.springs.shape=kind;
            assert(save("fall.vls",springs)&&load("fall.vls",restored)&&restored==springs);
            Study studyFall{restored,x,z};
            int rises=0;
            int previous=column(springs,x,z).water;
            for(int up=1;up<=16;++up){
                auto c=column(springs,x+dx*up,z+dz*up);
                assert(c.water>=previous);
                rises+=c.water>previous;
                for(int y=previous;y<=c.water;++y)
                    assert(isWater(studyFall.block(dx*up,y,dz*up)));
                previous=c.water;
            }
            assert(rises==(kind==3?3:1));
        }
        springs.springs.fallChance=0;
        assert(!sampleGeologyFields(springs.seed,x+dx*6,z+dz*6,true,true,true,true,&springs.springs).fallKind);
    }
    assert(checked);
    Recipe gold=coast;
    gold.caves.clear();
    for(auto& zone:gold.zones){
        for(auto& d:zone.deposits)d.enabled=false;
        zone.deposits[4]={-48,-33,64,4,100,true};
    }
    assert(save("gold.vls",gold)&&load("gold.vls",restored)&&gold==restored);
    int foundGold=0;
    for(int x=-16;x<16;++x){
        auto c=column(gold,x,0);
        for(int y=-60;y<0;++y){
            auto b=cell(gold,c,x,y,0);
            if(isOre(b)){
                assert(b==BlockType::GoldOre && y>=-48 && y<=-33);
                ++foundGold;
            }
        }
    }
    assert(foundGold);
    gold.zones[0].deposits[4].low=1;
    assert(!valid(gold));
    Recipe r;
    assert(valid(r));
    r.name = "Planície do Luar";
    assert(valid(r) && std::string_view(r.biomeId) == "valley-of-springs");
    auto bad = r;
    bad.name = "  ";
    assert(!valid(bad));
    bad = r;
    bad.x = -1000001;
    assert(!valid(bad));

    r.name = "Água \"Viva\"";
    r.seed = UINT32_MAX;
    Recipe copy;
    assert(save("test.vls", r) && load("test.vls", copy) && copy == r);
    bad = r;
    bad.caves.push_back(bad.caves.front());
    assert(!save("test.vls", bad));
    assert(load("test.vls", copy) && copy == r);
    std::ofstream("test.vls") << "VLS 2";
    assert(!load("test.vls", copy) && copy == r);
    assert(save("test.vls", r));
    std::ofstream("test.vls", std::ios::app) << "garbage";
    assert(!load("test.vls", copy) && copy == r);
    r = Recipe{};

    auto renamed = r;
    renamed.name = "Sunvale";
    auto flat = r;
    flat.surface.clear();
    flat.caves.clear();
    int changed = 0, holes = 0;
    for (int x = -32; x < 32; x++)
        for (int z = -12; z <= 12; z++) {
            auto c = column(r, x, z);
            assert(c == column(renamed, x, z));
            changed += c.height != column(flat, x, z).height;
            assert(cell(r, c, x, -256, z) == BlockType::Stone);
            for (int y = c.height - 32; y < c.height; ++y) {
                assert(isOpaqueFullCube(cell(flat, c, x, y, z)));
                if (cell(r, c, x, y, z) == BlockType::Air) {
                    ++holes;
                    assert(y <= c.height - r.roof);
                }
            }
        }
    assert(changed && holes);
    assert(!meshExactCells({}, {}).ready);
    auto quick = generate(r, true);
    assert(quick && quick->side == 32 && quick->geometry.indices.size() > 0);
    assert(quick->wet > 0 && quick->high > quick->low);
    assert(!generate(r, false, [] { return true; }));
    Worker worker;
    for (int i = 0; i < 35; ++i) {
        Recipe update = r;
        update.bend = i;
        worker.request(update, false);
    }
    Snapshot latest;
    auto noCaves = r;
    noCaves.caves.clear();
    assert(generate(noCaves, true)->blocks != quick->blocks);
    for (int i = 0; i < 500 && !latest; i++) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        latest = worker.take();
    }
    assert(latest && latest->recipe.bend == 34 && latest->step == 1);
    History history(r);
    for (int i = 1; i <= 3; i++)
        assert(history.record(preset(i)));
    Recipe edited;
    assert(history.undo(edited) && edited == preset(2));
    assert(history.redo(edited) && edited == preset(3));
    assert(history.undo(edited) && history.record(r) && !history.redo(edited));
    assert(!history.record(bad));

    Play play;
    assert(!play.enter(quick));
    auto full = generate(r);
    assert(full && full->step == 1 && full->wet > 0 && full->high > 90);
    assert(play.enter(full));
    assert(play.physics.flying);
    const auto start = play.body.feet;
    assert(play.fly(0, 0, 0, .1) && play.body.feet == start);
    for (int i = 0; i < 60; i++)
        assert(play.fly(0, 1, 0, 1. / 60));
    assert(std::abs(play.body.feet[1] - start[1] - 20) < 1e-6);
    for (int z = 0; z < 128; z += 15)
        for (int x = 0; x < 128; x += 16) {
            auto c = column(r, r.x + x - 64, r.z + z - 64);
            for (int y = -256; y <= 256; y++)
                assert(full->at(x, y, z) == cell(r, c, r.x + x - 64, y, r.z + z - 64));
        }
    auto ocean = std::make_shared<Preview>();
    ocean->columns.resize(128 * 128, {1, 5, 0, 0});
    assert(!play.enter(ocean));

    auto fixture = std::make_shared<Preview>();
    fixture->side = 128;
    fixture->columns.resize(128 * 128, {0, 0, 0, 0});
    fixture->blocks.resize(128 * 128 * 513);
    for (int z = 0; z < 128; z++)
        for (int x = 0; x < 128; x++) {
            fixture->blocks[x + 128 * (z + 128 * 256)] = BlockType::Stone;
        }
    assert(play.enter(fixture));
    for (int i = 0; i < 3; i++)
        assert(play.fly(0, -1, 0, .1));
    assert(std::abs(play.body.feet[1] - .5) < 1e-6);
    for (int i = 0; i < 100; i++)
        assert(play.fly(1, 0, 0, .1));
    assert(play.body.feet[0] > 127 && play.body.feet[0] <= 127.201);
    assert(play.physics.flying);
    for (auto &c : fixture->columns)
        c.water = 6;
    for (int y = 1; y <= 6; ++y)
        fixture->blocks[64 + 128 * (64 + 128 * (y + 256))] = BlockType::Water;
    assert(play.enter(fixture));
    for (int i = 0; i < 4; ++i)
        assert(play.fly(0, -1, 0, .1));
    assert(play.body.feet[1] < 2 && play.physics.flying);
    for (int i = 0; i < 4; ++i)
        assert(play.fly(0, 1, 0, .1));
    assert(play.body.feet[1] > 9);
    auto dry = r;
    dry.depth = 0;
    auto deep = r;
    deep.depth = 16;
    deep.bend = 75;
    auto a = generate(dry, true), b = generate(deep, true);
    assert(a && b && !a->wet && b->wet > 0);
    for (int z = 0; z < 128; ++z)
        for (int x = 0; x < 128; ++x) {
            auto c = full->columns[x + 128 * z];
            if (c.water == c.height)
                continue;
            assert(full->at(x, c.water, z) == BlockType::Water);
            assert(full->at(x, c.height, z) != BlockType::Water);
            for (auto delta : {-128, -1, 1, 128}) {
                if (z == 0 || z == 127 || x == 0 || x == 127)
                    continue;
                auto neighbor = full->columns[x + 128 * z + delta];
                assert(c.water - neighbor.water <= 1);
            }
        }

    std::ofstream("legacy.vls") << "VLS 1 valley-of-springs \"Old\"\n1337 0 0 100 0 3 22 6\n0\n0\n";
    Recipe migrated;
    assert(load("legacy.vls", migrated) && migrated.name == "Old" && migrated.zones[0].enabled);
    migrated.zones[0].label = "Mata Alta";
    migrated.zones[2].lift = 23;
    migrated.temperature = 90;
    assert(save("new.vls", migrated) && load("new.vls", copy) && copy == migrated);
    for (auto &h : migrated.zones)
        h.enabled = false;
    assert(!valid(migrated));
    migrated.zones[2].enabled = true;
    assert(column(migrated, 30, -20).zone == 2);

    Recipe broad = r;
    broad.width = 30;
    broad.lake = 40;
    Recipe narrow = r;
    narrow.width = 4;
    narrow.lake = 0;
    assert(generate(broad, true)->wet > generate(narrow, true)->wet);
    Recipe lifted = r;
    lifted.curve = {10, 10, 10};
    Recipe eroded = r;
    eroded.erosion = 100;
    int lower = 0, raised = 0;
    for (int x = -300; x <= 300; ++x) {
        auto base = column(r, x, 0);
        lower += column(eroded, x, 0).height < base.height;
        raised += column(lifted, x, 0).height > base.height;
    }
    assert(lower && raised);

    auto ledge = r;
    ledge.arch = 100;
    int cuts = 0;
    for (int x = -60; x <= 60; x++)
        for (int z = -24; z < 24; z++) {
            Column c{95, 95, 0, 200};
            assert(isOpaqueFullCube(cell(ledge, c, x, 95, z)));
            cuts += cell(ledge, c, x, 93, z) == BlockType::Air;
            c.water = 97;
            assert(cell(ledge, c, x, 93, z) == BlockType::Sand);
        }
    assert(cuts);
    auto soil = r;
    soil.caves.clear();
    for (auto &zone : soil.zones)
        zone.soil = 9;
    auto layer = column(soil, 0, 0);
    assert(layer.soil == 9 && cell(soil, layer, 0, layer.height - 9, 0) == BlockType::Stone);

    assert(full->plants == quick->plants && full->trees == quick->trees && full->plants && full->trees);
    Recipe barren = r;
    for (auto &h : barren.zones)
        h.canopy = h.cover = 0;
    auto empty = generate(barren, true);
    assert(!empty->plants && !empty->trees && empty->blocks != quick->blocks);

    assert(save("runtime.vls", r));
    assert(installStudy(r) && !installStudy(r));
    TerrainSettings settings{r.seed, -220, 230, TerrainProfile::GeologyV3};
    auto runtime = study(settings);
    assert(runtime && !study(terrainPreset(TerrainProfile::GeologyV3, r.seed)));
    assert(runtime->sample(0, 0).height == runtime->sample(0, 0).water);
    for (int z = 0; z < 128; z += 7)
        for (int x = 0; x < 128; x += 7) {
            int rx = x - 64 + r.x - runtime->originX, rz = z - 64 + r.z - runtime->originZ;
            std::array<BlockType, 513> blocks;
            assert(sampleTerrainRange(settings, rx, rz, -256, blocks));
            for (int y = -256; y <= 256; y++)
                assert(blocks[y + 256] == full->at(x, y, z));
            TerrainColumn slice;
            assert(sampleTerrainColumn(settings, {rx, -5, rz}, slice));
            for (int i = 0; i < 16; ++i)
                assert(slice[i] == blocks[i + 251]);
            BlockType type;
            assert(sampleTerrainBlock(settings, {rx, 7, rz}, type) && type == blocks[263]);
        }

    for (bool draft : {true, false}) {
        auto serial = generate(r, draft, {}, 1), parallel = draft ? quick : full;
        assert(serial && serial->blocks == parallel->blocks);
        const auto &g = serial->geometry;
        const auto &p = parallel->geometry;
        assert(g.indices == p.indices && g.vertices.size() == p.vertices.size());
        assert(
            !std::memcmp(g.vertices.data(), p.vertices.data(), p.vertices.size() * sizeof(HorizonVertex)));
    }
}
