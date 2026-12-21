# VOXEL LAB

A study project focused on learning C++, Computer Graphics, and Game Engines, centered on a game featuring procedural world generation with voxels!

## PROJECT STATUS

World now owns a bounded collection of regions, indexed by global region coordinates in std::map<RegionKey, Region>. Queries cross chunk and region boundaries, including negative coordinates. Region creation and removal are explicit; reads and ordinary writes never create missing regions.

The display fixture remains 5 × 3 × 5 cells with 27 occupied blocks and 48 Air positions. Its global origin is now (-2,8,-2), so the platform still crosses four regions around X/Z zero and has known Air below its base. SceneSpace preserves its rendered position. These regions reserve 32 chunks and capacity for 131,072 cells. This reserves more storage than the previous single-region fixture; it is a routing/correctness milestone, not a memory optimization. The renderer preserves the same platform, column, framing and shared native 64 × 64 textures.

Each chunk contains 16 × 16 × 16 cells, and each region groups 2 × 2 × 2 chunks. WorldRegionLimit currently allows eight present regions. The map owns its dynamically allocated entries; World copying is disabled to avoid accidental duplication of the collection. Block and coordinate modules remain independent of graphics.

queryBlock distinguishes Available content from RegionMissing. Known Air is therefore separate from absent region data. getBlock remains a convenience for callers intentionally treating missing regions as empty. setBlock requires the destination region to exist. countBlocks counts occupied cells across all present regions, including those outside the display fixture.

You can now break and place full opaque blocks using a fresh camera ray, up to six world units away. Left click breaks, right click places, and 1/2 select Grass/Dirt. The first capture click does not edit; holding a button does not repeat the action. A centered crosshair and depth-tested outline track the current target, and F9 prints selection details and the actual framebuffer size. I completed the eight data tests and the checkpoint acceptance checks in Debug, Release, data-only and the optional development demo. The unchanged default world still submits 27 represented blocks and 156 triangles in 12 indexed draws; the crosshair and exterior outline add one or two draws. Edited scenes have different submission counts. Input remains time-based free flight with no collision or gravity.

Initialization builds four nonempty GPU chunk meshes from 78 exposed unit faces, now with zero provisional faces in the default fixture because the space below is known Air. Later mutations through the World interface mark the owner and affected face neighbors, including across chunk/region borders. synchronizeMeshes stages replacement buffers, retires affected old records and acknowledges pending changes only after success. Unaffected meshes are reused; an empty change set performs no extraction or uploads. drawFrame itself remains a cached drawing path. The ray and visuals use shared inverse scene translations, so global targets stay aligned with the centered rendering. Edits now pass through BlockEditing and the notified World mutation interface, followed by mesh synchronization and a fresh visual selection. Procedural generation, streaming, persistence and visibility culling remain planned. No controlled cross-version or Minecraft performance comparison has been made.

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
- [x] Build textured GPU chunk meshes from the verified surface descriptors.
- [x] Select full opaque blocks with a bounded camera ray and explicit missing-data rules.
- [x] Display a centered crosshair and depth-tested block outline, including shared-edge and underside checks.
- [x] Break and place selected blocks through tracked World mutations.
- [x] Update affected chunk meshes after edits, including chunk and region borders.
- [x] Validate fixed block edits, region removal/recreation and resets through an optional development demo.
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
    SceneSpace.hpp
    SceneSpace.cpp
    Raycast.hpp
    Raycast.cpp
    BlockEditing.hpp
    BlockEditing.cpp
    Chunk.hpp
    Chunk.cpp
    Region.hpp
    Region.cpp
    World.hpp
    World.cpp
    WorldChanges.hpp
    WorldChanges.cpp
    Surface.hpp
    Surface.cpp
    Mesh.hpp
    Mesh.cpp
    Camera.hpp
    Camera.cpp
    Input.hpp
    Input.cpp
    Renderer.hpp
    Renderer.cpp
    MeshEditDemo.hpp
    MeshEditDemo.cpp
    Performance.hpp
    Performance.cpp
  tests/
    world_tests.cpp
    chunk_tests.cpp
    performance_tests.cpp
    surface_tests.cpp
    mesh_tests.cpp
    world_changes_tests.cpp
    raycast_tests.cpp
    editing_tests.cpp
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
| SceneSpace | Inverse position translations between global World data and the fixture rendering frame; standard-library only. |
| Raycast | Bounded read-only centered-cell traversal, hit/availability/limit results, entry normals and English diagnostic formatting. |
| BlockEditing | Fresh ray queries, checked placement neighbors, mutation validation and typed edit results; standard-library/world data only. |
| Chunk | Fixed cell storage with checked local block access and occupied-cell counts. |
| Region | Positioned chunk grouping; resolves global block coordinates within that region. |
| World | Owned region collection, explicit allocation/removal, global queries, mutation notifications, tracked clear/reset and world-wide occupied-cell counts. |
| WorldChanges | Deduplicated changed-chunk keys; block-face and region-face invalidation rules, independent of graphics. |
| Camera | Pose, direction, normalized movement and rotation math; depends on GLM. |
| Input | Camera controls, capture/focus/activity state, single-press edit intent and persistent Grass/Dirt selection; it does not write World data. |
| Renderer | Textured chunk draws, staged mesh synchronization, a static line pass for crosshair/outline, depth-state control and complete GPU resource cleanup. |
| MeshEditDemo | Optional development-only F5-F8 key transitions for fixed-scene block/region edits; excluded from normal builds. |
| Performance | Frame-duration aggregation, report/session statistics and counters for indexed triangles plus line draws/vertices; standard-library only. |
| Surface | CPU unit-face descriptors for a target chunk, using global World neighbors and explicit missing/out-of-range policies. |
| Mesh | CPU chunk-local vertices, UVs, 32-bit indices, per-material index ranges and counts of blocks represented by faces; independent of graphics. |
| tests/world_tests.cpp | Missing/known data, region collection limits/lifetime, signed border routing, extreme coordinates and fixture regressions. |
| tests/chunk_tests.cpp | Chunk/region storage, signed conversions, boundary and invalid-write checks. |
| tests/performance_tests.cpp | Deterministic timing, counter, report reset, formatting and invalid-sample checks. |
| tests/surface_tests.cpp | Opaque occlusion, descriptor validity, seam ownership, missing-neighbor transitions, complete chunks and coordinate boundaries. |
| tests/mesh_tests.cpp | Local geometry, UVs, outward winding, index bounds/ranges, material routing, negative-coordinate seams and represented-block counts. |
| tests/world_changes_tests.cpp | Mutation footprints, no-op/failure rules, availability transitions, signed region seams and incremental-cache equivalence to a complete rebuild. |
| tests/raycast_tests.cpp | Centered cells, reach, normals, exact ties, signed borders, unknown data, numerical/traversal limits, underside selection and an independent ray/box oracle. |
| tests/editing_tests.cpp | Break/place results, current-world targets, rejected edits without mutation, candidate availability/occupancy, camera-point overlap, reach and signed chunk/region borders. |

