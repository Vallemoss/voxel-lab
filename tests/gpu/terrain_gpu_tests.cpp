// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "app/TerrainLoading.hpp"
#include "BuildInfo.hpp"
#include "render/Renderer.hpp"
#include "render/horizon/HorizonRenderer.hpp"
#include "render/streaming/VolumeRenderer.hpp"
#include "render/SceneSpace.hpp"
#include "render/geometry/PackedVertex.hpp"
#include "render/hud/StatsOverlay.hpp"
#include "app/Camera.hpp"
#include "terrain/TerrainStream.hpp"
#include "persistence/Save.hpp"
#include "player/Collision.hpp"
#include <GLFW/glfw3.h>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstring>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <string_view>

#ifdef NDEBUG
#error "GPU streaming tests require active assertions"
#endif

namespace {
// Compare staged uploads with a fresh CPU extraction, including each material range.
void verifyBuffers(const World& world, const RendererState& renderer) {
    std::size_t expectedMeshes = 0;
    for (const auto& [key, region] : world.regions) {
        (void)key;
        for (int z = 0; z < RegionDepth; ++z) {
            for (int y = 0; y < RegionHeight; ++y) {
                for (int x = 0; x < RegionWidth; ++x) {
                    const GridPosition chunk{region.position.x * RegionWidth + x,
                                             region.position.y * RegionHeight + y,
                                             region.position.z * RegionDepth + z};
                    const auto cpu = buildChunkMesh(world, chunk);
                    if (cpu.indices.empty()) {
                        continue;
                    }
                    ++expectedMeshes;
                    const GpuChunkMesh* gpu = nullptr;
                    for (const auto& candidate : renderer.meshes) {
                        if (samePosition(candidate.chunk, chunk)) {
                            gpu = &candidate;
                        }
                    }
                    assert(gpu && gpu->vertexCount == cpu.vertices.size() &&
                           gpu->representedBlocks == cpu.representedBlocks);
                    glBindVertexArray(gpu->vao);
                    glBindBuffer(GL_ARRAY_BUFFER, gpu->vbo);
                    GLint bytes = 0;
                    glGetBufferParameteriv(GL_ARRAY_BUFFER, GL_BUFFER_SIZE, &bytes);
                    assert(static_cast<std::size_t>(bytes) == cpu.vertices.size() * sizeof(PackedVertex));
                    std::vector<PackedVertex> vertices(cpu.vertices.size());
                    glGetBufferSubData(GL_ARRAY_BUFFER, 0, bytes, vertices.data());
                    for (std::size_t i = 0; i < vertices.size(); ++i) {
                        const auto& v = vertices[i];
                        const auto& ref = cpu.vertices[i];
                        assert(packedX(v) - 0.5f == ref.x && packedY(v) - 0.5f == ref.y && packedZ(v) - 0.5f == ref.z);
                        assert((packedUV(v) & 1u) == ref.u && ((packedUV(v) >> 1) & 1u) == ref.v);
                        assert(bool(packedMaterial(v)==3) == ref.stone);
                        assert(packedNormal(v) == ref.normal);
                        assert(packedMaterial(v)==ref.material);
                    }
                    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gpu->ebo);
                    glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &bytes);
                    assert(static_cast<std::size_t>(bytes) == cpu.indices.size() * sizeof(MeshIndex));
                    std::vector<MeshIndex> indices(cpu.indices.size());
                    glGetBufferSubData(GL_ELEMENT_ARRAY_BUFFER, 0, bytes, indices.data());
                    assert(indices == cpu.indices);
                    for (std::size_t m = 0; m < BlockMaterialCount; ++m) {
                        assert(gpu->materials[m].firstIndex == cpu.materials[m].firstIndex &&
                               gpu->materials[m].indexCount == cpu.materials[m].indexCount);
                    }
                }
            }
        }
    }
    assert(renderer.meshes.size() == expectedMeshes);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    assert(glGetError() == GL_NO_ERROR);
}

