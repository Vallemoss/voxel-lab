// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include <iostream>
#include <cstdlib>
#include <sstream>
#include "src/diagnostics/SessionLog.hpp"
#include "BuildInfo.hpp"
#include "src/persistence/Save.hpp"
#include <string>
#include <exception>
#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include "src/app/Camera.hpp"
#include "src/app/Input.hpp"
#include "src/app/TerrainLoading.hpp"
#include "src/render/Renderer.hpp"
#include "src/render/horizon/HorizonRenderer.hpp"
#include "src/render/horizon/HorizonFog.hpp"
#include "src/render/streaming/VolumeRenderer.hpp"
#include "src/render/streaming/LiveWorkBudget.hpp"
#include "src/render/hud/StatsOverlay.hpp"
#include "src/render/hud/HotbarOverlay.hpp"
#include "src/render/torch/TorchRenderer.hpp"
#include "src/render/torch/FlameAnimation.hpp"
#include "src/render/lighting/LocalLighting.hpp"
#include "src/world/WaterSimulation.hpp"
#include "src/render/lighting/StaticLighting.hpp"
#include "src/world/World.hpp"
#include "src/diagnostics/Performance.hpp"
#include "src/player/Raycast.hpp"
#include "src/player/BlockEditing.hpp"
#include "src/render/SceneSpace.hpp"
#include "src/player/PlayerMovement.hpp"
#include "src/player/PlayerPhysics.hpp"
#include "src/player/WaterContact.hpp"
#include "src/player/PlayerTestScene.hpp"
#include "src/terrain/TerrainStream.hpp"
#include "src/terrain/SurfaceSurvey.hpp"
#include "src/player/PlayerView.hpp"
#include "src/player/BlockInventory.hpp"
#include "src/survival/HarvestEdit.hpp"
#include "src/survival/Construction.hpp"
#include "src/render/vegetation/FeatureRenderer.hpp"
#include "src/render/water/WaterEffectRenderer.hpp"
#include "src/diagnostics/RenderBenchmark.hpp"
#include "src/diagnostics/BenchmarkScene.hpp"
#ifdef VOXEL_ENABLE_MESH_EDIT_DEMO
#include "src/app/MeshEditDemo.hpp"
#endif

namespace {

bool syncCameraPosition(CameraState& camera, const PlayerBody& player) {
    CollisionVector eye;
    if (!playerEyePosition(player, eye)) return false;
    const auto renderEye = worldToRenderPoint(eye);
    camera.position = {static_cast<float>(renderEye[0]), static_cast<float>(renderEye[1]), static_cast<float>(renderEye[2])};
    return true;
}

bool resetPlayerPose(const World& world, PlayerBody& player, CameraState& camera, TerrainStream* terrain) {
    CameraState proposedCamera = camera;
    PlayerBody proposedPlayer{}; // Always respawn at standing height.
    resetCameraPose(proposedCamera);
    if (terrain) {
        const auto result = resetTerrainStream(*terrain, proposedPlayer);
        if (result != StreamStatus::Updated) {
            std::cerr << "Terrain reset failed: " << streamStatusName(result) << '\n';
            return false;
        }
    } else {
        const auto eye = renderToWorldPoint({proposedCamera.position.x, proposedCamera.position.y, proposedCamera.position.z});
        if (tryPlacePlayerAtEye(world, proposedPlayer, eye).status != CollisionStatus::Clear) return false;
    }
    if (!syncCameraPosition(proposedCamera, proposedPlayer)) return false;
    player = proposedPlayer;
    camera = proposedCamera;
    return true;
}

bool syncCameraView(CameraState& camera, const PlayerView& view) {
    if (view.status != PlayerViewStatus::Ready) return false;
    const auto eye = worldToRenderPoint(view.eye);
    camera.position = {static_cast<float>(eye[0]),static_cast<float>(eye[1]),static_cast<float>(eye[2])};
    return true;
}

const char* obstacleLabel(CollisionStatus status) {
    if (status == CollisionStatus::Solid) return "solid";
    if (status == CollisionStatus::RegionMissing) return "unknown";
    return status == CollisionStatus::Clear ? "none" : "invalid";
}

} // namespace