Only runtime assets are included in this public tree. I keep editable art masters locally under art/textures/blocks/, which is ignored by Git and backed up separately. They are not required to build or run the program.

Headers declare interfaces and shared types. Each implementation is compiled separately and linked once. Personal checkpoint guides and reference solutions remain outside this repository.

## BUILD, TEST AND RUN

Close the corresponding game executable before rebuilding. Run these commands one at a time from PowerShell in the project root and check `$LASTEXITCODE` after each process; continue when it is 0.

### Debug

Configure the Ninja build with the UCRT64 compilers and installed package prefix:

```powershell
cmake -S . -B build/debug -G Ninja "-DCMAKE_BUILD_TYPE=Debug" "-DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe" "-DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe" "-DCMAKE_MAKE_PROGRAM=C:/msys64/ucrt64/bin/ninja.exe" "-DCMAKE_PREFIX_PATH=C:/msys64/ucrt64" -DBUILD_TESTING=ON -DVOXEL_BUILD_GAME=ON -DVOXEL_ENABLE_MESH_EDIT_DEMO=OFF
```

Build and run all eight registered data tests:

```powershell
cmake --build build/debug --parallel 2
ctest --test-dir build/debug --output-on-failure --no-tests=error
```

Expected: world_data, chunk_data, performance_data, surface_data, mesh_data, world_changes_data, raycast_data and editing_data pass; eight tests are executed and CTest returns 0. Launch the game from the project root:

```powershell
.\build\debug\voxel.exe
```

The executable path does not change its working directory. The game still loads assets/textures/blocks/ relative to that directory, so start it from the project root. Assets are not copied into build/. A root-level voxel.exe left from manual compilation is a different build output.

### Release

Use a separate build directory:

```powershell
cmake -S . -B build/release -G Ninja "-DCMAKE_BUILD_TYPE=Release" "-DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe" "-DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe" "-DCMAKE_MAKE_PROGRAM=C:/msys64/ucrt64/bin/ninja.exe" "-DCMAKE_PREFIX_PATH=C:/msys64/ucrt64" -DBUILD_TESTING=ON -DVOXEL_BUILD_GAME=ON -DVOXEL_ENABLE_MESH_EDIT_DEMO=OFF
cmake --build build/release --parallel 2
ctest --test-dir build/release --output-on-failure --no-tests=error
.\build\release\voxel.exe
```

Release uses the toolchain's optimized configuration. world_tests, chunk_tests, performance_tests, surface_tests, mesh_tests, world_changes_tests, raycast_tests and editing_tests add -UNDEBUG after the configuration flags to keep assert active, including in Release. The scene and control rules remain the same; build configuration alone is not a performance benchmark.

### Optional mesh-edit development demo

Normal Debug/Release builds keep VOXEL_ENABLE_MESH_EDIT_DEMO=OFF. The separate build below enables fixed-scene test keys; it is not ray-based selection, persistence or the gameplay editing interface.

```powershell
cmake -S . -B build/mesh-demo -G Ninja "-DCMAKE_BUILD_TYPE=Debug" "-DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe" "-DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe" "-DCMAKE_MAKE_PROGRAM=C:/msys64/ucrt64/bin/ninja.exe" "-DCMAKE_PREFIX_PATH=C:/msys64/ucrt64" -DBUILD_TESTING=ON -DVOXEL_BUILD_GAME=ON -DVOXEL_ENABLE_MESH_EDIT_DEMO=ON
cmake --build build/mesh-demo --parallel 2
ctest --test-dir build/mesh-demo --output-on-failure --no-tests=error
.\build\mesh-demo\voxel.exe
```

The configuration enables MeshEditDemo.cpp and its compile definition only for the game target. All eight data tests remain available. Keep the default scene dimensions for the fixed demo positions.

| Key | Development action |
| --- | --- |
| F5 | Toggle the top block at (0,10,0) between Grass and Air, derived from the fixture origin. |
| F6 | Toggle the boundary block at (-1,8,-1), derived from the fixture origin; a missing region rejects the edit without allocation. |
| F7 | Remove region (-1,0,-1), or recreate it with its four default fixture blocks. This does not restore a saved edit history. |
| F8 | Reinitialize the entire default fixture through the tracked World interface. |

One press triggers one action; holding a key does not repeat the edit every frame. The ordinary camera and ray-based edit controls remain available; the demo action is applied before the mouse edit if both occur in one frame. Mesh updates diagnostics are printed only for pending batches; the frame title still updates at its existing cadence.

### Incremental builds and target options

After editing source, build again and run the tests. Ninja rebuilds the affected translation units and dependent targets; an unchanged build reports no work to do. Include dependencies track header changes. Register a new .cpp in the appropriate CMake target when adding source files.

World.cpp, WorldChanges.cpp, Coordinates.cpp, SceneSpace.cpp, Raycast.cpp, BlockEditing.cpp, Chunk.cpp and Region.cpp belong to voxel_world. Each is compiled once per configuration for reuse by the game, world_tests and chunk_tests. Performance.cpp is compiled in voxel_diagnostics, shared by the game and performance_tests. Surface.cpp is compiled in voxel_surface, which publicly depends on voxel_world. Mesh.cpp is compiled in voxel_mesh, which publicly depends on voxel_surface and is consumed by the game and mesh_tests. surface_tests continues to test the extractor directly. The game links voxel_mesh and receives its surface/world dependency chain. GLAD is compiled as C11; stb_image is implemented in one C++ translation unit. Imported glfw/glm targets provide their usage requirements, including GLFW_DLL from the installed glfw target. The game defines GLFW_INCLUDE_NONE.

| Option | Default used here | Purpose |
| --- | --- | --- |
| CMAKE_BUILD_TYPE | Debug or Release in separate directories | Select configuration-specific compiler options. |
| BUILD_TESTING | ON | Build the world, chunk, performance, surface, mesh, world-change, raycast and editing test executables and register their eight CTest cases. |
| VOXEL_BUILD_GAME | ON | Build the OpenGL application and its dependencies. Set OFF for data-only work. |
| VOXEL_ENABLE_MESH_EDIT_DEMO | OFF | Add MeshEditDemo.cpp and its compile definition to the game. Use ON only in the separate development-demo build. |

Build caches belong to their build directories. Use a new directory under build/ when selecting a different compiler or generator. The UCRT64 PATH entry supplies the GLFW DLL and compiler runtime libraries for this setup. PNG edits take effect after restarting the application.

## DATA TESTS

CTest runs eight independent executables from the selected build directory. Add -V to see their output on success:

```powershell
ctest --test-dir build/debug -V --no-tests=error
```

With the default dimensions, the output includes:

