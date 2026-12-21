# VOXEL LAB

A study project focused on learning C++, Computer Graphics, and Game Engines, centered on a game featuring procedural world generation with voxels!

## PROJECT STATUS

World now owns a bounded collection of regions, indexed by global region coordinates in std::map<RegionKey, Region>. Queries cross chunk and region boundaries, including negative coordinates. Region creation and removal are explicit; reads and ordinary writes never create missing regions.

The display fixture remains 5 × 3 × 5 cells with 27 occupied blocks and 48 Air positions. Its global origin is (-2,0,-2), so the platform crosses four regions around zero. These regions reserve 32 chunks and capacity for 131,072 cells. This reserves more storage than the previous single-region fixture; it is a routing/correctness milestone, not a memory optimization. The renderer preserves the same platform, column, framing and shared native 64 × 64 textures.

Each chunk contains 16 × 16 × 16 cells, and each region groups 2 × 2 × 2 chunks. WorldRegionLimit currently allows eight present regions. The map owns its dynamically allocated entries; World copying is disabled to avoid accidental duplication of the collection. Block and coordinate modules remain independent of graphics.

queryBlock distinguishes Available content from RegionMissing. Known Air is therefore separate from absent region data. getBlock remains a convenience for callers intentionally treating missing regions as empty. setBlock requires the destination region to exist. countBlocks counts occupied cells across all present regions, including those outside the display fixture.

CMake now builds voxel_surface for independent CPU face extraction. CTest runs world_data, chunk_data, performance_data and surface_data. I completed the surface checks and repeated Debug/Release, data-only and existing game regressions. The title still reports 27 submitted blocks, 79 draw calls and 324 triangles for the default fixture, plus FPS and frame durations. Input remains time-based free flight with no collision or gravity.

The renderer still scans the small display fixture and submits complete cubes, including internal faces. There is no procedural generation, streaming, persistence or rendering of every present chunk yet. The CPU extractor now produces 78 unit-face descriptors for the fixture, including 25 provisional faces beside missing neighbor data. These descriptors are not consumed by the game renderer yet. Textured GPU mesh construction and reconstruction tracking are the next milestones. No cross-version or Minecraft performance comparison has been made.

## LICENSE AND AUTHORSHIP

Copyright (c) 2026 Vallemoss.

The original project material is available under the custom [Voxel Lab Local Use and Contribution License 1.1](LICENSE). This is source-available software with restricted redistribution.

- You may study, compile, run and locally modify the covered material for your own use, and keep private copies.
- You may create GitHub forks, publish your source changes within those forks and submit pull requests to this repository.
- Other redistribution or republication of covered source, binaries, assets or documentation requires prior written permission, even when credit is provided.
- Preserve copyright, license and authorship notices. Identify your own changes without claiming authorship of the original project or presenting your fork as an official release.
- Third-party components retain their own licenses. I list their notices in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