std::vector<unsigned char> image(const RendererState& renderer, const CameraState& camera) {
    drawFrame(renderer, camera, {}, 320, 180);
    glFinish();
    std::vector<unsigned char> result(320 * 180 * 4);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, 320, 180, GL_RGBA, GL_UNSIGNED_BYTE, result.data());
    assert(glGetError() == GL_NO_ERROR);
    return result;
}
void sync(RendererState& renderer, World& world) {
    MeshUpdateStats updates;
    assert(synchronizeMeshes(renderer, world, updates));
    verifyBuffers(world, renderer);
    assert(world.changes.chunks.empty());
}
// Steady-state host timings. The world and camera stay fixed across modes.
void panelBenchmark(GLFWwindow* window, const RendererState& renderer, const CameraState& camera,
                    const char* preview) {
    using Clock = std::chrono::steady_clock;
    constexpr int width = 960, height = 540, frames = 60;
    glfwSetWindowSize(window, width, height);
    glfwPollEvents();
    glfwSwapBuffers(window);
    int w = 0, h = 0;
    glfwGetFramebufferSize(window, &w, &h);
    assert(w == width && h == height);
    StatsOverlay overlay;
    FrameStatistics stats{30, 0.5, 0.02, {}};
    stats.lastFrame = drawFrame(renderer, camera, {}, w, h);
    const std::array<double,3> feet{-12.4, 17, 9.8};
    const auto panel = makeStatsPanel(stats, feet);
    assert(overlay.refresh(panel));
    overlay.draw(w, h, true);
    std::vector<unsigned char> pixels(w*h*4);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    const auto area = statsPanelArea(w, h, true);
    assert(area.scale == 2);
    for (int y = 0; y < panel.height*area.scale; ++y)
        for (int x = 0; x < panel.width*area.scale; ++x) {
            const int dst = ((area.y+y)*w + area.x+x)*4;
            const int src = (panel.height-1-y/area.scale)*panel.width + x/area.scale;
            for (int c = 0; c < 3; ++c) assert(pixels[dst+c] == panel.pixels[src][c]);
        }
    if (preview) {
        assert(!std::filesystem::exists(preview));
        std::ofstream file(preview, std::ios::binary);
        file.write(reinterpret_cast<const char*>(pixels.data()), pixels.size());
        file.close();
        assert(file);
    }
    for (int round = 0; round <= 9; ++round) {
        for (int j = 0; j < 3; ++j) {
            const int mode = (j+round)%3;
            glFinish();
            const auto start = Clock::now();
            for (int i = 0; i < frames; ++i) {
                glfwPollEvents();
                stats.lastFrame = drawFrame(renderer, camera, {}, w, h);
                if (mode) {
                    if (i%30 == 0) assert(overlay.refresh(makeStatsPanel(stats, feet)));
                    overlay.draw(w, h, mode == 2);
                }
                glfwSwapBuffers(window);
            }
            glFinish();
            const double elapsed = std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            assert(glGetError() == GL_NO_ERROR);
            if (round) std::cout << "panel," << round << ',' << mode << ',' << elapsed/frames << '\n';
        }
    }
    overlay.release();
}
} // namespace


void visualBenchmark(GLFWwindow* window,RendererState& renderer,CameraState camera,const char* destination) {
    const std::filesystem::path root(destination);
    assert(!std::filesystem::exists(root) && std::filesystem::create_directories(root));
    glfwSetWindowSize(window,960,540);glfwPollEvents();glfwSwapBuffers(window);
    int width=0,height=0;glfwGetFramebufferSize(window,&width,&height);assert(width==960 && height==540);
    camera.position={18,24,20};camera.yawDegrees=-130;camera.pitchDegrees=-38;
    struct Mode {const char* name;double phase;bool effects,lighting,sky,fog;};
    const Mode modes[]{{"off",.5,false,false,false,false},{"noon",.5,true,true,true,true},
        {"dawn",.25,true,true,true,true},{"night",0,true,true,true,true},
        {"lighting_only",.5,true,true,false,false},{"sky_only",.5,true,false,true,false},
        {"fog_only",.5,true,false,false,true}};
    std::ofstream metadata(root/"metadata.txt");
    metadata<<"revision="<<VoxelSourceRevisionAtConfigure<<"\nstate="<<VoxelSourceTreeAtConfigure<<"\nbuild="<<VoxelBuildConfiguration
            <<"\nrenderer="<<glGetString(GL_RENDERER)<<"\nprofile=6\nseed=1337\ntextures=low16\nresolution=960x540\nswap_interval=0\nscope=synchronous_gpu_query_per_frame\n";
    metadata.close();assert(metadata);
    std::ofstream csv(root/"samples.csv");
    csv<<"mode,sample,phase,lighting,sky,fog,host_submit_ms,gpu_ms,synchronous_frame_ms,draws,triangles,blocks\n";
    GLuint query=0;glGenQueries(1,&query);assert(query);
    for(const auto& mode:modes) {
        renderer.environment.clock.phase=mode.phase;renderer.environment.effectsEnabled=mode.effects;
        renderer.environment.lightingEnabled=mode.lighting;renderer.environment.skyEnabled=mode.sky;
        renderer.environment.fogEnabled=mode.fog;
        for(int i=-64;i<240;++i){
            glfwPollEvents();
            const auto begin=std::chrono::steady_clock::now();
            glBeginQuery(GL_TIME_ELAPSED,query);
            const auto stats=drawFrame(renderer,camera,{},width,height);
            glEndQuery(GL_TIME_ELAPSED);
            const auto submit=std::chrono::steady_clock::now();
            GLuint64 elapsed=0;glGetQueryObjectui64v(query,GL_QUERY_RESULT,&elapsed);
            glfwSwapBuffers(window);
            const auto end=std::chrono::steady_clock::now();
            assert(glGetError()==GL_NO_ERROR);
            if(i>=0)csv<<mode.name<<','<<i<<','<<mode.phase<<','<<mode.lighting<<','<<mode.sky<<','<<mode.fog<<','
                <<std::chrono::duration<double,std::milli>(submit-begin).count()<<','<<elapsed/1000000.0<<','
                <<std::chrono::duration<double,std::milli>(end-begin).count()<<','<<stats.drawCalls<<','
                <<submittedTriangles(stats)<<','<<stats.blocksSubmitted<<"\n";
        }
        drawFrame(renderer,camera,{},width,height);
        std::vector<unsigned char> frame(width*height*4);
        glReadBuffer(GL_BACK);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,frame.data());
        std::ofstream image(root/(std::string(mode.name)+".rgba"),std::ios::binary);
        image.write(reinterpret_cast<const char*>(frame.data()),frame.size());image.close();assert(image);
    }

    // Image-only celestial views use a second camera and are excluded from timing rows.
    camera.pitchDegrees=85;
    renderer.environment.effectsEnabled=true;
    renderer.environment.lightingEnabled=true;
    renderer.environment.skyEnabled=true;
    renderer.environment.fogEnabled=true;
    for(int i=0;i<2;++i) {
        renderer.environment.clock.phase=i==0?0.5:0;
        drawFrame(renderer,camera,{},width,height);
        std::vector<unsigned char> pixels(width*height*4);
        glReadBuffer(GL_BACK);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        assert(glGetError()==GL_NO_ERROR);

        if(i==1) {
            int starPixels=0;
            for(int y=0;y<height;++y)for(int x=0;x<width;++x){
                if(std::abs(x-width/2)<12 && std::abs(y-height/2)<12)continue;
                if(pixels[(y*width+x)*4]>135)++starPixels;
            }
            assert(starPixels>3);
        }
        std::ofstream preview(root/(i==0?"sky_day.rgba":"sky_night.rgba"),std::ios::binary);

        preview.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());preview.close();assert(preview);
    }

    csv.close();assert(csv);
    glDeleteQueries(1,&query);
}