```text
World tests passed; scene cells: 75; scene blocks: 27; regions: 4
Chunk data tests passed; cells per chunk: 4096; chunks per region: 8; cells per region: 32768
Performance tests passed; aggregation, counters, reset and invalid samples
Surface fixture: 27 blocks; 78 faces; 0 missing-neighbor faces
Surface tests passed; descriptors, opaque neighbors, seams, provisional faces and coordinate bounds
Mesh fixture: 312 vertices; 468 indices; 12 batches; 27 represented blocks
Mesh tests passed; local geometry, UVs, outward winding, indices and materials
World change tests passed; deduplication, face neighbors, region transitions, resets and incremental equivalence
Raycast tests passed; centered cells, reach, normals, ties, signed borders, availability, limits and independent box oracle
Editing data tests passed
```

world_data checks empty collections, known Air versus RegionMissing, read/write operations without implicit allocation, duplicate region requests without data loss, border routing on every axis, distinct region keys, neighbor availability, the region limit, removal/recreation, int extremes and repeatable fixture initialization. Writes to present cells outside the displayed fixture now participate in the world-wide occupied-cell count.

chunk_data checks positive/negative boundaries, INT_MIN/INT_MAX conversion, recomposition using a wider integer type, complete chunk and region cell access, invalid writes without storage changes, replacement/removal and adjacent regions.

performance_data checks empty statistics, unequal frame durations, elapsed-time aggregation, maximum duration, last-frame counters, indexed versus line submissions, report readiness, report-window reset without session loss, English formatting and rejection of nonpositive/nonfinite samples. A 250 ms sample remains 250 ms rather than being capped by camera timing.

surface_data checks absent versus known-empty targets, descriptor uniqueness, global owner addresses, material and direction correctness, opaque Grass/Dirt occlusion, diagonal contact, positive/negative chunk and region seams on every axis, missing-neighbor transitions, full chunks and covered halos, coordinate extremes and the 78-face fixture. The tests verify the actual descriptors as well as totals.

mesh_data checks absent versus known-empty chunks, four vertices and six indices per quad, valid local positions, original UV corner order, nondegenerate outward winding, contiguous material ranges, Grass/Dirt assignments, signed chunk-local placement, cross-chunk contact and the complete fixture totals. A full 16-cubed chunk has 4,096 opaque blocks but 1,352 represented blocks in its exposed shell.

world_changes_data checks unique owner/face-neighbor footprints, no diagonal halo, region-volume/exterior-face notifications, unchanged or rejected operations, signed coordinate-domain edges, missing/Air/opaque transitions and positive/negative regional borders on all axes. It compares an incrementally updated CPU cache with a complete rebuild, including vertices, UVs, indices, materials and metadata after edits, region recreation, foreign-region removal, clears and fixture resets.

raycast_data checks all axis directions and entry normals, inclusive reach, direction normalization, zero components, initial solid cells, exact boundary ownership/ties, signed chunk/region routing, unknown data, invalid numbers, int-domain edges and traversal budgets. It compares 500 reproducible rays with independent slab intersections against test boxes, verifies SceneSpace inverses and tests the fixture underside with known Air while retaining explicit missing-region cases.

editing_data checks successful removal and Grass/Dirt placement, fresh targets after an independent edit, no-action/invalid-query cases, inclusive reach, initial-solid rejection and closed-box camera-point overlap. It verifies that normal refusals preserve occupied cells, region counts and existing pending work. Exact diagonal ties test occupied and missing placement neighbors; checked integer additions cover all six normals and overflow. Place/break sequences cover positive and negative chunk/region borders on all axes.

These tests do not open a window or depend on GLFW, GLAD, GLM, stb_image or runtime assets. Build before testing after source changes. CTest treats nonzero process status as failure; --no-tests=error also rejects an empty test run.

For a configuration that needs only world data, diagnostics, CPU surfaces and CPU meshes:

```powershell
cmake -S . -B build/data-only -G Ninja "-DCMAKE_BUILD_TYPE=Release" "-DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe" "-DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe" "-DCMAKE_MAKE_PROGRAM=C:/msys64/ucrt64/bin/ninja.exe" "-DCMAKE_PREFIX_PATH=C:/msys64/ucrt64" -DBUILD_TESTING=ON -DVOXEL_BUILD_GAME=OFF -DVOXEL_ENABLE_MESH_EDIT_DEMO=OFF
cmake --build build/data-only --parallel 2
ctest --test-dir build/data-only --output-on-failure --no-tests=error
```

This mode skips graphics-package discovery and game targets. It builds voxel_world, voxel_diagnostics, voxel_surface and voxel_mesh plus all eight test executables, with no voxel.exe or graphics dependencies.

### Addressing and storage contracts

| Layer | Address passed to its public access functions | Missing/outside behavior |
| --- | --- | --- |
| Chunk | Local block coordinates satisfying `0 <= coordinate < ChunkSize` on each axis. | Read Air; reject the write. |
| Region | Global integer block coordinates belonging to its position. | Read Air; reject the write. The individual container does not search neighbors. |
| World | Global integer block coordinates; display-fixture bounds do not restrict queries. | queryBlock returns RegionMissing when the target region is absent; setBlock returns false. Neither inserts an entry. |

For ChunkSize = 16, block X = -1 maps to chunk -1/local block 15. With two chunks per region on X, that chunk maps to region -1/local chunk 1. Block X = 32 maps to chunk 2/local block 0, then region 1/local chunk 0. Y and Z use their corresponding region dimensions.

RegionKey contains three region-coordinate integers. ensureRegion reuses an existing entry without clearing it, or constructs an empty Region in its map node if below WorldRegionLimit. Its key and Region::position must agree. Access the collection through the World functions; the public struct remains a convention-based teaching interface at this stage.

findRegion returns a non-owning const Region pointer or nullptr. Existing pointers survive insertion, but removing that entry or clearing/destroying the collection invalidates them. removeRegion discards the region data; recreating it produces Air rather than restoring a saved copy. World copy/assignment are disabled.

Available/Air means known empty content. RegionMissing means data is absent; its default type field does not establish that the terrain is Air. getBlock intentionally offers the simpler missing-as-Air behavior, while callers that need availability use queryBlock. The CPU face extractor exposes provisional exterior faces beside missing neighbors and records their count. World mutations now notify synchronizeMeshes so affected cached geometry and availability metadata are rebuilt before drawing.