The full LICENSE defines the permissions and restrictions. My canonical repository is [Vallemoss/voxel-lab](https://github.com/Vallemoss/voxel-lab).

## TECHNICAL DIRECTION

- Write the game and its renderer in C++20.
- Start with OpenGL 3.3 Core features.
- Use GLFW for windows, context creation and input.
- Use GLAD 2 to load OpenGL functions.
- Use GLM for vector, matrix and camera calculations.
- Keep world data independent of rendering details.
- Develop through small, working milestones with explicit tests and Git history.

The long-term performance goal of this project is lower resource consumption in scenarios comparable to Minecraft Java Edition with optimization mods. I have not made that comparison yet. I will document hardware, settings, scene complexity and simulation differences when measuring it.

## VISUAL COMMITMENTS

| Area | Planned direction |
| --- | --- |
| Block surfaces | Pixel art at 64 × 64 texels per full block face, with independent face assignments and shared textures where appropriate. |
| World objects and items | Volumetric models built from block-shaped parts, including flowers, stairs, rails, tools and item previews. |
| Characters and skins | Detailed silhouettes and raised skin layers with thickness, including features such as hair, cuffs and boots. |
| Animation | Expressive poses, weight shifts, anticipation, follow-through and smooth transitions. |
| Lighting | A rich, shader-enhanced voxel landscape, developed through separate lighting, shadow, atmosphere and water milestones. |

Actions & Stuff and Fresh Animations are movement references, and 3D Skin Layers a reference for skin volume. Original models, textures, rigs and animations will be developed.

## ROAD MAP

Features will be checked off after implementing and testing them. Unchecked items are planned work, and I may adjust their order as the project develops.

### Foundation and first frame

- [x] Set up the C++ toolchain and Git repository.
- [x] Initialize GLFW and handle initialization failures.
- [x] Create a window and an OpenGL Core context.
- [x] Report the GLFW and OpenGL context versions.
- [x] Load OpenGL functions with GLAD 2.
- [x] Present a solid-color background.
- [x] Process window events and shut down cleanly.

### Next rendering milestones

- [x] Write vertex and fragment shaders and draw the first triangle.
- [x] Draw an indexed square using two triangles.
- [x] Adjust the rendering viewport when the framebuffer is resized.
- [x] Display the first 64 × 64 pixel-art texture.
- [x] Author block tiles at native 64 × 64 and keep editable masters in a private local art folder.
- [x] Draw a cube with independent materials on its faces.
- [x] Enable depth testing and clear the depth buffer each frame.
- [x] Add explicit model, view and perspective projection transforms.
- [x] Add a controllable 3D camera.
- [x] Base camera movement on elapsed time and normalize combined movement.
- [x] Handle mouse capture, release, focus changes and camera reset.
- [x] Separate camera, input and rendering responsibilities into source and header files.
- [x] Automate the build with CMake and Ninja.
- [x] Run independent world-data tests with CTest in Debug and Release.
- [x] Support a data-only build without game or graphics dependencies.

### Voxel world and interaction

- [x] Define basic block types independently of their meshes.
- [x] Store and draw a small finite block grid with shared geometry and textures.
- [x] Test world access, bounds, initialization and occupied-cell counts independently of graphics.
- [ ] Add block-specific states independently of their meshes.
- [x] Store the finite scene through chunk-backed storage.
- [x] Group chunks into a finite in-memory region.
- [x] Test signed global/local coordinate conversion and chunk/region boundaries.
- [x] Route world queries across a collection of neighboring regions.
- [x] Distinguish known Air from missing region data without allocating on queries.
- [x] Bound explicit region creation and test removal, recreation and cross-region access.
- [x] Extract exposed unit-face descriptors for full opaque cubes on the CPU.
- [x] Test face ownership, materials, directions, provisional boundaries and signed chunk/region seams.
- [ ] Build textured GPU chunk meshes from the verified surface descriptors.
- [ ] Select, break and place blocks.
- [ ] Update affected chunk meshes after edits, including chunk borders.
- [ ] Add partial block shapes and volumetric objects.
- [ ] Add player collision and movement.
- [ ] Add an inventory and item previews.

### Procedural generation and persistence

- [ ] Generate repeatable terrain from a world seed.
- [ ] Add ore distribution.
- [ ] Add biome variation.
- [ ] Save and load worlds.
- [ ] Version save files and test migrations with sample worlds.

### Characters and animation

- [ ] Create an original character model and skeleton.
- [ ] Support skins with raised 3D layers.
- [ ] Implement idle and walk cycles with smooth transitions.
- [ ] Add mining and building actions.
- [ ] Review weight, foot contact and movement timing.

### Lighting, performance and maintenance

- [ ] Add basic material lighting.
- [ ] Add directional sunlight and shadows.
- [ ] Explore atmosphere and water effects with adjustable quality settings.
- [x] Record FPS and average/maximum frame times in a throttled window title and console summary.
- [ ] Export frame-time samples and run summaries for repeatable comparisons.
- [x] Count submitted blocks, draw calls and triangles per frame, and report reserved world-data capacity.
- [ ] Measure process memory and CPU usage with explicitly labeled scopes.
- [ ] Add a compact, toggleable in-game statistics overlay anchored in the bottom-right corner.
- [ ] Add frame-time history graphs and percentile reports.
- [ ] Add asynchronous GPU timing and optional hardware-monitoring integration.
- [ ] Build repeatable frame-time and memory benchmarks.
- [ ] Measure the cost of generating and rebuilding chunks.
- [ ] Optimize confirmed bottlenecks and record before-and-after results.
- [ ] Compare against a documented Minecraft Java setup with optimization mods.
- [ ] Validate releases from a clean checkout.
- [ ] Maintain dependency records, release notes and compatibility tests.

## ENVIRONMENT

- Windows 11.
- GCC 16.2.0 from MSYS2 UCRT64, available on PATH.
- C++20 for project code and C11 for the generated GLAD source.
- CMake 4.5.1 and CTest 4.5.1; the build recipe requires CMake 3.26 or later.
- Ninja 1.13.2.
- GLFW 3.5.1.
- GLAD 2.0.8, generated for OpenGL 3.3 Core with no extensions.
- GLM 1.0.3, installed through MSYS2 UCRT64 and used through its headers.
- stb_image v2.34, pinned to commit 1da9ade1e66195252114f5da497f244704a6c58d and compiled with PNG support only.

The OpenGL context version reported at runtime may be newer than 3.3.

## SETTING UP THE WINDOWS TOOLCHAIN

Install the compiler, build tools, GLFW and GLM from the MSYS2 UCRT64 terminal:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-glfw mingw-w64-ucrt-x86_64-glm
```

Use the UCRT64 packages consistently. With the default installation, add `C:\msys64\ucrt64\bin` to your user PATH and open a new terminal if necessary. The environment section records the versions used for this milestone; package-manager versions may change.

GLAD and stb_image are already included in external/ with their notices. GLFW and GLM are discovered through their installed CMake package configurations.

## GLAD DEPENDENCY

The generated GLAD source and headers are included under `external/glad`.

```text
external/glad/
  include/
    glad/gl.h
    KHR/khrplatform.h
  src/gl.c
```

These files were generated with the [GLAD 2 generator](https://gen.glad.sh/) using these settings.

- Generator set to C/C++.
- API set to gl 3.3 with the Core profile.
- No extensions.
- All optional switches disabled, including loader and header only.

GLFW supplies the function-address lookup used by GLAD. Preserve the notices included in the generated source and headers.

## GLM DEPENDENCY

Using GLM 1.0.3 for vector and matrix calculations, including a right-handed view matrix and a perspective projection with OpenGL's normalized depth range of -1 to +1. The headers are installed in the UCRT64 compiler's standard include path.

GLM is used through its headers, so the build does not require a separate glm.o or -lglm. Its license is preserved in licenses/GLM.txt, and the dependency is listed in THIRD_PARTY_NOTICES.md.

## PROJECT STRUCTURE

```text
voxel-lab/
  CMakeLists.txt
  main.cpp
  src/
    Block.hpp
    Coordinates.hpp
    Coordinates.cpp
    Chunk.hpp
    Chunk.cpp
    Region.hpp
    Region.cpp
    World.hpp
    World.cpp
    Surface.hpp
    Surface.cpp
    Camera.hpp
    Camera.cpp
    Input.hpp
    Input.cpp
    Renderer.hpp
    Renderer.cpp
    Performance.hpp
    Performance.cpp
  tests/
    world_tests.cpp
    chunk_tests.cpp
    performance_tests.cpp
    surface_tests.cpp
  assets/textures/blocks/
  external/glad/
  external/stb/
  licenses/
  README.md
  LICENSE
  THIRD_PARTY_NOTICES.md
```

| Module | Responsibility |
| --- | --- |
| CMakeLists.txt | Build targets, dependency discovery, language standards, options and CTest registration. |
| main.cpp | Window/context setup, frame timing, orchestration and shutdown order. |
| Block | Shared prototype cell types; independent of storage and rendering. |
| Coordinates | Integer grid positions and signed block/chunk/region address conversion. |
| Chunk | Fixed cell storage with checked local block access and occupied-cell counts. |
| Region | Positioned chunk grouping; resolves global block coordinates within that region. |
| World | Owned region collection, explicit allocation/removal, global queries with availability status, fixture initialization and world-wide occupied-cell counts. |
| Camera | Pose, direction, normalized movement and rotation math; depends on GLM. |
| Input | Keyboard/mouse controls, capture, focus and activity state; applies changes to the camera. |
| Renderer | Shaders, textures, shared geometry, transforms, world drawing, per-frame submission counters and GPU resource cleanup. |
| Performance | Frame-duration aggregation, report/session statistics and English diagnostic formatting; standard-library only. |
| Surface | CPU unit-face descriptors for a target chunk, using global World neighbors and explicit missing/out-of-range policies. |
| tests/world_tests.cpp | Missing/known data, region collection limits/lifetime, signed border routing, extreme coordinates and fixture regressions. |
| tests/chunk_tests.cpp | Chunk/region storage, signed conversions, boundary and invalid-write checks. |
| tests/performance_tests.cpp | Deterministic timing, counter, report reset, formatting and invalid-sample checks. |
| tests/surface_tests.cpp | Opaque occlusion, descriptor validity, seam ownership, missing-neighbor transitions, complete chunks and coordinate boundaries. |

Only runtime assets are included in this public tree. I keep editable art masters locally under art/textures/blocks/, which is ignored by Git and backed up separately. They are not required to build or run the program.

Headers declare interfaces and shared types. Each implementation is compiled separately and linked once. Personal checkpoint guides and reference solutions remain outside this repository.

## BUILD, TEST AND RUN

Close the corresponding game executable before rebuilding. Run these commands one at a time from PowerShell in the project root and check `$LASTEXITCODE` after each process; continue when it is 0.

### Debug

Configure the Ninja build with the UCRT64 compilers and installed package prefix:

```powershell
cmake -S . -B build/debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DCMAKE_PREFIX_PATH=C:/msys64/ucrt64 -DBUILD_TESTING=ON -DVOXEL_BUILD_GAME=ON
```

Build and run all four registered data tests:

```powershell
cmake --build build/debug --parallel 2
ctest --test-dir build/debug --output-on-failure --no-tests=error
```

Expected: world_data, chunk_data, performance_data and surface_data pass; four tests are executed and CTest returns 0. Launch the game from the project root:

```powershell
.\build\debug\voxel.exe
```

The executable path does not change its working directory. The game still loads assets/textures/blocks/ relative to that directory, so start it from the project root. Assets are not copied into build/. A root-level voxel.exe left from manual compilation is a different build output.

### Release

Use a separate build directory:

```powershell
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DCMAKE_PREFIX_PATH=C:/msys64/ucrt64 -DBUILD_TESTING=ON -DVOXEL_BUILD_GAME=ON
cmake --build build/release --parallel 2
ctest --test-dir build/release --output-on-failure --no-tests=error
.\build\release\voxel.exe
```

Release uses the toolchain's optimized configuration. world_tests, chunk_tests, performance_tests and surface_tests add -UNDEBUG after the configuration flags to keep assert active, including in Release. The scene and control rules remain the same; build configuration alone is not a performance benchmark.

### Incremental builds and target options

After editing source, build again and run the tests. Ninja rebuilds the affected translation units and dependent targets; an unchanged build reports no work to do. Include dependencies track header changes. Register a new .cpp in the appropriate CMake target when adding source files.

World.cpp, Coordinates.cpp, Chunk.cpp and Region.cpp belong to voxel_world. Each is compiled once per configuration for reuse by the game, world_tests and chunk_tests. Performance.cpp is compiled in voxel_diagnostics, shared by the game and performance_tests. Surface.cpp is compiled in voxel_surface, which publicly depends on voxel_world and is consumed by surface_tests. The game does not link voxel_surface yet. GLAD is compiled as C11; stb_image is implemented in one C++ translation unit. Imported glfw/glm targets provide their usage requirements, including GLFW_DLL from the installed glfw target. The game defines GLFW_INCLUDE_NONE.

| Option | Default used here | Purpose |
| --- | --- | --- |
| CMAKE_BUILD_TYPE | Debug or Release in separate directories | Select configuration-specific compiler options. |
| BUILD_TESTING | ON | Build the world, chunk, performance and surface test executables and register their four CTest cases. |
| VOXEL_BUILD_GAME | ON | Build the OpenGL application and its dependencies. Set OFF for data-only work. |

Build caches belong to their build directories. Use a new directory under build/ when selecting a different compiler or generator. The UCRT64 PATH entry supplies the GLFW DLL and compiler runtime libraries for this setup. PNG edits take effect after restarting the application.

## DATA TESTS

CTest runs four independent executables from the selected build directory. Add -V to see their output on success:

```powershell
ctest --test-dir build/debug -V --no-tests=error
```

With the default dimensions, the output includes:

```text
World tests passed; scene cells: 75; scene blocks: 27; regions: 4
Chunk data tests passed; cells per chunk: 4096; chunks per region: 8; cells per region: 32768
Performance tests passed; aggregation, counters, reset and invalid samples
Surface fixture: 27 blocks; 78 faces; 25 missing-neighbor faces
Surface tests passed; descriptors, opaque neighbors, seams, provisional faces and coordinate bounds
```

world_data checks empty collections, known Air versus RegionMissing, read/write operations without implicit allocation, duplicate region requests without data loss, border routing on every axis, distinct region keys, neighbor availability, the region limit, removal/recreation, int extremes and repeatable fixture initialization. Writes to present cells outside the displayed fixture now participate in the world-wide occupied-cell count.

chunk_data checks positive/negative boundaries, INT_MIN/INT_MAX conversion, recomposition using a wider integer type, complete chunk and region cell access, invalid writes without storage changes, replacement/removal and adjacent regions.

performance_data checks empty statistics, unequal frame durations, elapsed-time aggregation, maximum duration, last-frame counters, report readiness, report-window reset without session loss, English formatting and rejection of nonpositive/nonfinite samples. A 250 ms sample remains 250 ms rather than being capped by camera timing.

surface_data checks absent versus known-empty targets, descriptor uniqueness, global owner addresses, material and direction correctness, opaque Grass/Dirt occlusion, diagonal contact, positive/negative chunk and region seams on every axis, missing-neighbor transitions, full chunks and covered halos, coordinate extremes and the 78-face fixture. The tests verify the actual descriptors as well as totals.

These tests do not open a window or depend on GLFW, GLAD, GLM, stb_image or runtime assets. Build before testing after source changes. CTest treats nonzero process status as failure; --no-tests=error also rejects an empty test run.

For a configuration that needs only world data, diagnostics and CPU surfaces:

```powershell
cmake -S . -B build/data-only -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DVOXEL_BUILD_GAME=OFF -DBUILD_TESTING=ON
cmake --build build/data-only --parallel 2
ctest --test-dir build/data-only --output-on-failure --no-tests=error
```

This mode skips graphics-package discovery and game targets. It builds voxel_world, voxel_diagnostics and voxel_surface plus all four test executables, with no voxel.exe or graphics dependencies.

### Addressing and storage contracts

| Layer | Address passed to its public access functions | Missing/outside behavior |
| --- | --- | --- |
| Chunk | Local block coordinates satisfying `0 <= coordinate < ChunkSize` on each axis. | Read Air; reject the write. |
| Region | Global integer block coordinates belonging to its position. | Read Air; reject the write. The individual container does not search neighbors. |
| World | Global integer block coordinates; display-fixture bounds do not restrict queries. | queryBlock returns RegionMissing when the target region is absent; setBlock returns false. Neither inserts an entry. |

For ChunkSize = 16, block X = -1 maps to chunk -1/local block 15. With two chunks per region on X, that chunk maps to region -1/local chunk 1. Block X = 32 maps to chunk 2/local block 0, then region 1/local chunk 0. Y and Z use their corresponding region dimensions.

RegionKey contains three region-coordinate integers. ensureRegion reuses an existing entry without clearing it, or constructs an empty Region in its map node if below WorldRegionLimit. Its key and Region::position must agree. Access the collection through the World functions; the public struct remains a convention-based teaching interface at this stage.

findRegion returns a non-owning const Region pointer or nullptr. Existing pointers survive insertion, but removing that entry or clearing/destroying the collection invalidates them. removeRegion discards the region data; recreating it produces Air rather than restoring a saved copy. World copy/assignment are disabled.

Available/Air means known empty content. RegionMissing means data is absent; its default type field does not establish that the terrain is Air. getBlock intentionally offers the simpler missing-as-Air behavior, while callers that need availability use queryBlock. The CPU face extractor exposes provisional exterior faces beside missing neighbors and records their count; callers must rebuild affected chunks after neighbor data changes.

The fixture initializer replaces the existing collection. It explicitly ensures the required regions before writing its cells; ordinary setBlock does not do that. If the region limit cannot fit the fixture, initialization returns false and leaves an empty world rather than a partial scene. The previous contents are not preserved by this test helper.

Chunks and regions flatten arrays with X varying first, then Z, then Y. A region is an in-memory grouping, not a save file. Type values and dimensions do not define a persistent format. The entry limit is not a measurement or bound of total process memory.

## EDITOR CONFIGURATION

CMake generates build/debug/compile_commands.json with the commands used for each translation unit. I use it to configure C/C++ IntelliSense. In the existing configuration in .vscode/c_cpp_properties.json, the property is:

```json
"compileCommands": "${workspaceFolder}/build/debug/compile_commands.json"
```

This is a property inside the configuration object, not a complete JSON file. Generate build/debug first, and preserve valid JSON commas when editing. The compilation database and machine-specific editor configuration remain ignored; CMakeLists.txt is the versioned build description.

## USEFUL SETTINGS

These settings are edited in source and take effect after rebuilding the corresponding configuration with CMake. Values below describe the current defaults, not runtime controls.

| Setting | Location | Default | Useful change and effect |
| --- | --- | --- | --- |
| moveSpeed | src/Camera.hpp, CameraState | 3.0f world units/second | 6.0f doubles flight speed. Use a positive value. |
| mouseSensitivity | src/Input.hpp, InputState | 0.10f degrees/cursor unit | 0.05f halves mouse-look sensitivity. |
| verticalFovDegrees | src/Renderer.hpp, RendererState | 45.0f degrees | 60.0f gives a wider vertical field of view. Keep it strictly between 0 and 180 degrees. |
| nearPlane / farPlane | src/Renderer.hpp, RendererState | 0.1f / 100.0f world units | Increase farPlane to see farther. Keep 0 < nearPlane < farPlane; very small near values reduce depth precision. |
| Startup/reset position | src/Camera.cpp, resetCameraPose | (6.0f, 5.0f, 8.0f) | Startup and R call this function. Keep CameraState::position in Camera.hpp aligned when editing; reset aims at the origin, so choose a nonzero position. |
| Window dimensions | main.cpp, glfwCreateWindow arguments | 960 × 540 | Try 1280 × 720. These are initial window dimensions; framebuffer size is queried every frame. |
| VSync request | main.cpp, glfwSwapInterval argument | 1 | 0 disables requested synchronization for a timing experiment; the driver may override it. Record this setting with measurements. Movement remains time-based. |
| Diagnostic report interval | src/Performance.hpp, PerformanceReportIntervalSeconds | 0.5 seconds | Try 1.0 for a less frequent title update. Use a positive finite value. Every active frame interval is still sampled; this is not a frame-rate limiter. |
| Background color | src/Renderer.cpp, glClearColor arguments | (0.10f, 0.20f, 0.35f, 1.0f) | Edit RGB components between 0 and 1 to change the background. Keep alpha 1 for an opaque clear color. |
| Face texture paths | src/Renderer.cpp, texturePaths | grass_side.png, grass_top.png, dirt.png | Assign other 64 × 64 PNGs to sides, top and bottom in that order. |
| Test-scene dimensions | src/World.hpp, TestSceneWidth / TestSceneHeight / TestSceneDepth | 5 / 3 / 5 cells | Dimensions of the fixture scanned by the renderer, not global World bounds. Each is at least 3. Rebuild and review fixture/capacity expectations after changes. |
| Test-scene origin | src/World.hpp, TestSceneOrigin | (-2, 0, -2) global block coordinates | Moves fixture data across the world. The renderer retains its local centered framing; changes can alter the required regions and fixture-specific test expectations. |
| Present-region limit | src/World.hpp, WorldRegionLimit | 8 regions | Bounds explicit creation. The default fixture needs four regions; the full-chunk surface halo test uses seven. Keep the default eight for this suite. Reaching the limit rejects a new key while existing keys remain available. |
| Chunk dimensions | src/Chunk.hpp, ChunkSize | 16 blocks per edge | Capacity is ChunkSize cubed. Changing it changes region coverage and the fixture's required entry count; repeat border/capacity tests. The current local-container/test protections cap this at 16. |
| Region dimensions | src/Region.hpp, RegionWidth / RegionHeight / RegionDepth | 2 / 2 / 2 chunks | Positive dimensions, currently at most 8 chunks in total. Changing them changes global-to-local grouping; rebuild and repeat boundary tests. |

Restore temporary experiments before committing. Input flags, GPU handles and mesh-layout constants are implementation state rather than appearance or control settings.

## CAMERA CONTROLS

The camera starts with a free cursor. Click inside the active window to begin controlling it. After switching back from another application, click again to capture the mouse.

| Input | Action |
| --- | --- |
| Left click | Capture the mouse. |
| Captured mouse movement | Change yaw and pitch. |
| W / S | Move forward / backward along the viewing direction, including its vertical component. |
| A / D | Move left / right relative to the camera. |
| Space / Shift | Move up / down along the world's Y axis. Either Shift key works; holding both counts as one downward input. |
| Escape | Release the cursor and stop movement control. |
| R | Restore the initial position and orientation, including while the cursor is free. |
| Window close button | Exit normally. |

## CURRENT MILESTONE CHECKS

CPU surface extraction checks completed with the default fixture and configuration restored. The surface library is tested separately; the game still uses its previous cube renderer.

| Test | Expected result |
| --- | --- |
| Extract an absent target chunk. | RegionMissing, empty result and no region insertion. |
| Extract a known-empty chunk. | Ready, zero faces and zero opaque blocks. |
| Extract one isolated opaque cube. | Six unique directions with the correct global owner and material. |
| Extract adjacent Grass and Dirt cubes. | Ten faces; both sides of the opaque contact are omitted. |
| Extract two cubes touching only diagonally. | Twelve faces. |
| Place adjacent cubes across chunk/region borders on each axis and sign. | Five faces per owner chunk, with no internal seam or ownership duplication. |
| Remove the neighbor block and explicitly rebuild. | The exposed face returns; the prior result remains a snapshot. |
| Change the adjacent region from missing to known Air, then opaque, then absent. | Six/six/five/six owner faces and one/zero/zero/one missing-neighbor face. |
| Extract a solid 16-cubed chunk surrounded by known Air. | 4,096 blocks and 1,536 unit faces only on its outer planes. |
| Cover all six sides with opaque neighbors and rebuild. | No faces, while still processing the 4,096 target blocks. |
| Validate every descriptor. | Unique owner/direction keys, correct material and owner chunk, no known opaque neighbor across an emitted face. |
| Test invalid chunk ranges and int-domain edges. | Reject an unrepresentable target range; emit/count valid domain-edge faces without overflowing neighbor arithmetic. |
| Extract the four occupied fixture chunks. | 27 blocks, 78 faces and 25 missing-neighbor faces; World contents unchanged. |
| Build/test Debug, Release and data-only. | All four CTest cases pass with active assertions. |
| Run the existing game and repeat camera, focus, resize, material and shutdown checks. | Same image and 27 blocks/79 draws/324 submitted triangles; normal exit 0. |
| Rebuild without edits. | Ninja has no compilation work. |

Check `$LASTEXITCODE` immediately after each command. Synthetic surface counts are correctness checks, not GPU timing measurements.

## CPU SURFACE EXTRACTION

buildChunkSurface receives a global chunk address, scans its cells and emits descriptors only for blocks owned by that chunk. ExposedFace stores the global block address, FaceDirection and BlockType. There are no GPU vertices, UVs or handles in this module.

Grass and Dirt are the two supported full opaque cubes. Each owner checks only its six face-adjacent World neighbors. A known opaque neighbor hides the face even when its material differs. Known Air exposes it; diagonal contact does not cover a face. Transparent or partial shapes need separate coverage rules.

Missing neighbors expose provisional exterior faces and increment missingNeighborFaces. This is an explicit construction policy, not a claim that absent terrain is known Air. Ready means extraction succeeded under that policy and can include provisional faces. A missing target region instead returns RegionMissing with no invented geometry.

Chunk origin products and neighbor additions use long long before checking the int block-coordinate range. A whole target chunk that cannot fit returns CoordinateOutOfRange. A valid block face pointing outside the current int-addressable domain is emitted and counted in coordinateBoundaryFaces without an invalid query.

The returned std::vector owns a snapshot. Changing a block or region does not update it automatically; affected chunks must be extracted again. There is no cache invalidation, greedy merging, rendering visibility culling or background meshing yet. The reference scans the full chunk and uses World queries for correctness; no performance optimum is claimed.

### Default fixture

| Chunk | Opaque blocks | Faces |
| --- | ---: | ---: |
| (-1,0,-1) | 4 | 12 |
| (0,0,-1) | 6 | 17 |
| (-1,0,0) | 6 | 17 |
| (0,0,0) | 11 | 32 |
| Total | 27 | 78 |

The 5 × 5 × 1 base contributes 70 unit faces. The two pillar blocks add 12 faces before their two contacts remove four: 70 + 12 - 4 = 78. Of these, 25 bottom faces point toward absent regions at region Y = -1 and are provisional. coordinateBoundaryFaces is zero for this fixture.

The renderer remains independent of this new library and still submits complete cubes: 79 draw calls, 972 indices and 324 triangles. Two triangles per extracted face would give 156 triangles in a future GPU representation, but that integration has not happened. Face count and draw-call count are separate quantities; batching/material groups will determine submissions.

## PERFORMANCE DIAGNOSTICS

The window title updates after approximately 0.5 seconds of accepted intervals and shows FPS, average/maximum milliseconds per interval, and the last sampled frame's blocks/draws/triangles. A report uses its actual accumulated duration even if it exceeds the configured interval. The console prints session statistics once at shutdown.

FPS is sampleCount / elapsedSeconds. Mean frame duration is 1000 × elapsedSeconds / sampleCount. The maximum is retained separately; an average of instantaneous FPS values is not used.

The timer samples consecutive glfwSwapBuffers return points. It includes intervening events, input, rendering commands, diagnostic work and presentation waits. This measures application cadence, not exclusive CPU/GPU execution time, utilization percentage or physical display timestamps. VSync can constrain that cadence. Camera delta clamping does not affect samples.

The first presentation after startup or resume establishes a baseline without producing an interval sample. On inactivity, the report window and previous timestamp are reset; accepted session totals remain. The title shows warming up or paused as appropriate. Counts in the title and session summary describe the last sampled frame, not total submissions across the interval.

### Initial VSync-enabled observation

During a run of the 27-block scene with VSync requested, I recorded this summary:

```text
Performance summary (active sampled intervals): Voxel Lab | 60.0 FPS | avg 16.69 ms | max 127.37 ms | blocks 27 | draws 79 | tris 324 | samples 3062
```

The maximum of 127.37 ms shows at least one longer interval despite the near-60 average; this result does not establish uniform frame pacing. The maximum alone does not identify its cause or frequency.

The quoted line is retained as recorded. Its rounded 16.69 ms mean implies about 59.9 FPS with the current N/T formula, so I will verify the 60.0 FPS field against a fresh unchanged capture. Build configuration, actual framebuffer resolution, driver, warm-up procedure and camera route were not recorded with this sample. It is an initial diagnostic observation rather than a reproducible cross-version or cross-game benchmark.

### Multi-region observation

With the same 27-block fixture distributed across four regions and VSync requested, I recorded these summary fields:

```text
Voxel Lab | 59.9 FPS | avg 16.68 ms | max 98.45 ms | blocks 27 | draws 79 | tris 324 | samples 3073
```

FPS and milliseconds are rounded independently. The maximum of 98.45 ms indicates at least one longer active interval; its cause and frequency are not determined by this summary. This run does not establish a performance improvement over the earlier capture simply because its maximum is lower.

Build configuration, actual framebuffer resolution, driver, warm-up procedure and camera route were not recorded with this line. The reading confirms the expected diagnostic counters for the current fixture; controlled cross-version benchmarking remains planned.

### CPU-surface checkpoint observation

I ran Debug and Release and used the code-defined default window size of 960 × 540. This single recorded summary was not labeled with its originating build, so it remains one measurement rather than separate results for both configurations. main.cpp still requests swap interval 1.

```text
Voxel Lab | 60.1 FPS | avg 16.64 ms | max 17.08 ms | blocks 27 | draws 79 | tris 324 | samples 901
```

The 901 intervals represent about 15.0 seconds of sampled active time, estimated from the rounded mean rather than a measured wall-session duration. Earlier captures contained roughly three thousand intervals, so their maxima are not directly comparable to this shorter capture. Actual framebuffer size, hardware/driver, warm-up procedure and route were not recorded with the line.

The submitted counts remain 27/79/324 because CPU surface extraction is not consumed by the runtime renderer yet. This reading does not measure extraction cost or establish a performance gain from face removal. Future records will retain the checkpoint, raw summary and available settings, with unknown metadata left explicit. Separate labeled captures for Debug and Release will support later comparisons.

### Planned extensions

Frame-time sample export, history, percentiles and repeatable benchmarks remain planned. Process/system memory, CPU usage, GPU timing and hardware sensors are not implemented. Storage capacity is not a RAM/VRAM reading.

The first graphical panel is planned as a compact overlay anchored in the bottom-right corner, with a dark background, light aligned text and a small edge margin. The current display is still the window title. The independent statistics module can feed that overlay later.

For future comparisons, I will record a Release build, commit, scene, camera route, resolution, VSync/frame-cap setting and measurement interval. GPU timing will require separate asynchronous queries; memory figures will identify their process/system and resident/private/resource scopes.

## TEXTURE ASSETS AND DECODER

The grass-and-dirt material uses three approved PNG tiles authored natively at 64 × 64: grass_top.png, grass_side.png and dirt.png under assets/textures/blocks/. The four sides share grass_side.png, the top uses grass_top.png and the bottom uses dirt.png.

Using Aseprite 1.3.18.7 with layered masters and 1:1 PNG export. The current tiles were composed directly on the 64 × 64 grid using Lua-assisted bases and editable detail layers. The earlier concept was explored with ImageGen; these replacement tiles were produced locally in Aseprite without resampling the earlier images.

Editable .aseprite masters and earlier .xcf/review files remain in my local art/textures/blocks/ folder. The entire art/ directory is ignored and is not part of the public source tree. I maintain a separate private backup because ignored files are not protected by normal Git commits. A clean checkout needs only the exported PNGs to run.

Texture review includes native size, integer nearest-neighbor enlargement, repeated tiles and the material on the cube. Image dimensions alone do not establish the scale or quality of its drawn details. Production PNGs keep their native dimensions; enlargement is used only for review.

The decoder header, license and pinned source record remain under external/stb/. Its integration source enables STB_IMAGE_IMPLEMENTATION in exactly one translation unit and STBI_ONLY_PNG for this build. Preserve upstream notices.

## NEXT DEVELOPMENT MILESTONES

Convert the verified CPU descriptors to textured GPU buffers and present chunk meshes, preserving face orientation/winding, UVs, material assignments and diagnostic scopes. Validate the image and actual submissions before claiming a performance gain.

Then track reconstruction when block data or neighboring region presence changes, including both sides of chunk borders. Partial shapes, transparency and further optimization need their own correctness rules and measurements.

## WHAT I'VE LEARNED SO FAR

- The difference between source code, object files and executables.
- How to compile C and C++ source files and link the results.
- How header search paths differ from library linking.
- How to initialize GLFW, create a window and select its OpenGL context.
- How pointers and null checks participate in resource management.
- How GLAD loads OpenGL function addresses.
- How clear color, buffer clearing and buffer swapping produce a frame.
- How event processing keeps a window responsive.
- How to store vertex positions in arrays and upload them to a VBO.
- How a VAO records vertex input configuration.
- How to compile and link GLSL shaders with runtime diagnostics.
- How to draw triangles and release their GPU resources.
- How an EBO shares four vertices through six indices to assemble a square.
- How a centered square viewport preserves pixel proportions.
- Why a missing array comma can compile successfully while corrupting geometry.
- How UV attributes map an image onto indexed geometry.
- How to decode a PNG, upload RGBA pixels, bind a texture unit and set its sampler.
- How nearest filtering, repeating UVs and image row orientation affect the result.
- How CPU image memory and GPU texture resources have separate lifetimes.
- How project licensing differs from third-party licensing and public repository visibility.
- Why a cube can require 24 complete vertex entries despite having eight geometric corners.
- How depth testing and clearing the depth buffer control opaque face visibility.
- How indexed draw counts differ from byte offsets into an EBO.
- How multiple material groups share textures and reuse one texture unit.
- How to release partially loaded resources when initialization fails.
- How model, view and projection matrices separate object placement, camera reference and perspective.
- How homogeneous coordinates and division by w participate in perspective rendering.
- How camera distance, field of view and near/far clipping affect the visible scene.
- How to upload GLM matrices to shader uniforms.
- How framebuffer aspect ratio and zero-area handling preserve valid projection updates.
- How structs group related state and how camera data differs from platform input state.
- How references, const references and non-owning user pointers affect state access and lifetime.
- How yaw, pitch and vector products define camera orientation and lateral movement.
- Why keyboard movement uses elapsed time while mouse displacement does not need another time multiplier.
- Why combined movement must be normalized and zero input handled separately.
- How input transitions differ from held keys and operating-system key repeat.
- How capture, initial mouse samples and focus handling prevent unexpected camera changes.
- How a continuous event loop differs from waiting for events in an idle scene.
- Why a capped camera interval and VSync are separate from fixed-step simulation.
- How declarations, definitions, include guards and forward declarations support separate compilation.
- How the linker resolves calls between object files and why signatures must match.
- How unnamed namespaces keep implementation helpers local to a translation unit.
- Why non-owning callback pointers and non-copyable GPU state require explicit lifetime rules.
- How to keep comments focused on block purpose, ownership and constraints.
- Why native texel detail differs from file dimensions and how to review texture repetition.
- How ignored local art sources differ from runtime assets tracked in Git.
- How enum class names cell types and constexpr dimensions define a fixed std::array.
- How a 3D cell coordinate maps to a linear index and why bounds must be checked before unsigned conversion.
- How occupied cells differ from rendered meshes and shared GPU resources.
- How per-block model transforms reuse geometry while view/projection remain frame-wide.
- How independent data tests verify bounds, replacement, removal, counts and initialization without graphics.
- How CMake describes targets, Ninja executes build rules and CTest runs registered tests.
- How target usage requirements propagate includes, definitions and library dependencies.
- How static libraries reuse compiled code and how header dependencies drive incremental builds.
- How source/build directories and Debug/Release configurations keep generated outputs separate.
- Why Release data tests need assertions kept active and how CTest reports process failures.
- How a data-only build verifies independence from graphics dependencies.
- How compile_commands.json connects IntelliSense to the actual compilation commands.
- How to separate cell types, coordinate conversion, chunk storage, regions and world rules.
- How floor-style integer grouping keeps local coordinates valid for negative world addresses.
- How to check coordinate reconstruction at signed integer extremes using a wider type.
- How logical scene bounds differ from reserved capacity and occupied-cell counts.
- How a stable access interface lets the renderer survive a storage change.
- How to validate region borders and make a coordinate regression observable through CTest.
- How frame interval counts and elapsed time produce aggregate FPS and mean frame duration.
- Why maximum frame time and average FPS describe different aspects of a run.
- Why performance samples must remain separate from camera delta clamping.
- How to count actual indexed submissions and distinguish submitted from visible geometry.
- How report windows, active-session totals and pause/resume baselines differ.
- How deterministic timing tests avoid depending on machine speed.
- How an associative container maps region positions to owned storage.
- How to separate explicit allocation from read/write queries and preserve entry limits.
- Why known Air and missing region data need different query results.
- How iterator pairs, non-owning lookup pointers and entry lifetime affect access.
- How global world data and a finite displayed fixture can have different bounds and counts.
- How to test neighboring-region transitions, removal/recreation and capacity failures.
- How six face-neighbor queries identify exposed surfaces of opaque full cubes.
- How face ownership and global queries prevent internal seams across chunks and regions.
- Why missing neighbors need a provisional construction policy and later reconstruction.
- How descriptor vectors and independent invariants test geometry before GPU integration.
- How to validate whole-chunk coordinate ranges and neighbor additions before narrowing to int.
- Why CPU face counts, submitted triangles and draw calls describe different stages.
- How to retain checkpoint measurements without inventing missing context or comparative conclusions.
- How to test changes, investigate errors and record progress with Git.