#ifdef VOXEL_STUDIO_RECIPES
#include "terrain/recipe/Study.hpp"
#endif
int main(int argc,char* argv[]) {
#ifdef VOXEL_STUDIO_RECIPES
    const char* recipePath = nullptr;
    bool studyProbe = false;
    if(argc>=3 && (std::string_view(argv[1])=="--studio-recipe" || std::string_view(argv[1])=="--studio-check")){
        studyProbe = std::string_view(argv[1])=="--studio-check";
        recipePath = argv[2];
        argc-=2;
        argv+=2;
    }
#endif

    const auto command=parseBenchmarkArguments(argc,argv);
#ifdef VOXEL_STUDIO_RECIPES
    studio::Recipe studyRecipe;
    if(recipePath && (!command.valid || command.world || command.loadWorld || command.saveWorld ||
        command.seed || command.enabled || !studio::load(recipePath,studyRecipe) || !studio::installStudy(studyRecipe))){
        std::cerr<<"Expected a valid Studio recipe with dry land and no save, world, seed or benchmark overrides.\n";
        return 2;
    }
#endif

    if (!command.valid) {
        std::cerr << "Invalid arguments: " << command.error
                  << "\nRun voxel.exe --help for usage.\n";
        return 2;
    }
    if (command.help) {
#ifdef VOXEL_STUDIO_RECIPES
        std::cout<<"Developer build: --studio-recipe PATH as the first option\n";
#endif

        std::cout
            << "Usage: voxel.exe [options]\n"
            << "  --world geology-v9|geology-v8|geology-v7|geology-v6|geology-v5|geology-v4|geology-v3|geology-v2|geology|natural|plains-v2|highlands-v2|wilds|plains|highlands|\n"
            << "          classic|uplands|strata|hollows|frontier|frontier-legacy|reaches\n"
            << "  --seed N                         Unsigned 32-bit seed\n"
            << "  --texture-quality low|medium|high (alias: --textures; default: low)\n"
            << "  --view-distance 12..32            Visual radius in chunks\n"
            << "  --developer    Free resources, reset and flight (separate sandbox)\n"
            << "  --toggle-sprint    Tap Shift to toggle sprint     --invert-y    Invert vertical look\n"
            << "  --hold-sprint --normal-y          Restore default control preferences\n"
            << "  --resume PATH                     Update an existing world on normal exit with backup\n"
            << "  --load PATH --save NEW_PATH       Load settings and save to a new file\n"
            << "  --no-frustum                     Disable frustum culling\n"
            << "  --benchmark overview|away\n"
            << "    --benchmark-scene arena|islands8|islands64\n"
            << "    --no-vsync --gpu-timing --host-timing\n"
            << "Fixed benchmarks use their own world and Low textures.\n";
        return 0;
    }

#ifdef VOXEL_ENABLE_MESH_EDIT_DEMO
    if (command.world || command.seed || command.loadWorld || command.saveWorld || command.viewDistance) {
        std::cerr << "The mesh demo uses a fixed world\n";
        return 2;
    }
#endif
    const auto* workloadSpec=benchmarkSceneSpec(command.workload);
    if (workloadSpec==nullptr) {std::cerr<<"Invalid benchmark scene"<<'\n';return 2;}

    // Platform startup
    int initializationResult = glfwInit();

    if (initializationResult == GLFW_FALSE) {
        std::cerr << "Failed to initialize GLFW" << '\n';
        return 1;
    }

    std::cout << "GLFW initialized successfully" << '\n';
    std::cout << "GLFW version: " << glfwGetVersionString() << '\n';

    // Window and OpenGL context
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    glfwWindowHint(GLFW_DEPTH_BITS, 24);
#ifdef VOXEL_STUDIO_RECIPES
    if(studyProbe)glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
#endif

    GLFWwindow* window = glfwCreateWindow(960, 540, "Voxel Lab", nullptr, nullptr);

    if (window == nullptr) {
        std::cerr << "Failed to create window or OpenGL context" << '\n';
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    // OpenGL function loading
    int loadedVersion = gladLoadGL(glfwGetProcAddress);
    if (loadedVersion == 0 || !GLAD_GL_VERSION_3_3) {
        std::cerr << "Failed to load OpenGL 3.3 functions" << '\n';
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    int contextMajor = glfwGetWindowAttrib(window, GLFW_CONTEXT_VERSION_MAJOR);
    int contextMinor = glfwGetWindowAttrib(window, GLFW_CONTEXT_VERSION_MINOR);
    std::cout << "OpenGL context: " << contextMajor << "." << contextMinor << '\n';

    // Scene and controls
#ifdef VOXEL_ENABLE_MESH_EDIT_DEMO
    const bool terrainGameplay = false; // Fixed development edits keep their original fixture.
#else
    const bool terrainGameplay = !command.enabled;
#endif
    WorldSave loaded;
    if(command.loadWorld && !readWorldSave(*command.loadWorld,loaded)) {
        std::cerr << "Failed to read world save\n";glfwTerminate();return 1;
    }
    auto terrainSettings = command.loadWorld ? loaded.settings : terrainPreset(command.world.value_or(TerrainProfile::GeologyV9),
                                               command.seed.value_or(1337));
    World fixtureWorld;
#ifdef VOXEL_STUDIO_RECIPES
    if(recipePath){
        terrainSettings={studyRecipe.seed,-220,230,studyRecipe.schema>=3?TerrainProfile::GeologyV3:TerrainProfile::GeologyV2};
        const auto* study=studio::study(terrainSettings);
        std::cout<<"Study origin: "<<study->originX<<", "<<study->originZ<<'\n';
    }
#endif

    TerrainStream stream(terrainSettings);
    TerrainStream* terrain = terrainGameplay ? &stream : nullptr;
    World& world = terrain ? stream.regions.active : fixtureWorld;
    CameraState camera;
    PlayerBody player;
    bool worldReady = false;
    try {
        if (terrainGameplay) {
            if(command.loadWorld) {
                bool usedSpawn=false;
                if(restorePlayableSave(loaded,stream,player,usedSpawn)){
                    resetCameraPose(camera);
                    if(!usedSpawn){
                        camera.yawDegrees=loaded.session->yaw;
                        camera.pitchDegrees=loaded.session->pitch;
                    }else if(loaded.session)std::cout<<"Saved position blocked. Using safe spawn.\n";
                    worldReady=syncCameraPosition(camera,player);
                }
            } else worldReady = resetPlayerPose(world, player, camera, terrain);
        } else {
            worldReady = command.enabled ? initializeBenchmarkScene(fixtureWorld,command.workload)
                : initializePlayerTestWorld(fixtureWorld);
        }
    } catch (const std::exception& error) {
        std::cerr << "World initialization failed: " << error.what() << '\n';
    }
    if (!worldReady) {
        std::cerr << "Failed to initialize a valid world within the region limit" << '\n';
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
    if (command.enabled) std::cout << "Benchmark scene: " << workloadSpec->sceneId << "; blocks: " << countBlocks(world) << '\n';
    else if (terrainGameplay) std::cout << "Streaming terrain: " << 2 * TerrainRegionSide << 'x' << 2 * TerrainRegionSide
        << "; seed: " << terrainSettings.seed << "; profile: " << terrainName(terrainSettings.profile)
        << "; generator: " << static_cast<unsigned>(terrainSettings.profile)
        << "; blocks: " << countBlocks(world) << '\n';
    else std::cout << "Player arena: " << 2 * PlayerSceneHalfSize << 'x' << 2 * PlayerSceneHalfSize
        << "; floor center Y: " << PlayerSceneFloorY << "; blocks: " << countBlocks(world) << '\n';
    const std::size_t regionCount = countRegions(world);
    std::cout << "World storage: " << regionCount << " regions; " << regionCount * RegionChunkCount
        << " allocated chunks; " << regionCount * RegionCellCount << " cell capacity" << '\n';
    RendererState renderer;
    renderer.exactRadiusChunks=MaximumExactRadius;
    renderer.textureQuality=command.textureQuality.value_or(TextureQuality::Low);
    renderer.environment.effectsEnabled=!command.enabled;
    renderer.environment.clouds=!std::getenv("VOXEL_NO_CLOUDS");
    renderer.environment.contact=std::getenv("VOXEL_CONTACT")!=nullptr;
    renderer.frustumCullingEnabled = command.frustumCullingEnabled;
    if (command.enabled) {
        renderer.verticalFovDegrees=workloadSpec->verticalFovDegrees;
        renderer.nearPlane=workloadSpec->nearPlane;
        renderer.farPlane=workloadSpec->farPlane;
    }
    if (!initializeRenderer(renderer, world)) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    if(terrainGameplay&&hasSignedTerrain(terrainSettings.profile)) {
        for(int i=0;i<128&&!volumeWindowReady(renderer,stream.center);++i)
            if(!updateVolumeRenderer(renderer,stream.regions,stream.center,player.feet,64)){shutdownRenderer(renderer);glfwDestroyWindow(window);glfwTerminate();return 1;}
    }
    std::cout << "Frustum culling: " << (renderer.frustumCullingEnabled ? "on" : "off") << '\n';
    if (command.enabled) {
        const int result=runRenderBenchmark(window,renderer,command,BenchmarkPlan{});
        shutdownRenderer(renderer);
        glfwDestroyWindow(window);
        glfwTerminate();
        return result;
    }

    if (!terrain && !resetPlayerPose(world, player, camera, nullptr)) {
        std::cerr << "Failed to place the player in a known free spawn volume" << '\n';
        shutdownRenderer(renderer);
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
    PlayerPhysicsState physics;
    InputState input;
    input.developer=command.developer||!terrain;
    auto session=loaded.session.value_or(survival::Session{});
    input.invertY=command.invertY||(session.invertY&&!command.normalY);
    input.toggleSprint=command.toggleSprint||(session.toggleSprint&&!command.holdSprint);
    renderer.environment.clock.phase=session.phase;
#ifdef VOXEL_STUDIO_RECIPES
    if(recipePath){
        input.developer=input.studioFlight=input.flightEnabled=true;
        setPlayerFlying(physics,true);
    }
#endif
    survival::ToolChoice tools{session.manualTool};
    survival::Mining mining;
    auto drops=loaded.ground;
    auto& tapMining=session.tapMining;
    std::string notice;
    double noticeTime=0;
    const auto notifyPlayer=[&](std::string message){
        notice=std::move(message);
        noticeTime=2.5;
        std::cout<<notice<<std::endl;
    };
    auto& inventory=session.inventory;
    auto& shortcuts=session.shortcuts;
    input.hotbar.selected=shortcuts.selected();
    input.placementType=input.hotbar.block();
    const auto heldTorch=[&]{
        return shortcuts.item()==survival::Item::Torch &&
            (input.developer||inventory.count(survival::Item::Torch));
    };
    input.viewDistance=command.viewDistance.value_or(DefaultViewChunks);
    attachInput(window, input);
    std::cout << (input.developer?"Developer mode":"Survival mode") << '\n';
    if(!input.developer){
        std::cout<<"Mining: "<<(tapMining?"tap":"hold")<<" LMB, B switches input, T toggles auto tools, "
                 <<"V cycles tools, P makes planks, K equips a starter tool\n";
    }
    std::cout << "Controls: click to capture; LMB break; RMB place; 1-9 or wheel select; 9 Torch (held light and flame); WASD walks; Shift sprints; Space jumps; Escape releases; developer only R resets and double Space toggles flight; F3 toggles stats; F3+J toggles streaming diagnostics; F4 changes stats size; F10 toggles visual interpolation; F12 increases view distance, Shift-F12 decreases it" << '\n';

#ifdef VOXEL_ENABLE_MESH_EDIT_DEMO
    MeshEditDemoState meshDemo;
    std::cout << "Mesh demo: F5 top block; F6 boundary block; F7 region; F8 reset fixture" << '\n';
#endif
    TerrainLoading loading;
    StreamStatus streamStatus = StreamStatus::Stable;
    bool applicationFailed = false;
    bool selectionPrintWasDown = false;
    std::cout << "Selection: center aim; reach " << BlockSelectionReach << "; F9 prints the current result" << '\n';

    // Separate camera timing from measured presentation intervals
    PerformanceState performance;
    FrameStatistics displayedStats;
    StatsOverlay overlay;
    HotbarOverlay hotbarOverlay;
    if(!hotbarOverlay.initialize()){detachInput(window,input);shutdownRenderer(renderer);glfwDestroyWindow(window);glfwTerminate();return 1;}
#ifdef VOXEL_STUDIO_RECIPES
    if(studyProbe)glfwSetWindowShouldClose(window,GLFW_TRUE);
#endif

    TorchRenderer torches;
    bool torchSceneDirty=true;
    LocalLighting localLighting;
    WaterSimulation waterSimulation;
    StaticLighting staticLighting;
    std::size_t torchStaticRevision=0;
    // Complete initial sky coverage during loading, before the first interactive frame.
    const auto initialView=samplePlayerView(world,player,physics,false);
    if(!localLighting.update(renderer,world,terrain?&stream.regions:nullptr,initialView.eye,heldTorch(),true)){
        localLighting.release();hotbarOverlay.release();torches.release();shutdownRenderer(renderer);glfwDestroyWindow(window);glfwTerminate();return 1;
    }
    if(!torches.initialize()||!torches.rebuild(world)){hotbarOverlay.release();detachInput(window,input);shutdownRenderer(renderer);glfwDestroyWindow(window);glfwTerminate();return 1;}
    SessionLog sessionLog;
    std::ostringstream sessionContext;
#ifdef VOXEL_STUDIO_RECIPES
    if(recipePath){
        const auto* study=studio::study(terrainSettings);
        sessionContext<<"# recipe="<<sessionFileSignature(recipePath)<<"; origin_x="<<study->originX
                      <<"; origin_z="<<study->originZ<<"; recipe_schema="<<studyRecipe.schema<<"\n";
    }
#endif
    sessionContext<<"# format=voxel-session-v4; timings=raw host milliseconds; swap includes presentation wait\n"
        <<"# executable="<<sessionExecutableIdentity(argv[0])<<"\n# build="<<VoxelBuildConfiguration
        <<"; configure_revision="<<VoxelSourceRevisionAtConfigure<<"; configure_tree="<<VoxelSourceTreeAtConfigure
        <<"\n# renderer="<<glGetString(GL_RENDERER)<<"; driver="<<glGetString(GL_VERSION)
        <<"\n# profile="<<terrainName(terrainSettings.profile)<<"; generator="<<unsigned(terrainSettings.profile)
        <<"; seed="<<terrainSettings.seed<<"; initial_view="<<input.viewDistance<<"; textures="<<int(renderer.textureQuality)
        <<"; vsync=1; toggle_bits=effects,lighting,fog,sky,held,interpolation\n# command=";
    for(int i=0;i<argc;++i)sessionContext<<'"'<<argv[i]<<'"'<<' ';
    sessionContext<<'\n';
    sessionLog.start("benchmark-results/sessions",sessionContext.str());
    bool refreshOverlay = true;
    double previousTime = glfwGetTime();
    double previousFrameEnd = 0.0;
    bool hasFrameBaseline = false;
    bool performancePaused = false;
    glfwSetWindowTitle(window, "Voxel Lab | warming up");

    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        SessionFrame sessionFrame;
        const double sessionFrameStart=glfwGetTime();
        auto sessionLap=std::chrono::steady_clock::now();
        const auto stage=[&](std::size_t index){const auto now=std::chrono::steady_clock::now();sessionFrame.stages[index]=std::chrono::duration<double,std::milli>(now-sessionLap).count();sessionLap=now;};
        const auto nativePrimedBefore=renderer.volumeCpuCache.primedColumns;
        const auto lightReadsBefore=localLighting.sourceChunkReads,lightRebuildsBefore=localLighting.rebuilds;
        glfwPollEvents();
        if (glfwWindowShouldClose(window) == GLFW_TRUE) {
            break;
        }
        const double now = glfwGetTime();
        const double elapsedSeconds = now - previousTime;
        previousTime = now;
        int frameBufferWidth = 0;
        int frameBufferHeight = 0;
        glfwGetFramebufferSize(window, &frameBufferWidth, &frameBufferHeight);
        const bool interpolationWasEnabled = input.interpolationEnabled;
        if (!updateInput(window, input, camera, elapsedSeconds, frameBufferWidth, frameBufferHeight)) {
            mining={};
            if (!performancePaused) {
                resetPerformanceWindow(performance);
                displayedStats = {};
                refreshOverlay = true;
                glfwSetWindowTitle(window, "Voxel Lab | paused");
                performancePaused = true;
            }
            hasFrameBaseline = false;
            pausePlayerPhysics(physics);
            glfwWaitEventsTimeout(0.1);
            previousTime = glfwGetTime();
            continue;
        }
        stage(0);
        if(input.barRequested){
            shortcuts.combat=!shortcuts.combat;
            input.hotbar.selected=shortcuts.selected();
            input.hotbar.nameSeconds=input.hotbar.wheelRemainder=0;
            input.placementType=input.hotbar.block();
        }else shortcuts.select(input.hotbar.selected);
        if(!input.developer&&!shortcuts.combat&&!input.barRequested){
            if(input.toolPressed[0]){
                shortcuts.automaticTools=!shortcuts.automaticTools;
                notifyPlayer(shortcuts.automaticTools?"Automatic tools":"Manual tools");
            }
            if(input.toolPressed[1]){
                shortcuts.automaticTools=false;
                tools.next();
                notifyPlayer(std::string("Manual tool - ")+survival::toolLabel(tools.manual));
            }
            if(input.toolPressed[2]){
                const auto kind=tools.manual==survival::Tool::Hand?survival::Tool::Pick:tools.manual;
                std::cout<<(survival::craftStarter(inventory,kind)?"Equipped ":"Craft unavailable: ")
                         <<survival::toolLabel(kind)<<'\n';
            }
        }
        if(shortcuts.combat||input.barRequested)input.editAction=EditAction::None;
        if(!shortcuts.combat&&!input.barRequested&&!input.developer&&input.craftRequested)std::cout<<(craftOakPlanks(inventory)?"Crafted 4 Oak Planks":"Crafting requires one Oak Log and inventory space")<<'\n';
        renderer.animationSeconds=advanceEffectClock(renderer.animationSeconds,input.frameSeconds);
        renderer.vegetationMode=VegetationQuality(input.vegetationMode);
        renderer.environment.effectsEnabled=input.effectsEnabled;
        renderer.environment.lightingEnabled=input.lightingEnabled;
        renderer.environment.fogEnabled=input.fogEnabled;
        renderer.environment.skyEnabled=input.skyEnabled;
        renderer.environment.clock.running=input.dayCycleEnabled;
        if(!advanceDayClock(renderer.environment.clock,input.frameSeconds)) {
            std::cerr << "Invalid day-clock interval\n";applicationFailed=true;break;
        }
        if (performancePaused) {
            glfwSetWindowTitle(window, "Voxel Lab | warming up");
            performancePaused = false;
        }

#ifdef VOXEL_ENABLE_MESH_EDIT_DEMO
        updateMeshEditDemo(window, meshDemo, world);
#endif

        if (interpolationWasEnabled != input.interpolationEnabled) {
            invalidatePlayerHistory(physics);
            std::cout << "Visual interpolation: " << (input.interpolationEnabled ? "on" : "off") << '\n';
        }
        if (!world.changes.chunks.empty()) invalidatePlayerHistory(physics);

        // Fixed-step body physics follows development edits; reset never teleports into a solid
        if (input.resetRequested) {
            loading.cancel();
            if (resetPlayerPose(world, player, camera, terrain)){physics = {};input.flightEnabled=false;input.flightTap={};input.requestedVelocity={};torchSceneDirty=true;localLighting.invalidateAll();staticLighting.invalidateAll();}
            else std::cerr << "Reset rejected: spawn volume is blocked or unavailable" << '\n';
            pausePlayerPhysics(physics);
        }
        if(input.flightChanged&&!input.resetRequested){setPlayerFlying(physics,input.flightEnabled);std::cout<<"Flight: "<<(physics.flying?"on":"off")<<'\n';}
        if(input.resetRequested){input.flightEnabled=false;input.flightTap={};input.requestedVelocity={};}
        if (!input.mouseCaptured) physics.jumpPending = false;
        if(input.studioFlight && !physics.flying){
            input.flightEnabled=true;
            setPlayerFlying(physics,true);
        }
        PlayerPhysicsResult simulation = advancePlayerPhysics(world, player, physics, input.requestedVelocity,
            input.jumpRequested && !input.resetRequested, input.resetRequested ? 0.0 : input.frameSeconds,CollisionDefaultCellLimit,input.mouseCaptured&&input.jumpKeyWasDown,input.swim);
        if (simulation.status != PlayerPhysicsStatus::Completed
            && simulation.motion.status == PlayerMoveStatus::InitialBlocked) {
            loading.cancel();
            std::cerr << "Current player volume became blocked or unknown; trying the safe spawn" << '\n';
            if (resetPlayerPose(world, player, camera, terrain)) {
                physics = {};input.flightEnabled=false;input.flightTap={};input.requestedVelocity={};torchSceneDirty=true;localLighting.invalidateAll();staticLighting.invalidateAll();
                simulation = advancePlayerPhysics(world, player, physics, {}, false, 0.0);
            }
        }
        if (simulation.status != PlayerPhysicsStatus::Completed) {
            std::cerr << "Failed to update player physics safely" << '\n';
            applicationFailed = true;
            break;
        }
        stage(1);
        // Shift from the confirmed body before sampling the visual eye or accepting edits.
        if (terrain) {
            const auto status = advanceTerrainLoading(loading, stream, renderer, player,nullptr,
                {input.requestedVelocity[0],physics.flying?input.requestedVelocity[1]:physics.verticalVelocity,input.requestedVelocity[2]});
            if (status == StreamStatus::Updated) {invalidatePlayerHistory(physics);torchSceneDirty=true;}
            if (status != streamStatus && status != StreamStatus::Stable && status != StreamStatus::Updated
                && status != StreamStatus::Preparing && status != StreamStatus::Ready)
                std::cerr << "Terrain shift deferred: " << streamStatusName(status) << '\n';
            streamStatus = status;
        }
        stage(2);
        const auto& motion = simulation.motion;
        // Freeze one visual origin for this frame; edits protect both physical and displayed volumes
        const PlayerView view = samplePlayerView(world,player,physics,input.interpolationEnabled);
        if (!syncCameraView(camera,view)) {
            std::cerr << "Failed to construct a safe player view" << '\n';
            applicationFailed = true;
            break;
        }

        renderer.submerged=waterAtPoint(world,view.eye);

        noticeTime-=input.frameSeconds;
        if(!input.developer&&!drops.entries.empty()){
            const auto count=drops.advance(world,inventory,player.feet,unsigned(simulation.ticks));
            if(count)notifyPlayer("Collected "+std::to_string(count));
        }
        if(!input.developer){
            if(!input.mouseCaptured||input.barRequested||shortcuts.combat||input.rightMouseWasDown||
                input.toolPressed[0]||input.toolPressed[1]||input.toolPressed[2]||input.toolPressed[3]){
                mining={};
                if(input.editAction==EditAction::Break)input.editAction=EditAction::None;
                if(input.toolPressed[3]&&!shortcuts.combat){
                    tapMining=!tapMining;
                    notifyPlayer(tapMining?"Tap mining":"Hold mining");
                }
            }else if(mining.active||input.editAction==EditAction::Break){
                const auto aim=cameraForward(camera);
                const auto hit=castBlockRay(world,view.eye,{aim.x,aim.y,aim.z},BlockSelectionReach);
                const auto event=mining.update(hit,tools.resolve(inventory,shortcuts,hit.type),
                    input.editAction==EditAction::Break,input.leftMouseWasDown,tapMining,unsigned(simulation.ticks));
                input.editAction=event==survival::Strike::Allowed?EditAction::Break:EditAction::None;
                if(event==survival::Strike::Recoil)notifyPlayer("Recoil - stronger pickaxe required");
                if(event==survival::Strike::WrongTool)notifyPlayer("Pickaxe required");
            }
        }

        // Recheck the target immediately before committing the edit.
        if (input.editAction != EditAction::None) {
            const glm::vec3 forwardEdit=cameraForward(camera);
            const RayVector direction{forwardEdit.x,forwardEdit.y,forwardEdit.z};
            survival::Rewards rewards;
            if(input.editAction==EditAction::Break){
                const auto hit=castBlockRay(world,view.eye,direction,BlockSelectionReach);
                rewards=survival::harvestRewards(world,hit);
                if(!input.developer&&!mining.matches(hit))input.editAction=EditAction::None;
            }
            const auto apply=[&](BlockType block){
                return applyPlayerViewEdit(world,player,physics,input.interpolationEnabled,
                    input.editAction,direction,block);
            };
            EditResult edit;
            if(!input.developer&&input.editAction==EditAction::Place){
                const auto hit=castBlockRay(world,view.eye,direction,BlockSelectionReach);
                edit=survival::placeFromStorage(inventory,drops,shortcuts.item(),hit,apply);
                if(edit.status==EditStatus::NoAction)notifyPlayer("No material in storage");
            }else if(!input.developer&&input.editAction==EditAction::Break){
                const auto result=survival::harvestToGround(world,drops,inventory,mining,rewards,
                    [&]{return apply(input.placementType);});
                edit=result.edit;
                if(result.groundFull)notifyPlayer("Ground item limit. Collect nearby items first.");
                if(result.wear==survival::Wear::Broken)notifyPlayer("Tool broken");
                if(result.wear==survival::Wear::Low)notifyPlayer("Tool almost broken - 5 uses or fewer");
            }else edit=apply(input.placementType);
            std::cout << formatEditResult(edit) << '\n';
            if(edit.status==EditStatus::Applied){
                waterSimulation.notify(edit.position);torchSceneDirty=true;
                localLighting.invalidate(edit.position,edit.before,edit.after);
                staticLighting.invalidate(edit.position);
            }
            // Reverting the last edit in a region can free a cache slot.
            if (terrain && edit.status == EditStatus::Applied) {
                if(rewards.torches)loading.cancel();
                for(unsigned n=0;n<rewards.torches;++n){
                    const auto p=rewards.mounts[n];
                    localLighting.invalidate(p,BlockType::Torch,BlockType::Air);
                    staticLighting.invalidate(p);
                    waterSimulation.notify(p);
                    if(!refreshVolumeEdit(renderer,stream.regions,p)){applicationFailed=true;break;}
                    invalidateHorizon(renderer.horizon,p);
                }
                if(applicationFailed)break;
                invalidatePlantPlacement(renderer.plantPlacementCache,edit.position);
                {renderer.featuresDirty=true;renderer.waterEffectsDirty=true;}
                if(!refreshVolumeEdit(renderer,stream.regions,edit.position)){applicationFailed=true;break;}
                invalidateHorizon(renderer.horizon,edit.position);
                if(!rebaseTerrainEdit(loading,edit.position,edit.before,edit.after))loading.cancel();
                stream.blockedTarget.reset();
                streamStatus = StreamStatus::Stable;
            }
            if (edit.status == EditStatus::AllocationFailed) {
                applicationFailed = true;
                break;
            }
        }

        // Bound liquid ticks and coalesce changed native slices before uploading.
        waterSimulation.observe(world);
        const auto waterStep=waterSimulation.advance(world,input.frameSeconds);
        if(!waterStep.changes.empty()){
            std::vector<GridPosition> fluidEdits;
            for(const auto& cell:waterStep.changes){
                fluidEdits.push_back(cell.position);
                if(isTorch(cell.before)){torchSceneDirty=true;localLighting.invalidate(cell.position,cell.before,cell.after);staticLighting.invalidate(cell.position);}
                if(terrain){
                    invalidateHorizon(renderer.horizon,cell.position);
                    if(!rebaseTerrainEdit(loading,cell.position,cell.before,cell.after))loading.cancel();
                }
            }
            renderer.waterEffectsDirty=true;
            if(terrain){
                stream.blockedTarget.reset();
                if(!refreshVolumeFluids(renderer,stream.regions,fluidEdits)){applicationFailed=true;break;}
            }
        }
        MeshUpdateStats meshUpdates;
        if (!synchronizeMeshes(renderer, world, meshUpdates)) {
            std::cerr << "Failed to synchronize changed chunk meshes" << '\n';
            applicationFailed = true;
            break;
        }
#ifdef VOXEL_ENABLE_MESH_EDIT_DEMO
        if (meshUpdates.queuedChunks != 0) {
            std::cout << "Mesh updates: queued " << meshUpdates.queuedChunks
                << "; rebuilt " << meshUpdates.rebuiltChunks << "; uploaded " << meshUpdates.uploadedMeshes
                << "; removed " << meshUpdates.removedMeshes << '\n';
        }
#endif
        // The camera uses render coordinates; the read-only query uses global block coordinates
        const CollisionVector origin = view.eye;
        const glm::vec3 forward = cameraForward(camera);
        const RaycastResult selection = castBlockRay(world, origin, {forward.x, forward.y, forward.z}, BlockSelectionReach);
        const bool printSelection = glfwGetKey(window, GLFW_KEY_F9) == GLFW_PRESS;
        if (printSelection && !selectionPrintWasDown) std::cout << "Selection: " << formatRaycastResult(selection)
            << " | framebuffer " << frameBufferWidth << 'x' << frameBufferHeight << '\n';
        if (printSelection && !selectionPrintWasDown) {
            std::cout << "Player feet: " << player.feet[0] << ',' << player.feet[1] << ',' << player.feet[2]
                << " | applied: " << motion.applied[0] << ',' << motion.applied[1] << ',' << motion.applied[2]
                << " | blocked XYZ: " << motion.blocked[0] << motion.blocked[1] << motion.blocked[2]
                << " | obstacle: " << obstacleLabel(motion.lastCollision.status)
                << " | cell queries: " << motion.queriedCells
                << " | flying: " << physics.flying << " | grounded: " << physics.grounded << " | vy: " << physics.verticalVelocity
                << " | support: " << (physics.support == GroundSupport::Solid ? "solid" : physics.support == GroundSupport::Unknown ? "unknown" : "none")
                << " | physics ticks: " << simulation.ticks << " | discarded seconds: " << simulation.discardedSeconds << '\n';
            std::cout << "View feet: " << view.body.feet[0] << ',' << view.body.feet[1] << ',' << view.body.feet[2]
                << " | alpha: " << view.alpha << " | mode: " << playerViewModeName(view.mode)
                << " | view queries: " << view.queriedCells << '\n';
            if (terrain) {
                std::cout << "Terrain regions X: " << stream.center.x - 1 << ".." << stream.center.x
                    << " | Z: " << stream.center.z - 1 << ".." << stream.center.z
                    << " | active: " << countRegions(world) << " | cached: " << stream.regions.inactive.size()
                    << " | status: " << streamStatusName(streamStatus)
                    << " | staged keys: " << loading.meshes.cursor << '/' << loading.meshes.keys.size()
                    << " | staged chunks: " << loading.meshes.stats.rebuiltChunks << '\n';
            }
            std::cout << "Horizon worker: completed " << renderer.horizonCompletedJobs << " | reused " << renderer.horizonReusedJobs
                << " | cancelled " << renderer.horizonCancelledJobs << " | stale " << renderer.horizonStaleJobs
                << " | generated columns sampled/cached " << renderer.horizonSampledColumns << '/' << renderer.horizonCachedColumns << '\n';
            std::cout << "Visual coverage: exact columns " << renderer.volumeColumns.size()
                << " | target " << (renderer.volumeTarget ? renderer.volumeTarget->size() : 0)
                << " | pending slices " << (renderer.volumePendingKey ? 33-renderer.volumeNextIndex : 0)
                << " | far pending " << renderer.horizon.queue.size()-renderer.horizon.cursor
                << " | distant mode " << (renderer.horizon.volumeMode ? "density" : "surface") << '\n';
            for (const auto& mesh:renderer.meshes) {
                Bounds3 rendered;
                if (!translateBounds(mesh.localBounds,{mesh.translation[0],mesh.translation[1],mesh.translation[2]},rendered)) continue;
                std::cout << "Mesh bounds: chunk " << mesh.chunk.x << ',' << mesh.chunk.y << ',' << mesh.chunk.z
                    << " | local min " << mesh.localBounds.min[0] << ',' << mesh.localBounds.min[1] << ',' << mesh.localBounds.min[2]
                    << " | local max " << mesh.localBounds.max[0] << ',' << mesh.localBounds.max[1] << ',' << mesh.localBounds.max[2]
                    << " | render min " << rendered.min[0] << ',' << rendered.min[1] << ',' << rendered.min[2]
                    << " | render max " << rendered.max[0] << ',' << rendered.max[1] << ',' << rendered.max[2] << '\n';
            }
        }
        const bool selectionPrintWasDownForFrame = selectionPrintWasDown;
        selectionPrintWasDown = printSelection;
        if(meshUpdates.rebuiltChunks){renderer.featuresDirty=true;renderer.waterEffectsDirty=true;torchSceneDirty=true;}
        stage(3);
        const auto liveBudget=liveWorkBudget((glfwGetTime()-sessionFrameStart)*1000,loading.job.has_value());
        renderer.asyncNativeEnabled=true;
        if(terrain&&hasSignedTerrain(terrainSettings.profile)&&!updateVolumeRenderer(renderer,stream.regions,stream.center,view.eye,liveBudget.nativeSlices,NativeLiveBudgetMilliseconds)){applicationFailed=true;break;}
        stage(4);
        if(terrain){renderer.horizon.source=&stream.regions;renderer.horizon.exactVoxels=true;renderer.retainHorizonCpuPayload=false;renderer.asyncHorizonEnabled=true;}
        renderer.flight.heading={forward.x,forward.z};
        if(terrain && !updateHorizonRenderer(renderer,terrainSettings,stream.center,view.eye,input.viewDistance,liveBudget.horizonJobs,input.frameSeconds)) {
            std::cerr << "Failed to prepare distant terrain\n";applicationFailed=true;break;
        }
        stage(5);
        renderer.showChunkBorders=input.showChunkBorders;
        if(input.showChunkBorders&&!updateChunkBorders(renderer,terrain?stream.center:GridPosition{})){applicationFailed=true;break;}
        const auto debugView=inspectDebugView(player.feet,{forward.x,forward.y,forward.z},camera.pitchDegrees);
        if(printSelection&&!selectionPrintWasDownForFrame) {
            std::cout<<formatDebugView(debugView)<<'\n';
            if(terrain&&debugView.valid) {
                const auto surface=inspectSurface(terrainSettings,debugView.block.x,debugView.block.z);
                if(surface.supported)std::cout<<"Generated surface: "<<surfaceBiomeName(surface.fields.biome)
                    <<" | "<<surfaceFeatureName(surface.feature)<<" | Y "<<surface.height
                    <<" | slope "<<surface.slope<<" | moisture "<<surface.fields.moisture<<'\n';
            }
        }
        if(terrain&&!updateSurfaceFeatures(renderer,stream.regions,view.eye)){applicationFailed=true;break;}
        stage(6);
        if(terrain&&!updateWaterEffects(renderer,world,view.eye)){applicationFailed=true;break;}
        stage(7);
        if(!terrain&&meshUpdates.rebuiltChunks){localLighting.invalidateAll();staticLighting.invalidateAll();}
        const auto staticBegin=std::chrono::steady_clock::now();
        if(!staticLighting.update(renderer,world,terrain?&stream.regions:nullptr,view.eye)){applicationFailed=true;break;}
        const double staticMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-staticBegin).count();
        sessionFrame.stages[13]=staticMs;
        const bool lightDirty=torchSceneDirty;
        if(!localLighting.updateAsync(renderer,world,terrain?&stream.regions:nullptr,view.eye,heldTorch(),lightDirty,input.frameSeconds)){applicationFailed=true;break;}
        stage(8);sessionFrame.stages[8]-=staticMs;
        if(torchSceneDirty||torchStaticRevision!=staticLighting.sceneRevision){if(!torches.rebuild(staticLighting.torches())){applicationFailed=true;break;}torchSceneDirty=false;torchStaticRevision=staticLighting.sceneRevision;}
        stage(9);
        renderer.pickups.clear();
        for(const auto& e:drops.entries){
            if(survival::squaredDistance(player.feet,e.position)>48*48||
               queryWorldBox(world,e.bounds()).status!=CollisionStatus::Clear)continue;
            renderer.pickups.push_back({e.position,survival::pickupMaterial(e.stack.item)});
        }
        renderer.impactStage=mining.matches(selection)&&!isTorch(selection.type)?mining.stage():0;
        RenderCounters counters = drawFrame(renderer, camera, selection, frameBufferWidth, frameBufferHeight);
        if (printSelection && !selectionPrintWasDownForFrame) {
            std::cout << "Chunk meshes: considered " << counters.meshesConsidered << "; submitted "
                << counters.meshesSubmitted << "; culled " << counters.meshesCulled
                << " | frustum " << (renderer.frustumCullingEnabled ? "on" : "off") << '\n';
        }
        stage(10);
        if (input.showStats) {
            StreamingDiagnostics streaming;
            if(refreshOverlay&&input.streamingStats)streaming={input.viewDistance,renderer.horizonCoverage.presented,verifiedResidentHorizonCoverage(renderer.horizonCoverage),
                renderer.volumeColumns.size(),renderer.horizon.queue.size()-renderer.horizon.cursor,renderer.horizonWorker?renderer.horizonWorker->outstanding():0,
                renderer.horizonReusedJobs,renderer.horizonCancelledJobs,terrain&&volumeWindowReady(renderer,stream.center)};
            if (refreshOverlay && !overlay.refresh(makeStatsPanel(displayedStats, player.feet,input.extendedStats?&debugView:nullptr,input.streamingStats?&streaming:nullptr))) {
                std::cerr << "Statistics display unavailable\n";
                input.showStats = false;
            }
            refreshOverlay = false;
            if (input.showStats) overlay.draw(frameBufferWidth, frameBufferHeight, input.largeStats);
        } else {
            refreshOverlay = true;
        }
        const auto torchDrawBegin=std::chrono::steady_clock::now();
        torches.draw(camera,frameBufferWidth,frameBufferHeight,heldTorch(),renderer.animationSeconds,counters,&renderer);
        const double torchDrawMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-torchDrawBegin).count();
        sessionFrame.stages[9]+=torchDrawMs;
        const auto panelArea=statsPanelArea(frameBufferWidth,frameBufferHeight,input.largeStats);
        const int reservedStats=input.showStats&&panelArea.scale?StatsPanel::width*panelArea.scale+16:0;
        input.hotbar.unavailable=shortcuts.unavailable(inventory,input.developer);
        input.hotbar.combat=shortcuts.combat;
        hotbarOverlay.draw(input.hotbar,frameBufferWidth,frameBufferHeight,reservedStats);
        stage(11);sessionFrame.stages[11]-=torchDrawMs;
        glfwSwapBuffers(window);
        stage(12);
        const double frameEnd = glfwGetTime();

        sessionFrame.rawInterval=hasFrameBaseline?frameEnd-previousFrameEnd:frameEnd-sessionFrameStart;
        sessionFrame.activeInterval=input.frameSeconds;
        sessionFrame.x=view.eye[0];sessionFrame.y=view.eye[1];sessionFrame.z=view.eye[2];
        sessionFrame.view=input.viewDistance;sessionFrame.width=frameBufferWidth;sessionFrame.height=frameBufferHeight;
        sessionFrame.toggles=int(input.effectsEnabled)|(int(input.lightingEnabled)<<1)|(int(input.fogEnabled)<<2)|(int(input.skyEnabled)<<3)|(int(heldTorch())<<4)|(int(input.interpolationEnabled)<<5);
        sessionFrame.coverage=renderer.horizonCoverage.presented;sessionFrame.prepared=renderer.horizonCoverage.prepared;sessionFrame.fallback=renderer.horizonCoverage.fallback;
        sessionFrame.draws=counters.drawCalls;sessionFrame.triangles=submittedTriangles(counters);
        sessionFrame.lightReads=localLighting.sourceChunkReads-lightReadsBefore;sessionFrame.lightRebuilds=localLighting.rebuilds-lightRebuildsBefore;
        sessionFrame.roofPending=localLighting.pendingColumns;sessionFrame.nativePending=renderer.volumePendingKey?33-renderer.volumeNextIndex:0;sessionFrame.farPending=renderer.horizon.queue.size()-renderer.horizon.cursor;
        sessionFrame.staticLight={double(staticLighting.stats.knownSources),double(staticLighting.stats.selectedSources),double(staticLighting.stats.catalogCandidates),double(staticLighting.stats.catalogDrops),double(staticLighting.stats.unsupportedSources),double(staticLighting.stats.sourceOverflow),double(staticLighting.stats.outsideWindow),double(staticLighting.stats.pendingSources),double(staticLighting.stats.pendingPages),double(staticLighting.stats.pages),double(staticLighting.stats.pageOverflow),double(staticLighting.stats.pageCapacity),double(staticLighting.stats.sourceBuilds),double(staticLighting.stats.pageUploads),double(staticLighting.stats.sourceEvictions),double(staticLighting.stats.pageEvictions),double(staticLighting.stats.scannedCells),double(staticLighting.stats.composedCells),double(staticLighting.stats.cpuPayloadBytes),double(staticLighting.stats.gpuPayloadBytes),double(staticLighting.stats.discoveryMilliseconds),double(staticLighting.stats.buildMilliseconds),double(staticLighting.stats.pageMilliseconds)};
        sessionFrame.flight={camera.yawDegrees,camera.pitchDegrees,renderer.verticalFovDegrees,
            double(renderer.volumeRevision),double(localLighting.lightRevision()),double(localLighting.skyRevision())};
        sessionFrame.motion={renderer.environment.clock.phase,physics.verticalVelocity,double(physics.grounded),double(physics.flying),double(physics.support==GroundSupport::Unknown||simulation.motion.unknown[1]),double(simulation.ticks),double(renderer.volumeCpuCache.primedColumns>=nativePrimedBefore?renderer.volumeCpuCache.primedColumns-nativePrimedBefore:renderer.volumeCpuCache.primedColumns)};
        sessionLog.record(sessionFrame);
        // Swap-return cadence includes event/input/render work and presentation waits
        if (hasFrameBaseline) {
            recordFrameSample(performance, frameEnd - previousFrameEnd, counters);
            if (performanceReportReady(performance)) {
                std::string title = formatPerformanceTitle(performance.window) + " | " + formatRaycastResult(selection) +
                    (shortcuts.combat ? " | Combat | empty ability "+std::to_string(shortcuts.selected()+1) :
                    " | Build | "+std::string(blockName(input.placementType))+
                    (input.developer?" unlimited":" x"+std::to_string(inventory.count(shortcuts.item())))) + " | interp " + (input.interpolationEnabled ? "on" : "off") + " | fly " + (physics.flying ? "on" : "off") + (physics.fastSwim ? " | fast swim" : "");
                if(!input.developer&&!shortcuts.combat){
                    const auto active=tools.resolve(inventory,shortcuts,selection.type);
                    title+=shortcuts.automaticTools?" | Auto ":" | Manual ";
                    title+=survival::toolLabel(shortcuts.automaticTools?survival::material(selection.type).preferred:tools.manual);
                    if(active==survival::Item::Empty)title+=" (hand)";
                    else{
                        const auto slot=survival::toolSlot(survival::toolKind(active));
                        title+=" "+std::to_string(inventory.equipment[unsigned(slot)].uses)+" uses";
                    }
                }
                if (terrain && streamStatus == StreamStatus::CacheFull) title += " | edited region cache full";
                if(mining.active)title+=" | Mining "+std::to_string(100*mining.elapsed/mining.required)+"%";
                if(noticeTime>0)title+=" | "+notice;
                displayedStats = performance.window;
                refreshOverlay = true;
                glfwSetWindowTitle(window, title.c_str());
                resetPerformanceWindow(performance);
            }
        }
        previousFrameEnd = frameEnd;
        hasFrameBaseline = true;
    }

    std::cout << "Performance summary (active sampled intervals): " << formatPerformanceTitle(performance.session) << " | samples " << performance.session.sampleCount << '\n';

    if(command.saveWorld && terrain && !applicationFailed) {
        WorldSave snapshot;
        session.feet=player.feet;
        session.yaw=camera.yawDegrees;
        session.pitch=camera.pitchDegrees;
        session.phase=renderer.environment.clock.phase;
        session.toggleSprint=input.toggleSprint;
        session.manualTool=tools.manual;
        session.invertY=input.invertY;
        const bool captured=captureWorldSave(stream.regions,snapshot);
        snapshot.session=session;
        snapshot.ground=std::move(drops);
        if(!captured || !(command.resume ? replaceWorldSave(*command.saveWorld,loaded,snapshot)
                                        : writeWorldSave(*command.saveWorld,snapshot))) {
            std::cerr << "World save failed; existing files were preserved\n";
            applicationFailed=true;
        } else std::cout << "World saved successfully\n";
    }

    sessionLog.close();
    staticLighting.release();
    // Shutdown: release GPU resources before destroying the context
    loading.cancel();
    localLighting.release();
    torches.release();
    hotbarOverlay.release();
    overlay.release();
    detachInput(window, input);
    shutdownRenderer(renderer);
    glfwDestroyWindow(window);
    glfwTerminate();
    return applicationFailed ? 1 : 0;
}