clearWorld marks the current regions before clearing their storage. The fixture initializer uses this tracked operation to replace the existing collection. It explicitly ensures the required regions before writing its cells; ordinary setBlock does not do that. If the region limit cannot fit the fixture, initialization returns false and leaves an empty world rather than a partial scene. The previous contents are not preserved by this test helper.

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
| BlockSelectionReach | src/Raycast.hpp | 6.0 world units | Change selection and edit reach; keep it finite and nonnegative. Distance is measured to the entry surface, not the block center. |
| placementType | src/Input.hpp, InputState | BlockType::Grass | Choose the initial placement material; runtime keys 1/2 select Grass/Dirt. It does not create inventory or add new material support. |
| crosshairHalfSizePixels | src/Renderer.hpp, RendererState | 6.0f framebuffer pixels | Change each half-segment of the centered crosshair. |
| outlineDepthFactor / outlineDepthUnits | src/Renderer.hpp, RendererState | 1.0f / 1.0f | Polygon-offset parameters used on filled depth before unit-cube lines. Retest shared edges and real occlusion after changes. |
| Face texture paths | src/Renderer.cpp, texturePaths | grass_side.png, grass_top.png, dirt.png | Assign other 64 × 64 PNGs to sides, top and bottom in that order. |
| Test-scene dimensions | src/World.hpp, TestSceneWidth / TestSceneHeight / TestSceneDepth | 5 / 3 / 5 cells | Dimensions of the initialized fixture, not global World bounds. The renderer builds meshes across present regions. Each dimension is at least 3. Rebuild and review fixture/capacity expectations after changes. |
| Test-scene origin | src/World.hpp, TestSceneOrigin | (-2, 8, -2) global block coordinates | Leaves known Air below the base while SceneSpace preserves rendering and picking alignment. Changes can affect region coverage, provisional faces and fixture tests. |
| Present-region limit | src/World.hpp, WorldRegionLimit | 8 regions | Bounds explicit creation. The default fixture needs four regions; the full-chunk surface halo test uses seven. Keep the default eight for this suite. Reaching the limit rejects a new key while existing keys remain available. |
| Chunk dimensions | src/Chunk.hpp, ChunkSize | 16 blocks per edge | Capacity is ChunkSize cubed. Changing it changes region coverage and the fixture's required entry count; repeat border/capacity tests. The current local-container/test protections cap this at 16. |
| Region dimensions | src/Region.hpp, RegionWidth / RegionHeight / RegionDepth | 2 / 2 / 2 chunks | Positive dimensions, currently at most 8 chunks in total. Changing them changes global-to-local grouping; rebuild and repeat boundary tests. |

VOXEL_ENABLE_MESH_EDIT_DEMO is a CMake build option, OFF for normal builds and ON for build/mesh-demo. It controls development test keys, not a runtime gameplay setting. Restore temporary experiments before committing. Input flags, GPU handles, pending change keys and mesh-layout constants are implementation state rather than appearance or control settings.

## CAMERA AND BLOCK CONTROLS

The camera starts with a free cursor. A left click captures it without editing. A click used only to reactivate the window may be absorbed; release and click again when necessary. After returning from another application, recapture the cursor before editing.

| Input | Action |
| --- | --- |
| Left click with free cursor | Capture the mouse without breaking a block. |
| Left click with capture already active | Request one break using the current camera ray. |
| Right click with capture active | Request one placement beside the hit face. |
| 1 / 2 | Select Grass / Dirt for placement; Grass is the initial choice. |
| Captured mouse movement | Change yaw and pitch. |
| W / S | Move forward / backward along the viewing direction, including its vertical component. |
| A / D | Move left / right relative to the camera. |
| Space / Shift | Move up / down along the world's Y axis. Either Shift key works; holding both counts as one downward input. |
| Escape | Release the cursor and stop movement/edit control. |
| R | Restore the initial camera pose, including with a free cursor; it does not reset edited blocks. |
| F9 | Print the current selection, entry face, distance, visited-cell count and actual framebuffer dimensions. |
| Window close button | Exit normally. |

Each detected press requests at most one edit; holding a button does not repeat. Both buttons down in the same sample suppress editing, and releasing one does not create a new press of the other. A new R reset press suppresses editing in that frame. Focus loss, minimization and a zero-area framebuffer clear the intent; activation/resume absorbs both current button states. Input polling may miss a complete press/release between samples. The material label in the title follows the existing diagnostic refresh interval.

## CURRENT MILESTONE CHECKS

I completed checkpoint 3.21, including automated and interactive break/place checks and the existing selection, mesh, camera and lifecycle regressions.

| Test | Expected result |
| --- | --- |
| Build/test Debug, Release, data-only and mesh-demo. | All eight data cases pass with assertions active. |
| Open an unchanged scene. | 27 represented blocks and 156 triangles; 13 draws/four line vertices with only the crosshair, or 14/28 with an exterior outline. |
| Capture from a free cursor. | Cursor captured without editing; activation input can be absorbed. |
| Break once and hold the button. | Exactly one detected-press edit; no repeated removal while held. |
| Remove only the initial Grass pillar top. | 26 represented blocks and 148 triangles; selection refreshes after synchronization. |
| Reposition safely above the Dirt, select Grass and replace the top. | Initial position and material restored: 27 blocks and 156 triangles. |
| Choose 1/2 and place on free faces. | Grass/Dirt material selection and correct face textures; one placement per new press. |
| Place then remove a block between camera and target. | New/remaining target selected in the same frame; no stale outline or ghost mesh. |
| Place into a cell containing or touching the camera point. | CameraOverlap; no block or pending-work change. |
| Start the ray in a solid block. | No edit and no outline; the read-only CPU Hit semantics remain intact. |
| Query no target, missing data, occupied candidates or invalid coordinates. | Explicit rejection without implicit region creation or ordinary data/queue mutation; difficult corner/domain cases are covered by editing_data. |
| Edit at signed chunk/region borders and from below in known Air. | Correct neighbor updates and entry normals; no stale internal faces. |
| Escape, reset, change focus, minimize and resume. | Capture/transition guards prevent accidental edits; existing movement and pause behavior preserved. |
| Press both mouse buttons in one sample. | No action for that sample; releasing one while holding the other does not generate a new press. |
| Use F5-F8 in the optional demo. | Existing tracked demo/reset behavior preserved alongside mouse edits. |
| Move/look without edits. | No new dirty notifications or mesh uploads from selection alone. |
| Close normally and reopen. | Exit 0; default fixture restored because edits are not saved yet. |

Check `$LASTEXITCODE` after each process. Counts after arbitrary construction can differ from the initial fixture: exposed faces, material ranges and fully hidden blocks affect the submitted geometry. The camera-overlap check protects a point, not a player body; free flight still passes through solids.

## CPU SURFACE EXTRACTION

buildChunkSurface receives a global chunk address, scans its cells and emits descriptors only for blocks owned by that chunk. ExposedFace stores the global block address, FaceDirection and BlockType. There are no GPU vertices, UVs or handles in this module.

Grass and Dirt are the two supported full opaque cubes. Each owner checks only its six face-adjacent World neighbors. A known opaque neighbor hides the face even when its material differs. Known Air exposes it; diagonal contact does not cover a face. Transparent or partial shapes need separate coverage rules.