int main(int argc, char** argv) {
    const bool measure = argc >= 2 && std::string_view(argv[1]) == "--panel-benchmark";
    const bool fast=argc==3 && std::string_view(argv[1])=="--fast-dig-probe";
    const bool cave=argc==3 && std::string_view(argv[1])=="--cave-probe";
    const bool depthProbe=argc==3&&std::string_view(argv[1])=="--depth-probe";
    const bool wide=argc==3 && std::string_view(argv[1])=="--horizon-probe";
    const bool textureReview=argc==3 && std::string_view(argv[1])=="--texture-review";
    const bool visual = argc==3 && std::string_view(argv[1])=="--visual-benchmark";
    const bool frontierFrame = argc == 3 && (std::string_view(argv[1]) == "--frontier-frame" || visual || textureReview);
    const bool terrainFrame = depthProbe || fast || cave || wide || frontierFrame || (argc == 3 && std::string_view(argv[1]) == "--world-frame");
    if (terrainFrame && std::filesystem::exists(argv[2])) return 3;
    if (argc > 3 || (!measure && !terrainFrame && argc != 1 && (argc != 3 || std::string_view(argv[1]) != "--frames"))) return 2;
    if (!glfwInit()) {
        return 1;
    }
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    auto* window = glfwCreateWindow(320, 180, "Voxel Lab streaming test", nullptr, nullptr);
    assert(window);
    glfwMakeContextCurrent(window);
    assert(gladLoadGL(glfwGetProcAddress));
    glfwSwapInterval(0);
    std::cout << "GPU: " << glGetString(GL_RENDERER) << '\n';

    TerrainStream stream(depthProbe ? TerrainSettings{1337,0,0,TerrainProfile::Reaches} : fast ? TerrainSettings{1337,-80,-80,TerrainProfile::Reaches} : cave ? TerrainSettings{1337,0,0,TerrainProfile::Reaches} : terrainFrame ? terrainPreset(wide ? TerrainProfile::Reaches : frontierFrame ? TerrainProfile::Frontier : TerrainProfile::Hollows,1337) : TerrainSettings{});
    PlayerBody player;
    auto& world = stream.regions.active;
    assert(resetTerrainStream(stream, player) == StreamStatus::Updated);
    RendererState renderer;
    assert(initializeRenderer(renderer, world));
    verifyBuffers(world, renderer);
    CameraState camera;
    camera.position = {0, 24, 12};
    const auto direction = glm::normalize(glm::vec3(0, 8, 0) - camera.position);
    camera.yawDegrees = glm::degrees(std::atan2(direction.z, direction.x));
    camera.pitchDegrees = glm::degrees(std::asin(direction.y));

    if(argc==1){
        const auto at=renderToWorldPoint({0,24,9});
        RaycastResult target{RaycastStatus::Hit,{int(at[0]),int(at[1]),int(at[2])},{0,0,1},BlockType::Stone};
        CameraState aim=camera;
        aim.pitchDegrees=0;
        auto capture=[&](unsigned stage){
            renderer.impactStage=stage;
            drawFrame(renderer,aim,target,320,180);
            std::vector<unsigned char> data(320*180*4);
            glReadPixels(0,0,320,180,GL_RGBA,GL_UNSIGNED_BYTE,data.data());
            return data;
        };
        auto clear=capture(0),prior=clear;
        for(unsigned n=1;n<=8;++n){
            auto current=capture(n);
            assert(current!=prior);
            prior=std::move(current);
        }
        assert(capture(0)==clear);
        renderer.pickups.push_back({at,BlockType::Stone});
        assert(capture(0)!=clear);
        renderer.pickups.clear();
        assert(capture(0)==clear);
    }
    if(depthProbe) {
        assert(std::filesystem::create_directories(argv[2]));
        const std::filesystem::path folder(argv[2]);
        for(int y=0;y>=-150;--y){
            for(int yy=y;yy<=y+2;++yy)for(int x=0;x<=1;++x)
                if((x==0||yy<-16)&&queryBlock(world,x,yy,0).status==BlockQueryStatus::Available)assert(setBlock(world,x,yy,0,BlockType::Air));
            player.feet={0,double(y)-.49,0};world.changes.chunks.clear();
            const auto status=followTerrainPlayer(stream,player);assert(status==StreamStatus::Stable||status==StreamStatus::Updated);
        }
        shutdownRenderer(renderer);assert(initializeRenderer(renderer,world));renderer.crosshairHalfSizePixels=0;
        renderer.horizon.source=&stream.regions;
        for(int i=0;i<5000&&renderer.horizon.coverage<12;++i)assert(updateHorizonRenderer(renderer,stream.regions.settings,stream.center,{1,-100,0},12,64));
        renderer.debugMaterialOutput=true;
        auto setEye=[&](double x,double y){auto p=worldToRenderPoint({x,y,0});camera.position={float(p[0]),float(p[1]),float(p[2])};camera.yawDegrees=0;camera.pitchDegrees=89.99f;};
        auto readId=[&](){image(renderer,camera);std::array<unsigned char,4> pixel{};glReadPixels(160,90,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel.data());return int(pixel[0]);};
        setEye(1,-100);const int before=readId();
        std::cout<<"Original surface-proxy material code: "<<before<<'\n';
        renderer.debugMaterialOutput=false;auto beforePixels=image(renderer,camera);
        std::ofstream beforeFile(folder/"before.rgba",std::ios::binary);beforeFile.write(reinterpret_cast<const char*>(beforePixels.data()),beforePixels.size());beforeFile.close();
        for(int i=0;i<32&&!volumeWindowReady(renderer,stream.center);++i)assert(updateVolumeRenderer(renderer,stream.regions,stream.center,{1,-100,0},64));
        assert(volumeWindowReady(renderer,stream.center)&&renderer.volumeColumns.size()==16);
        renderer.debugMaterialOutput=true;
        for(double y:{-40.0,-80.0,-130.0}){setEye(1,y);int id=readId();std::cout<<"Stone roof at eye Y "<<y<<": material code "<<id<<'\n';assert(id==4);}
        renderer.debugMaterialOutput=false;setEye(1,-100);auto pixels=image(renderer,camera);
        std::ofstream file(folder/"after.rgba",std::ios::binary);file.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());file.close();
        setEye(0,-140);image(renderer,camera);float depth=0;glReadPixels(160,90,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(depth==1.0f);
        assert(before!=4); // The fixture must actually expose the former material substitution.
        assert(glGetError()==GL_NO_ERROR);shutdownRenderer(renderer);assert(renderer.volumeColumns.empty());
        glfwDestroyWindow(window);glfwTerminate();return 0;
    }

    if(fast){
        for(int y=-95;y<=-80;++y)assert(setBlock(world,0,y,0,BlockType::Air));
        sync(renderer,world);player.feet={0,-83.5,0};TerrainLoading loading;
        int fixedFrames=0;
        for(bool rebase:{false,true}){
            bool complete=false;
            for(int frame=0;frame<200;++frame){
                if(frame%2==0){
                    const auto old=getBlock(world,0,-79,0);const auto next=old==BlockType::Stone?BlockType::Air:BlockType::Stone;
                    assert(setBlock(world,0,-79,0,next));
                    if(!rebase)loading.cancel();else assert(rebaseTerrainEdit(loading,{0,-79,0},old,next));
                    sync(renderer,world);
                }
                const auto status=advanceTerrainLoading(loading,stream,renderer,player);
                assert(status==StreamStatus::Preparing||status==StreamStatus::Ready||status==StreamStatus::Updated);
                if(status==StreamStatus::Updated){complete=true;fixedFrames=frame+1;break;}
            }
            if(!rebase){assert(!complete);loading.cancel();}
            else assert(complete);
        }
        verifyBuffers(world,renderer);assert(terrainBodyFits(world,player));
        std::ofstream output(argv[2]);output<<"cancellation_reference_frames=200\nrebased_completion_frames="<<fixedFrames<<'\n';output.close();assert(output);
        shutdownRenderer(renderer);glfwDestroyWindow(window);glfwTerminate();return 0;
    }
    if(cave){
        for(int y=-32;y<0;++y)for(int z=-1;z<=1;++z)for(int x=-32;x<32;++x)assert(setBlock(world,x,y,z,BlockType::Air));
        sync(renderer,world);renderer.farPlane=240;
        const auto eye=worldToRenderPoint({0,-24,0});camera.position={float(eye[0]),float(eye[1]),float(eye[2])};
        camera.yawDegrees=0;camera.pitchDegrees=89.9f;
        renderer.horizon.source=&stream.regions;
        for(int i=0;i<5000&&renderer.horizon.coverage<12;++i)assert(updateHorizonRenderer(renderer,stream.regions.settings,stream.center,{0,-24,0},12,64));
        auto pixels=image(renderer,camera);
        float depth=1;glReadPixels(160,90,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);
        std::ofstream output(argv[2],std::ios::binary);output.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());output.close();assert(output);
        std::cout<<"Cave ceiling center depth: "<<depth<<'\n';
        assert(depth<0.999f && glIsEnabled(GL_CULL_FACE));
        // A real shaft remains open after its stored blocks are removed.
        for(int y=0;y<32;++y)assert(setBlock(world,0,y,0,BlockType::Air));
        sync(renderer,world);invalidateHorizon(renderer.horizon,{0,0,0});
        for(int i=0;i<5000;++i){assert(updateHorizonRenderer(renderer,stream.regions.settings,stream.center,{0,-24,0},12,64));if(renderer.horizon.cursor==renderer.horizon.queue.size())break;}
        const auto shaft=worldToRenderPoint({0,-24,0});camera.position={float(shaft[0]),float(shaft[1]),float(shaft[2])};
        camera.pitchDegrees=89.9f;pixels=image(renderer,camera);glReadPixels(160,90,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);
        assert(depth==1.0f && glGetError()==GL_NO_ERROR);
        shutdownRenderer(renderer);glfwDestroyWindow(window);glfwTerminate();return 0;
    }
    if(wide){
        const auto eye=worldToRenderPoint({player.feet[0]+36,player.feet[1]+70,player.feet[2]+60});
        camera.position={float(eye[0]),float(eye[1]),float(eye[2])};camera.yawDegrees=-120;camera.pitchDegrees=-32;
        renderer.farPlane=240;
        const auto before=image(renderer,camera);
        for(int i=0;i<5000 && renderer.horizon.coverage<12;++i)assert(updateHorizonRenderer(renderer,stream.regions.settings,stream.center,player.feet,12,64));
        assert(renderer.horizon.coverage==12 && renderer.horizonMeshes.size()==625);
        const auto after=image(renderer,camera);assert(before!=after);
        const auto revision=renderer.horizon.revision,serial=renderer.horizon.serial;const auto presented=renderer.horizonCoverage.presented;
        renderer.environment.effectsEnabled=true;renderer.environment.fogEnabled=false;auto clear=image(renderer,camera);
        renderer.environment.fogEnabled=true;const auto fogged=image(renderer,camera);assert(fogged!=clear);
        const auto saveProbe=[&](const char* suffix,const auto& pixels){std::ofstream out(std::string(argv[2])+suffix,std::ios::binary);out.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());assert(out);};
        saveProbe("-fog-off.rgba",clear);saveProbe("-fog-on.rgba",fogged);
        const auto phase=renderer.environment.clock.phase;renderer.environment.clock.phase=0;const auto nightFog=image(renderer,camera);assert(nightFog!=fogged);saveProbe("-night.rgba",nightFog);renderer.environment.clock.phase=phase;
        const auto readinessEnd=renderer.horizonFogEnd;renderer.horizonFogEnd=8;assert(image(renderer,camera)!=fogged);
        float atmosphere[2]{},readiness[2]{};glGetUniformfv(renderer.shaderProgram,renderer.fogRangeLocation,atmosphere);glGetUniformfv(renderer.shaderProgram,renderer.readinessFogRangeLocation,readiness);
        assert(atmosphere[0]==104&&atmosphere[1]==160&&std::abs(readiness[0]-5.2f)<.001f&&readiness[1]==8);
        renderer.environment.fogEnabled=false;assert(image(renderer,camera)==clear);renderer.horizonFogEnd=readinessEnd;
        assert(renderer.horizon.revision==revision&&renderer.horizon.serial==serial&&renderer.horizonCoverage.presented==presented);
        assert(renderer.environment.fogStart==32&&renderer.environment.fogEnd==100);
        renderer.environment.effectsEnabled=false;
        auto counters=drawFrame(renderer,camera,{},320,180);assert(counters.drawCalls>20);
        assert(updateChunkBorders(renderer,stream.center));renderer.showChunkBorders=true;
        assert(image(renderer,camera)!=after);auto grid=drawFrame(renderer,camera,{},320,180);assert(grid.lineVerticesSubmitted==208);
        renderer.showChunkBorders=false;assert(image(renderer,camera)==after);
        for(const auto& [key,tile]:renderer.horizonMeshes){(void)key;assert(tile.vao&&tile.vbo&&tile.ebo&&tile.bytes>0);}
        // Moving one chunk invalidates desired LOD ring8, while resident compatible
        // ring11 remains complete. Safety fog must not collapse to the desired ring7.
        renderer.horizonFogEnd=160; // Previously settled presentation over the complete resident scene.
        auto shiftedEye=player.feet;shiftedEye[0]+=16;
        assert(updateHorizonRenderer(renderer,stream.regions.settings,stream.center,shiftedEye,12,1,1));
        assert(renderer.horizonCoverage.presented==7&&renderer.horizonCoverage.fallback==11&&renderer.horizonFogEnd==160);
        renderer.environment.effectsEnabled=true;renderer.environment.fogEnabled=true;image(renderer,camera);
        float residentRange[2]{};glGetUniformfv(renderer.shaderProgram,renderer.readinessFogRangeLocation,residentRange);assert(residentRange[1]==160);
        invalidateHorizon(renderer.horizon,{int(shiftedEye[0]),0,int(shiftedEye[2])});
        assert(updateHorizonRenderer(renderer,stream.regions.settings,stream.center,shiftedEye,12,1,1));
        assert(renderer.horizonCoverage.fallback<11&&renderer.horizonFogEnd<160);
        assert(glGetError()==GL_NO_ERROR);
        std::ofstream output(argv[2],std::ios::binary);output.write(reinterpret_cast<const char*>(after.data()),after.size());output.close();assert(output);
        shutdownRenderer(renderer);assert(renderer.horizonMeshes.empty());assert(glGetError()==GL_NO_ERROR);
        glfwDestroyWindow(window);glfwTerminate();return 0;
    }
    if(textureReview){
        std::filesystem::path root(argv[2]);
        assert(std::filesystem::create_directories(root));
        glfwSetWindowSize(window,960,540);glfwPollEvents();glfwSwapBuffers(window);
        int width=0,height=0;glfwGetFramebufferSize(window,&width,&height);assert(width==960 && height==540);
        camera.position={18,24,20};camera.yawDegrees=-130;camera.pitchDegrees=-38;
        std::vector<unsigned char> previous;
        for(auto quality:{TextureQuality::Low,TextureQuality::Medium,TextureQuality::High}){
            if(quality!=TextureQuality::Low){
                renderer.textureQuality=quality;
                assert(initializeRenderer(renderer,world));
            }
            glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D_ARRAY,renderer.blockAtlas);
            GLint side=0;glGetTexLevelParameteriv(GL_TEXTURE_2D_ARRAY,0,GL_TEXTURE_WIDTH,&side);
            assert(side==textureSize(quality,AssetDensity::Environment));
            GLint depth=0;glGetTexLevelParameteriv(GL_TEXTURE_2D_ARRAY,0,GL_TEXTURE_DEPTH,&depth);assert(depth==AtlasActiveLayers);
            drawFrame(renderer,camera,{},width,height);
            std::vector<unsigned char> frame(width*height*4);
            glReadBuffer(GL_BACK);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,frame.data());
            assert(glGetError()==GL_NO_ERROR);
            assert(previous.empty() || frame!=previous);
            std::ofstream file(root/(std::string(textureQualityName(quality))+".rgba"),std::ios::binary);
            file.write(reinterpret_cast<const char*>(frame.data()),frame.size());file.close();assert(file);
            previous=frame;shutdownRenderer(renderer);
        }
        glfwDestroyWindow(window);glfwTerminate();return 0;
    }
    if(visual) {
        visualBenchmark(window,renderer,camera,argv[2]);
        shutdownRenderer(renderer);glfwDestroyWindow(window);glfwTerminate();return 0;
    }
    if (terrainFrame) {
        glfwSetWindowSize(window, 960, 540);
        glfwPollEvents();
        glfwSwapBuffers(window);
        int w = 0, h = 0;
        glfwGetFramebufferSize(window, &w, &h);
        assert(w == 960 && h == 540);
        camera.position = {18, 24, 20};
        camera.yawDegrees = -130;
        camera.pitchDegrees = -38;
        drawFrame(renderer, camera, {}, w, h);
        std::vector<unsigned char> pixels(w*h*4);
        glReadBuffer(GL_BACK);
        glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        assert(glGetError() == GL_NO_ERROR);
        std::ofstream output(argv[2],std::ios::binary);
        output.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());
        output.close();
        assert(output.good());
        shutdownRenderer(renderer);
        glfwDestroyWindow(window);
        glfwTerminate();
        return 0;
    }
    if (measure) {
        panelBenchmark(window, renderer, camera, argc == 3 ? argv[2] : nullptr);
        shutdownRenderer(renderer);
        glfwDestroyWindow(window);
        glfwTerminate();
        return 0;
    }
    const auto intact = image(renderer, camera);
    renderer.environment.effectsEnabled=true;
    assert(renderer.skyProgram && renderer.skyVao);
    renderer.environment.fogEnabled=false;
    auto unfogged=image(renderer,camera);
    renderer.environment.fogEnabled=true;
    renderer.environment.fogStart=0;renderer.environment.fogEnd=30;
    auto lit=image(renderer,camera);
    assert(lit!=unfogged);
    renderer.environment.fogStart=32;renderer.environment.fogEnd=100;
    assert(lit!=intact);
    renderer.environment.clock.phase=0;
    assert(image(renderer,camera)!=lit);
    renderer.environment.effectsEnabled=false;
    assert(image(renderer,camera)==intact);
    WorldSave snapshot, decoded;
    assert(captureWorldSave(stream.regions,snapshot));
    assert(decodeWorldSave(encodeWorldSave(snapshot),decoded));
    auto restored=restoreWorldSave(decoded);
    assert(restored);
    world.regions.swap(restored->active.regions);
    markAllChunksChanged(world);
    sync(renderer,world);
    assert(image(renderer,camera)==intact);
    assert(setBlock(world,0,17,0,BlockType::Stone));
    sync(renderer, world);
    const auto stoneFrame = image(renderer,camera);
    assert(stoneFrame != intact);
    assert(setBlock(world,0,17,0,BlockType::Dirt));
    sync(renderer, world);
    assert(image(renderer,camera) != stoneFrame);
    assert(setBlock(world,0,17,0,BlockType::Air));
    sync(renderer, world);
    assert(image(renderer,camera) == intact);
    StatsOverlay overlay;
    FrameStatistics stats{30, 0.5, 0.02, {}};
    stats.lastFrame.drawCalls = 17;
    stats.lastFrame.indicesSubmitted = 6 * 12345;
    const auto panel = makeStatsPanel(stats, {-12.4, 17, 9.8});
    assert(overlay.refresh(makeStatsPanel({}, {})));
    assert(overlay.refresh(panel));
    overlay.draw(320,180);
    auto screen = intact;
    glReadPixels(0, 0, 320, 180, GL_RGBA, GL_UNSIGNED_BYTE, screen.data());
    const auto rect = statsPanelArea(320,180);
    assert(rect.scale == 1 && screen != intact);
    for (int y = 0; y < 180; ++y) for (int x = 0; x < 320; ++x) {
        const int i = (y*320+x)*4;
        const int u = x-rect.x, v = panel.height-1-(y-rect.y);
        const bool inside = u >= 0 && u < panel.width && v >= 0 && v < panel.height;
        for (int c = 0; c < 3; ++c)
            assert(screen[i+c] == (inside ? panel.pixels[v*panel.width+u][c] : intact[i+c]));
    }
    assert(glGetError() == GL_NO_ERROR);
    overlay.release();
    assert(image(renderer, camera) == intact);
    TerrainLoading loading;
    // A newly empty chunk must retire its old buffer without a geometry slot.
    assert(setBlock(world, 1, 40, 1, BlockType::Dirt));
    sync(renderer, world);
    GLuint elevated = 0;
    for (const auto& mesh : renderer.meshes)
        if (samePosition(mesh.chunk, {0, 2, 0})) elevated = mesh.vbo;
    assert(elevated && glIsBuffer(elevated));
    assert(setBlock(world, 1, 40, 1, BlockType::Air));
    MeshBatch empty;
    LoadingTimings removal;
    assert(prepareMeshes(renderer, world, empty, 1, 1, &removal) == MeshProgress::Ready);
    assert(removal.visitedKeys == 1 && removal.airChunks == 1 && removal.rebuilt == 0);
    assert(glIsBuffer(elevated));
    commitMeshes(renderer, world, empty);
    assert(!glIsBuffer(elevated));
    verifyBuffers(world, renderer);
    // Stop at the first real upload and verify that cancellation releases its buffer.
    auto partial = [&]() {
        player.feet = {18, 25, 0};
        for (int i = 0; loading.meshes.pending.empty(); ++i) {
            assert(i < 60);
            LoadingTimings timing;
            const auto status = advanceTerrainLoading(loading, stream, renderer, player, &timing);
            assert(timing.generation <= timing.terrainStep);
            assert(timing.uploaded <= timing.rebuilt && timing.rebuilt <= TerrainMeshBudget);
            assert((timing.uploadBytes > 0) == (timing.uploaded > 0));
            assert(status == StreamStatus::Preparing || status == StreamStatus::Ready);
            assert(image(renderer, camera) == intact);
        }
        assert(stream.center.x == 0 && !world.changes.chunks.size());
        auto id = loading.meshes.pending.front().vbo;
        assert(glIsBuffer(id));
        return id;
    };
    // Reverse direction, change the destination, reset, then edit mid-transition.
    auto old = partial();
    player.feet = {0, 25, 0};
    assert(advanceTerrainLoading(loading, stream, renderer, player) == StreamStatus::Stable);
    assert(!loading.job && !glIsBuffer(old));
    old = partial();
    player.feet = {18, 25, 18};
    assert(advanceTerrainLoading(loading, stream, renderer, player) == StreamStatus::Preparing);
    assert(!glIsBuffer(old) && loading.job->target.z == 1);
    loading.cancel();
    old = partial();
    loading.cancel();
    assert(!glIsBuffer(old));
    assert(resetTerrainStream(stream, player) == StreamStatus::Updated);
    old = partial();
    assert(setBlock(world, 0, 17, 0, BlockType::Dirt));
    loading.cancel();
    assert(!glIsBuffer(old));
    assert(!world.changes.chunks.empty());
    sync(renderer, world);
    const auto edited = image(renderer, camera);
    assert(edited != intact);
    // Optional same-machine comparison of complete RGBA frames across buffer layouts.
    if (argc == 3) {
        if (std::filesystem::exists(argv[2])) return 3;
        std::ofstream output(argv[2], std::ios::binary);
        for (const auto* frame : {&intact, &edited})
            output.write(reinterpret_cast<const char*>(frame->data()), frame->size());
        output.close();
        const auto preview = std::string(argv[2]) + ".panel";
        assert(!std::filesystem::exists(preview));
        std::ofstream pixels(preview, std::ios::binary);
        pixels.write(reinterpret_cast<const char*>(screen.data()), screen.size());
        pixels.close();
        assert(pixels);
        assert(output);
    }
    // A fixed camera must see the previous frame until the window is committed.
    for (const auto target :
         std::vector<CollisionVector>{{18, 25, 0}, {50, 25, 18}, {82, 25, 50}, {114, 25, 82}, {146, 25, 114}}) {
        player.feet = target;
        const auto previous = image(renderer, camera);
        const auto center = stream.center;
        int frames = 0;
        for (;;) {
            const auto rebuilt = loading.meshes.stats.rebuiltChunks;
            const auto cursor = loading.meshes.cursor;
            LoadingTimings timing;
            const auto status = advanceTerrainLoading(loading, stream, renderer, player, &timing);
            assert(timing.generation <= timing.terrainStep);
            assert(timing.uploaded <= timing.rebuilt && timing.rebuilt <= TerrainMeshBudget);
            assert((timing.uploadBytes > 0) == (timing.uploaded > 0));
            assert(timing.rebuilt + timing.airChunks <= timing.visitedKeys);
            assert(timing.visitedKeys <= TerrainKeyBudget);
            ++frames;
            assert(frames < 100);
            if (status == StreamStatus::Updated) {
                break;
            }
            assert(status == StreamStatus::Preparing || status == StreamStatus::Ready);
            assert(loading.meshes.stats.rebuiltChunks - rebuilt <= TerrainMeshBudget);
            assert(loading.meshes.cursor - cursor <= TerrainKeyBudget);
            assert(samePosition(stream.center, center));
            assert(image(renderer, camera) == previous);
        }
        assert(!loading.job && loading.meshes.pending.empty() && world.changes.chunks.empty());
        verifyBuffers(world, renderer);
        std::cout << "transition frames: " << frames << '\n';
        std::cout << "center " << stream.center.x << "," << stream.center.z << " | cached "
                  << stream.regions.inactive.size() << " | meshes " << renderer.meshes.size() << '\n';
    }
    assert(queryBlock(world, 0, 17, 0).status == BlockQueryStatus::RegionMissing);
    assert(resetTerrainStream(stream, player) == StreamStatus::Updated);
    sync(renderer, world);
    assert(player.feet[1] == 17.5);
    assert(image(renderer, camera) == edited);
    assert(setBlock(world, 0, 17, 0, BlockType::Air));
    sync(renderer, world);
    assert(image(renderer, camera) == intact);
    shutdownRenderer(renderer);
    assert(glGetError() == GL_NO_ERROR);
    glfwDestroyWindow(window);
    glfwTerminate();
    std::cout << "Stream GPU probe passed: mesh bytes, edited spawn and framebuffer restoration\n";
}