Missing neighbors expose provisional exterior faces and increment missingNeighborFaces. This is an explicit construction policy, not a claim that absent terrain is known Air. Ready means extraction succeeded under that policy and can include provisional faces. A missing target region instead returns RegionMissing with no invented geometry.

Chunk origin products and neighbor additions use long long before checking the int block-coordinate range. A whole target chunk that cannot fit returns CoordinateOutOfRange. A valid block face pointing outside the current int-addressable domain is emitted and counted in coordinateBoundaryFaces without an invalid query.

The returned std::vector still owns a snapshot; the extractor does not mutate a previously returned result. The WorldChanges/renderer layer now invalidates affected cached meshes and reruns extraction after notified changes. Greedy merging, visibility culling and background meshing remain unimplemented. The extractor scans a complete target chunk using World queries; no performance optimum is claimed.

### Default fixture

| Chunk | Opaque blocks | Faces |
| --- | ---: | ---: |
| (-1,0,-1) | 4 | 12 |
| (0,0,-1) | 6 | 17 |
| (-1,0,0) | 6 | 17 |
| (0,0,0) | 11 | 32 |
| Total | 27 | 78 |

The 5 × 5 × 1 base contributes 70 unit faces. The two pillar blocks add 12 faces before their two contacts remove four: 70 + 12 - 4 = 78. The base is now at global Y=8, so its lower neighbors are known Air in the existing regions. All 78 faces remain exposed, but missingNeighborFaces and coordinateBoundaryFaces are both zero for the default fixture. The earlier Y=0 fixture had 25 provisional bottom faces; that remains historical context, not the current count.

The game now consumes these descriptors through voxel_mesh. Each exposed unit face becomes four vertices and six indices; the 78-face fixture therefore produces 312 vertices, 468 indices and 156 triangles. Material grouping across the four nonempty chunk meshes produces 12 indexed world draws. The crosshair and optional outline add one or two line draws. Face count, triangle count and total draw-call count remain separate quantities.

## TEXTURED CHUNK MESHES

I build ChunkMeshData from each chunk surface, keeping this conversion independent of OpenGL. MeshVertex stores local x/y/z and u/v. Indices use std::uint32_t. GrassSideMaterial, GrassTopMaterial and DirtMaterial identify three contiguous index ranges; empty ranges are not drawn. Dirt uses its material on every face, while Grass uses side, top and dirt on the corresponding directions.

Each quad uses four complete vertices and the local index pattern 0,1,2,2,3,0, shifted by its first vertex. faceCorners preserves the original cube UV orientation and outward counterclockwise winding. UVs span 0..1 for each unit face, so a 64 × 64 tile still covers one block face. Neighboring quads are not merged.

The CPU positions are chunk-local. A per-chunk model translation places them in the existing scene frame, preserving its centering. For ChunkSize = 16, global x = -1 has local x = 15 in chunk -1 and is translated by -16 before the fixture framing adjustment. Local mesh positions do not by themselves solve floating-point precision for a distant camera; floating-origin support remains future work.

initializeRenderer receives World&, marks present chunks and synchronizes their initial geometry, skipping empty results. It creates one VAO, VBO and EBO for each nonempty chunk mesh. The VBO contains MeshVertex records; the EBO contains indices grouped by material. sizeof(MeshVertex) defines the stride, and offsetof(MeshVertex, u) defines the UV offset. The EBO is attached while the correct VAO is active.

IndexRange stores firstIndex and indexCount in index units. drawFrame converts firstIndex to a byte offset with sizeof(std::uint32_t) for glDrawElements, while indexCount remains a number of indices. It uses GL_UNSIGNED_INT. View/projection are updated per frame, model and VAO per chunk, and texture plus draw call per nonempty material range.

GpuChunkMesh holds passive records of resource handles. RendererState alone owns and releases those resources, and its copying remains disabled. A record is registered in the staging list before GL allocation so partial failures can be cleaned. Preparation checks byte/count conversions, object creation, OpenGL errors and allocation failure. shutdownRenderer releases all mesh buffers/VAOs, textures and the shader program while the context is still current, clears the records and resets handles. Reinitialization requires a fresh or already-shut-down state.

drawFrame still does not receive World and performs no block queries, extraction or buffer uploads. main synchronizes notified mutations before drawing, and drawFrame reuses the resulting cached buffers. Direct writes bypassing the World mutation interface do not trigger reconstruction.

### Default GPU geometry and submission scopes

| Measure | Previous full-cube submissions | Current chunk meshes |
| --- | ---: | ---: |
| Represented blocks in the fixture | 27 | 27 |
| Indexed world draw calls per frame | 79 | 12 |
| Submitted indices per frame | 972 | 468 |
| Submitted triangles per frame | 324 | 156 |
| Shared cube / nonempty chunk meshes | One shared cube | Four chunk meshes |
| World-mesh buffer content | 624 bytes | 8,112 bytes |

Each of the four nonempty fixture chunks contains three material groups, giving 12 indexed world calls before selection visuals. Totals by material are 144 side indices, 150 top indices and 174 dirt indices. The default startup diagnostic is:

```text
Chunk meshes: 4; vertices: 312; indices: 468; faces: 78; provisional faces: 0; represented blocks: 27
```

opaqueBlocks counts all processed opaque cells. representedBlocks counts distinct cells with at least one face in the submitted mesh; the frame's blocks counter now sums this second quantity. Fully covered cells are absent from that counter. It is not an on-screen visibility count: no frustum culling is implemented.

With the current 20-byte MeshVertex and four-byte indices, the new geometry contains 312 × 20 + 468 × 4 = 8,112 bytes. The previous 624-byte cube was reused for every block, so fewer submissions do not imply smaller geometry buffers in this scene. These figures exclude textures, driver allocations, metadata and temporary CPU storage; they are not total RAM/VRAM measurements. Back-face culling, texture arrays/atlases, greedy merging, lighting and asynchronous meshing remain unimplemented.

## SELECTIVE MESH RECONSTRUCTION

WorldChanges stores a std::set<ChunkKey>, where each key is a global chunk address. setBlock marks a changed owner and any face neighbor touched by local coordinate 0 or ChunkSize-1. A local corner marks four chunks, not a diagonal cube of eight. Changing opaque material still invalidates geometry/material data. Identical writes succeed without notification; missing writes, absent removals, duplicate region creation and capacity rejection add no work.

ensureRegion/removeRegion mark the region volume and its six exterior face slabs. The default 2-cubed region produces 32 unique keys before overlap with other notifications. Some keys address absent regions or empty chunks and therefore produce no GPU upload. Missing-to-known-Air transitions can preserve the visible shape while changing provisional-face metadata.

Marking happens before storage mutation. Set allocation failure may leave conservative extra pending work, but a completed mutation must not silently bypass notification. clearWorld marks current regions before clearing; initializeTestWorld uses it on reset and failure. Callers must mutate a World through its functions: direct edits of public maps/cells or regions.clear() bypass this teaching interface.

markChunk uses wider arithmetic and queues only complete chunks within the existing Surface block-coordinate domain. The change set is graphics-independent and has one consumer at this stage. Multiple edits before synchronization share one key and rebuild from final data; editing and undoing before the flush may still cause a rebuild.

synchronizeMeshes returns immediately for an empty set. Otherwise it reserves staging/final record capacity, builds CPU results for pending keys and uploads only nonempty replacements. Missing/empty results remove old geometry without creating empty buffers. Existing active GL objects remain intact while the batch is prepared.

On preparation failure, temporary objects are released, active meshes remain, and pending keys are retained. The World edit itself is not rolled back. main reports the failure, leaves the loop, cleans resources while the context is valid and returns 1. On success, the renderer retires affected old records, transfers staged ownership and clears the set. Unaffected mesh handles are reused.

| MeshUpdateStats field | Scope |
| --- | --- |
| queuedChunks | Pending keys considered, including absent chunks. |
| rebuiltChunks | Present chunks rebuilt on the CPU, including empty results. |
| uploadedMeshes | Nonempty replacement meshes confirmed by this synchronization. |
| removedMeshes | Retired old GPU records, including replaced versions; not the net decrease in mesh count. |

The non-queued fields report committed work and remain zero after a failed preparation. These values are separate from frame draw counters and cadence statistics. In the demo, they are logged only when queuedChunks is nonzero.

The batch is synchronous and single-threaded. Old/new GPU resources temporarily coexist, increasing peak geometry storage. There is no per-frame rebuild budget, background job system, versioned multi-consumer change log or in-place buffer-capacity reuse yet. The active mesh vector is scanned/erased for affected keys; a larger world may need indexed lookup and measured scheduling changes. WorldRegionLimit does not independently bound pending history accumulated before synchronization.

## CAMERA-RAY BLOCK SELECTION

castBlockRay queries World without changing block data, creating regions or rebuilding meshes. It traverses the centered unit-cell grid in ray order using incremental boundary distances. The origin is converted from camera/render coordinates to global World coordinates; the finite nonzero direction is normalized, so distance and reach use world units. Grass and Dirt are the supported full-cube targets.

BlockSelectionReach is 6.0. The endpoint is inclusive, and distance is to the entry surface. Cells are centered at integer coordinates: ordinary ownership uses floor(coordinate+0.5), with the forward-side initial cell chosen at an exact moving-axis boundary. A zero direction component does not advance on that axis. Exactly equal computed crossing distances advance together; cells touched only at an edge/point are skipped, and a tied entry normal uses X, then Y, then Z priority. Near ties are not merged with an arbitrary epsilon.

RaycastResult reports status, global block, type, entry normal, distance, visitedCells and startedInBlock. Hit/NoHit, RegionMissing, CoordinateOutOfRange, InvalidRay and TraversalLimit are distinct. Selection stops at the first unknown region; missing is not treated as known Air. The default budget is 128 queried cells, with a hard parameter limit of 4096. Invalid input is rejected, direction normalization is scaled to avoid numerical overflow, and coordinate additions are checked before narrowing to int.

A solid initial cell returns Hit at distance 0, normal (0,0,0) and startedInBlock=true, including boundary cases covered by the ownership convention. The CPU result is retained, but drawSelectionLines suppresses the outline for this state. The camera currently has no collision, so this is a deliberate visual rule for free flight. A zero normal does not define a valid placement face; BlockEditing rejects initial-solid hits.

SceneSpace shares inverse translations between World positions and the centered fixture frame. The data origin moved to (-2,8,-2) to provide known Air below the platform without adding regions or changing its rendered placement. A point below the known region boundary, around render Y=-8.5, can still produce RegionMissing; a target beyond six units can still produce NoHit. This finite fixture is not streaming or an infinite empty world.

The query runs after notified edits and mesh synchronization, before drawing. The title appends the current result at its existing report cadence. F9 prints it immediately on a press transition, including framebuffer width/height. Merely looking at blocks does not enqueue changes. BlockEditing separately casts a fresh ray when an edit is requested. The visual query runs after that mutation and synchronization, so it highlights the state that will actually be drawn.

### Crosshair, outline and depth

A separate flat-color program and static VAO/VBO contain 24 position vertices for twelve unit-cube edges, followed by four vertices for two crosshair segments. glDrawArrays uses GL_LINES; its first/count values are vertex units, not EBO byte offsets. The 28 positions occupy 336 bytes of vertex-buffer content, excluding driver allocations and other resource storage.

The outline uses the exact unit cube translated to the selected global block through SceneSpace. Filled world triangles use polygon-offset depth, which is disabled before the line pass. This preserves shared borders without enlarging edges into the floor or adjacent cubes. The outline retains a depth test without depth writes; genuinely occluded edges remain hidden. The crosshair is white, drawn in clip space without depth testing and scaled using actual framebuffer pixels. Depth write/test/LESS state is restored afterward; all new resources are covered by partial-initialization and shutdown cleanup.

| Default-scene visual state | Total calls | Triangle indices / triangles | Line vertices |
| --- | ---: | ---: | ---: |
| Crosshair only: no hit, unknown data or initial solid cell. | 13 | 468 / 156 | 4 |
| Exterior Hit with outline and crosshair. | 14 | 468 / 156 | 28 |

draws includes both indexed triangle calls and line calls. tris counts only triangle indices divided by three. line verts counts only vertices submitted as lines. Therefore 13 draws does not universally imply NoHit: the inside-block rule can retain Hit while drawing only the crosshair. Demo edits can change the world submission counts; add one crosshair draw and an outline draw only when its exterior-hit condition is satisfied.

## RAY-BASED BLOCK EDITING

Input produces EditAction::None, Break or Place and retains the selected placement material; it does not mutate World. Each active update clears the previous intent before reading button transitions. main applies the requested edit after camera input and the optional development demo, before synchronizeMeshes, then casts the visual ray again before drawing. Frames without an edit do not perform the additional editing ray.

applyBlockEdit receives World&, the action, global ray origin/direction, material, reach and traversal budget. It returns EditResult with a typed status, the fresh ray result and position/before/after fields for confirmed Applied changes. It never trusts a prior-frame hit. renderToWorldPoint converts the camera origin; the direction is unchanged by the scene translation.

Break replaces the exterior hit cell with Air. Place computes hit.block + hit.normal using a checked wider integer addition, accepting only one of six unit face normals. The candidate must be in the int domain, belong to a present region, contain known Air and not contain or touch the camera point within its closed unit box. Grass and Dirt are the supported placement materials. A candidate is queried independently because a tied diagonal entry can identify a face neighbor the traversal did not visit. Initial-solid hits are rejected for both actions.

No target, unknown data, occupancy, camera overlap, invalid input/domain and query limits produce explicit results and leave blocks and pending notifications unchanged. All writes use setBlock, so the existing owner/face-neighbor notifications and staged GPU reconstruction apply across chunk/region borders. The editor neither creates regions implicitly nor clears the renderer's pending work.

If allocation fails while World marks chunks before writing, the block is not written but conservative pending keys may remain. AllocationFailed causes controlled shutdown through the existing cleanup path. GPU synchronization failure also ends the application; it does not roll World back. Edit messages are diagnostics, not an undo log.

The console reports applied edits and rejection reasons; the title appends place Grass/Dirt at its normal refresh cadence. There is no inventory, mining duration, hold-repeat, full player collision, save/load or undo yet. Closing and reopening reinitializes the fixture.

## PERFORMANCE DIAGNOSTICS

The window title updates after approximately 0.5 seconds of accepted intervals and shows FPS, average/maximum milliseconds per interval, and the last sampled frame's blocks/draws/triangles. blocks now counts distinct cells represented by faces in submitted chunk meshes; draws counts actual indexed triangle and array line calls; triangles is the triangle-index count divided by three, and line verts records the submitted line vertices when nonzero. These figures do not establish pixel visibility or GPU execution time. A report uses its actual accumulated duration even if it exceeds the configured interval. The console prints session statistics once at shutdown.

FPS is sampleCount / elapsedSeconds. Mean frame duration is 1000 × elapsedSeconds / sampleCount. The maximum is retained separately; an average of instantaneous FPS values is not used.

The timer samples consecutive glfwSwapBuffers return points. It includes intervening events, input, edits and synchronous mesh rebuilding when requested, rendering commands, diagnostic work and presentation waits. This measures application cadence, not exclusive CPU/GPU execution time, utilization percentage or physical display timestamps. VSync can constrain that cadence. Camera delta clamping does not affect samples.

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

### Textured chunk-mesh checkpoint observations

I recorded separate summaries for Debug and Release in 960 × 540 windows. main.cpp requests swap interval 1; actual framebuffer dimensions and driver presentation behavior were not recorded for these runs.

Debug, launched with `.\build\debug\voxel.exe`:

```text
Voxel Lab | 59.9 FPS | avg 16.69 ms | max 146.93 ms | blocks 27 | draws 12 | tris 156 | samples 3361
```

Release:

```text
Voxel Lab | 60.0 FPS | avg 16.66 ms | max 16.94 ms | blocks 27 | draws 12 | tris 156 | samples 1622
```

| Build | FPS | Mean interval | Maximum interval | Samples | Estimated sampled active time |
| --- | ---: | ---: | ---: | ---: | ---: |
| Debug | 59.9 | 16.69 ms | 146.93 ms | 3,361 | 56.10 s |
| Release | 60.0 | 16.66 ms | 16.94 ms | 1,622 | 27.02 s |

Estimated active time is sample count multiplied by the rounded mean, not measured wall-session duration. Both readings confirm the expected 27/12/156 submission counts. The prior 27/79/324 counts remain documented above as historical observations.

The Debug maximum shows at least one longer interval; the summaries do not reveal its cause, frequency or percentile distribution. Different sample counts, run lengths and unrecorded routes/warm-up prevent attributing the difference in maxima to the build configuration alone. The near-60 averages with requested VSync do not establish an increase in processing throughput. Hardware/driver metadata for these specific runs was not recorded. The measured cadence includes presentation waits, rather than isolating CPU or GPU work.

### Selective-reconstruction checkpoint observations

I recorded three separate summaries, all with the window maximized. Actual window/client and framebuffer dimensions were not recorded; these readings must not be labeled 960 × 540 or treated as directly matching the previous fixed-window runs. main.cpp still requests swap interval 1; actual driver behavior was not measured.

Debug:

```text
Voxel Lab | 60.0 FPS | avg 16.67 ms | max 79.43 ms | blocks 27 | draws 12 | tris 156 | samples 1748
```

Release:

```text
Voxel Lab | 59.9 FPS | avg 16.69 ms | max 113.77 ms | blocks 27 | draws 12 | tris 156 | samples 2789
```

mesh-demo:

```text
Voxel Lab | 59.9 FPS | avg 16.68 ms | max 109.08 ms | blocks 27 | draws 12 | tris 156 | samples 3522
```

| Profile | FPS | Mean interval | Maximum interval | Samples | Estimated sampled active time |
| --- | ---: | ---: | ---: | ---: | ---: |
| Debug | 60.0 | 16.67 ms | 79.43 ms | 1,748 | 29.14 s |
| Release | 59.9 | 16.69 ms | 113.77 ms | 2,789 | 46.55 s |
| mesh-demo | 59.9 | 16.68 ms | 109.08 ms | 3,522 | 58.75 s |

Times are estimates from sample count × rounded mean, not measured wall-session duration. The inspected build/mesh-demo cache currently selects Debug and enables VOXEL_ENABLE_MESH_EDIT_DEMO. The numerical demo reading was supplied under its profile name; it did not explicitly state its build configuration or which edit actions occurred during sampling. The 27/12/156 fields identify only the last sampled frame, not the complete workload of the session. Route, warm-up, exact peak location and run-specific hardware/driver details remain unrecorded.

#### Sample count and longer frame intervals

There is no 3,000-sample threshold in the statistics implementation. It increments scalar totals and retains one running maximum; it does not append frame records to a growing list or begin a wait when that count is reached. With roughly 60 FPS, 3,000 samples correspond to about 50 seconds of sampled active time.

Longer observation can increase the opportunity to capture rare slow intervals, but these captures already show 79.43 ms at a final count of 1,748 and 113.77 ms at 2,789. A final count does not locate the maximum: a run ending at 3,522 could have reached its peak much earlier. The summary therefore neither establishes a trigger at 3,000 nor identifies a cause such as reconstruction, rendering, presentation or other system work.

VSync-related presentation waiting can be part of ordinary intervals too; the maximum is not a separate measurement of waiting time. These near-60 averages do not imply uniform frame pacing or isolate CPU/GPU execution. Different durations, window states, workloads and configurations prevent causal comparison of the maxima. Equal-duration repeated runs with the same recorded framebuffer size, scene, camera route and VSync setting would provide a better comparison. Locating a peak will require future per-frame index/timestamp and duration records; those are not recoverable from these summaries.

### Camera-ray selection observations before the visual corrections

I recorded these three maximized-window runs before correcting shared outline edges, moving the data fixture to Y=8 and suppressing the outline for an initial solid cell. They describe the earlier uncommitted source snapshot and must not be attributed to the final corrected source. No replacement benchmark summary has been recorded for that final state yet.

Debug:

```text
Voxel Lab | 60.1 FPS | avg 16.64 ms | max 98.12 ms | blocks 27 | draws 13 | tris 156 | line verts 4 | samples 5172
```

Release:

```text
Voxel Lab | 60.1 FPS | avg 16.65 ms | max 85.29 ms | blocks 27 | draws 13 | tris 156 | line verts 4 | samples 2079
```

mesh-demo:

```text
Voxel Lab | 60.0 FPS | avg 16.67 ms | max 76.23 ms | blocks 27 | draws 13 | tris 156 | line verts 4 | samples 2013
```

| Profile | FPS | Mean interval | Maximum interval | Samples | Estimated sampled active time |
| --- | ---: | ---: | ---: | ---: | ---: |
| Debug | 60.1 | 16.64 ms | 98.12 ms | 5,172 | 86.06 s |
| Release | 60.1 | 16.65 ms | 85.29 ms | 2,079 | 34.62 s |
| mesh-demo | 60.0 | 16.67 ms | 76.23 ms | 2,013 | 33.56 s |

Estimated times use the rounded mean, not measured wall-session duration. Exact maximized framebuffer dimensions, warm-up, route, peak location, run-specific hardware/driver and demo edit activity were not recorded. The demo profile was supplied by name; the inspected cache selected Debug, which is configuration context rather than independent historical run verification. main.cpp requests swap interval 1.

All three last sampled frames submitted only the crosshair: 13 draws and four line vertices. This does not describe every earlier frame. The Debug maximum came from a longer observation than the other two; the different maxima do not identify the cause of a delay or establish a throughput comparison. The shorter Release/demo captures also contain long intervals before 3,000 samples. The visual regressions were reproduced and corrected separately from these timing summaries.

After the fixes, I repeated the data and visual acceptance checks, including the inside-block rule. Those checks establish functional behavior; they do not create new performance measurements or recover missing metadata from the earlier runs.

### Ray-based editing checkpoint observations

I recorded the following checkpoint 3.21 summaries after completing the break/place tests. Debug and Release used maximized windows; I did not record their actual framebuffer dimensions. The mesh-demo window state and framebuffer size were not recorded. The source requests swap interval 1; actual driver presentation behavior was not measured.

Debug:

```text
Voxel Lab | 60.0 FPS | avg 16.67 ms | max 78.87 ms | blocks 59 | draws 13 | tris 408 | line verts 4 | samples 3686
```

Release:

```text
Voxel Lab | 60.0 FPS | avg 16.68 ms | max 86.91 ms | blocks 42 | draws 13 | tris 340 | line verts 4 | samples 3159
```

mesh-demo:

```text
Voxel Lab | 60.0 FPS | avg 16.67 ms | max 57.45 ms | blocks 53 | draws 13 | tris 336 | line verts 4 | samples 3171
```

| Profile | FPS | Mean interval | Maximum interval | Samples | Last represented blocks / triangles | Estimated sampled active time |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Debug | 60.0 | 16.67 ms | 78.87 ms | 3,686 | 59 / 408 | 61.45 s |
| Release | 60.0 | 16.68 ms | 86.91 ms | 3,159 | 42 / 340 | 52.69 s |
| mesh-demo | 60.0 | 16.67 ms | 57.45 ms | 3,171 | 53 / 336 | 52.86 s |

The time estimates use sample count multiplied by the rounded mean; they are not measured wall-session durations. The mesh-demo cache currently selects Debug and enables its development controls, which records configuration context rather than proving the historical run's build type. Warm-up, camera route, edit sequence, scene evolution and the location of the maximum were not recorded.

The final represented-block/triangle counts are 59/408, 42/340 and 53/336. These differ from the 27/156 initial fixture and from one another, so the runs do not share a controlled geometry workload. The summary keeps the last sampled frame's submission counters, not the number of edits, all occupied cells or a session-wide geometry average. Thirteen draws and four line vertices indicate only the crosshair was submitted in that last frame, not that no outline appeared earlier.

All three rounded averages are near 60 FPS, while the maxima show longer individual active intervals. These summaries do not establish uniform frame pacing, measure GPU throughput, isolate mesh-rebuild cost or rank Debug against Release. A final sample count above 3,000 does not locate or explain a peak. I will use a fresh unchanged fixture for comparable baseline captures and record edited scenarios separately with a specified edit sequence.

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

Define a player body volume and CPU collision queries before adding gravity. Extend placement safety from the camera point to the player's occupied volume, then develop movement resolution through separate tested milestones. The current free-flight camera and point-overlap guard do not implement body collision.

Inventory, mining duration, placement previews, persistence, partial shapes, transparency, greedy merging, culling, lighting and background/budgeted rebuilding remain separate work. Non-cube shapes will need intersection tests within the traversed cell, rather than accepting every occupied cell as a full cube. The compact statistics panel remains planned for the bottom-right corner.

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
- How to convert exposed-face descriptors to chunk-local textured vertices and 32-bit indices.
- How outward winding, UV orientation and material ranges define complete indexed quads.
- How to separate index counts from EBO byte offsets and describe a vertex with sizeof/offsetof.
- How to upload nonempty chunk meshes once and reuse them without per-frame World queries.
- How explicit ownership and context lifetime cover partial GPU allocation and cleanup.
- Why represented blocks differ from all opaque cells and from actual screen visibility.
- Why fewer calls/triangles can increase geometry storage and leave VSync-limited FPS unchanged.
- How separately labeled Debug/Release summaries preserve useful context without proving causation.
- How to deduplicate pending chunk work and derive face-neighbor invalidation from local coordinates.
- Why region-presence transitions and tracked resets affect both old geometry and provisional boundaries.
- How no-op and rejected mutations differ from successful data changes that need notification.
- How staged GPU replacement preserves active resources and pending work on preparation failure.
- Why synchronizing derived geometry is separate from rolling back World data or committing with Git.
- How incremental caches can be checked against a complete reconstruction.
- How a conditional CMake option isolates development-only test inputs from normal builds.
- Why a running maximum and final sample count do not locate a frame-time spike or establish its cause.
- How a normalized camera ray measures reach in world units and traverses centered cells in entry order.
- How zero components, exact ties, negative coordinates, numerical limits and unknown data affect ray results.
- How an independent ray/box oracle can validate a grid traversal algorithm.
- Why inverse scene translations must be shared between drawing, picking and selection visuals.
- How GL_LINES vertex counts differ from triangle indices while both contribute draw calls.
- How exact outline geometry, polygon-offset filled depth and restored depth state handle shared borders.
- Why Hit from an initial solid cell can be retained without drawing its outline.
- How targeted visual regression checks complement passing CPU tests and historical benchmarks.
- How to separate input intent, gameplay validation, World mutation and derived GPU data.
- Why a detected press differs from a held button and why cursor capture must not edit the world.
- How checked entry-normal addition, availability, occupancy and camera-point overlap constrain placement.
- Why edits need a fresh query and the visual target must be queried again after mutation and synchronization.
- How rejected commands preserve existing data/notifications and how typed results differ from allocation exceptions.
- Why edited scenes and last-frame counters require separate benchmark workload records.
- How to test changes, investigate errors and record progress with Git.
