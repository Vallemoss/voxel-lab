# VOXEL LAB

A C++ voxel-game study project with an original renderer, developed through tested milestones in programming, computer graphics and world simulation.

## Current state

The game and renderer use C++20, OpenGL 3.3 Core, GLFW, GLAD and GLM.

- A fantasy pixel-art hotbar, faithful floor/wall torches, cached volumetric fire, bounded smoke and animated held-torch light.
- Occluded skylight and RGB emission in a bounded local field; diffuse-bounce GI remains planned.
- Reference-derived 16/32/64 block textures and cached exposed-face meshes with tight spatial bounds.
- Chunk/region storage with signed global queries and tracked neighboring-mesh updates.
- Fixed-tick walking, gravity and jumping, with visual interpolation for camera and selection.
- Swept collision, wall sliding, safe reset and separate physical/visual placement guards.
- Player-driven 3D terrain streaming, safe spawn, back-face culling and frustum culling.
- A 12–32 chunk visual radius with bounded distant LOD meshes and adaptive horizon fog.
- 115 C++ regression cases across labeled subsystem suites, asset-validation and comparison suites when Python 3 is available and a separate OpenGL integration test.

Checkpoint 3.147 acquires complete roof coverage on a revision-checked CPU worker with incremental immutable snapshots; current-hand RGB and the 33^3 field remain synchronous. Initial interactive coverage is prepared during loading. [Checkpoint evidence and limits](https://github.com/Vallemoss/voxel-lab/wiki/Lighting-Coverage-and-Geology) records correctness, cold completion, pending work and scoped frame measurements; [hotbar and torches](https://github.com/Vallemoss/voxel-lab/wiki/Hotbar-and-Torches) documents the retained artwork and lighting contracts.

Terrain shifts are staged across frames. Without --save, edits last until the game closes. Run `python tools/capture_exploration.py --scenario hills --runs 3` for a verified series under `benchmark-results/`.

Launch the current natural terrain with `.\build\release\voxel.exe --world natural --texture-quality low`. Both --texture-quality and the earlier --textures spelling are accepted; `voxel.exe --help` lists the supported options and world profiles.

The hotbar uses an isolated PNG extracted directly from the approved concept, retaining its frame, ornaments, icons and numbers. Selection and temporary serif name plates are separate GPU sprites; editable GIMP masters stay private in art/.

The [source tree](https://github.com/Vallemoss/voxel-lab/wiki/Architecture) groups application code, diagnostics, player systems, rendering, terrain and world data in separate directories.

No controlled comparison with Minecraft Java Edition has been made.

Reference PC: Intel Core i5-9400F, RTX 2060 6 GB, 16 GB DDR4-3200 single-channel RAM and a 1 TB Kingston FURY Renegade NVMe M.2 SSD. [Benchmark environment and data sources](https://github.com/Vallemoss/voxel-lab/wiki/Benchmark-Environment) distinguish hardware declarations from capture-specific settings.

## Build and run on Windows

Follow [Getting Started](https://github.com/Vallemoss/voxel-lab/wiki/Getting-Started) for the MSYS2 UCRT64 dependency setup. From PowerShell in the project root, with those tools installed:

```powershell
cmake -S . -B build/debug -G Ninja "-DCMAKE_BUILD_TYPE=Debug" "-DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe" "-DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe" "-DCMAKE_MAKE_PROGRAM=C:/msys64/ucrt64/bin/ninja.exe" "-DCMAKE_PREFIX_PATH=C:/msys64/ucrt64" -DBUILD_TESTING=ON -DVOXEL_BUILD_GAME=ON -DVOXEL_ENABLE_MESH_EDIT_DEMO=OFF
cmake --build build/debug --parallel 2
ctest --test-dir build/debug --output-on-failure --no-tests=error
.\build\debug\voxel.exe
```

Run each command after the previous one succeeds. Start the executable from the project root so its relative asset paths resolve. [Release, data-only and development-demo commands](https://github.com/Vallemoss/voxel-lab/wiki/Getting-Started) and controlled render capture commands are documented in the wiki. Captures are stored locally under the Git-ignored benchmark-results/ directory.

## World generation

Use .\build\release\voxel.exe --world natural --seed 1337 to repeat the default landscape. Natural blends the current Plains and Highlands terrain. Use --world plains-v2 or --world highlands-v2 for current biome fixtures; --world reaches preserves the previous signed generator. Older profiles remain available for compatible saves. Heights span Y=-256..+256, with sea reference Y=0. Water and lava render from stored material cells; fluid simulation and entities remain planned. Seeds are unsigned decimal integers in 0..4294967295. The fixed benchmark scenes and mesh demo reject world options.

Torches require a full opaque floor or wall support. Breaking the support removes its mounted torches. Native Low32 tool art is shared across environment quality tiers. [Hotbar and lighting contracts](https://github.com/Vallemoss/voxel-lab/wiki/Hotbar-and-Torches) document controls, limits and regression captures.

## Controls

Click once to capture the cursor. That click does not edit the world. Gravity continues while the window is active, even with the cursor released.

| Input | Action |
| --- | --- |
| WASD, mouse, Space | Walk at 6 blocks/s, look around and jump from the ground. |
| Shift + movement | Sprint at 10 blocks/s; either Shift key works. |
| Left / right click | Break or place one block per press while captured. |
| 1–9 / mouse wheel | Select the nine-slot creative hotbar; slot 9 holds the torch. Names appear briefly after selection. |
| Escape | Release the cursor. |
| R | Request a safe reset to the origin. A blocked spawn or a full cache of edits can prevent a reset. |
| F3 / F4 | Toggle the lower-right statistics panel or change its size. |
| F3+G / F3+H / F3+C | Toggle chunk/region borders, switch spatial statistics or copy camera coordinates. |
| F9 / F10 | Print detailed diagnostics or toggle visual interpolation. |
| F12 / Shift-F12 | Increase or decrease view distance within 12–32 chunks. |

## Documentation

| Topic | Wiki pages |
| --- | --- |
| Start and test | [Home](https://github.com/Vallemoss/voxel-lab/wiki/Home) · [Getting Started](https://github.com/Vallemoss/voxel-lab/wiki/Getting-Started) · [Testing](https://github.com/Vallemoss/voxel-lab/wiki/Testing) |
| Design and code | [Player and Collision](https://github.com/Vallemoss/voxel-lab/wiki/Player-and-Collision) · [Architecture](https://github.com/Vallemoss/voxel-lab/wiki/Architecture) · [World and Regions](https://github.com/Vallemoss/voxel-lab/wiki/World-and-Regions) · [Procedural Terrain](https://github.com/Vallemoss/voxel-lab/wiki/Procedural-Terrain) · [Rendering](https://github.com/Vallemoss/voxel-lab/wiki/Rendering) |
| Controls and assets | [Controls and Editing](https://github.com/Vallemoss/voxel-lab/wiki/Controls-and-Editing) · [Art Direction and Assets](https://github.com/Vallemoss/voxel-lab/wiki/Art-Direction-and-Assets) |
| Plan and learning | [Roadmap](https://github.com/Vallemoss/voxel-lab/wiki/Roadmap) · [Learning Log](https://github.com/Vallemoss/voxel-lab/wiki/Learning-Log) |
| Performance | [Performance Diagnostics](https://github.com/Vallemoss/voxel-lab/wiki/Performance-Diagnostics) · [Benchmark History](https://github.com/Vallemoss/voxel-lab/wiki/Benchmark-History) |

## LICENSE AND AUTHORSHIP

Copyright (c) 2026 Vallemoss.

The original project material is available under the custom [Voxel Lab Local Use and Contribution License 1.1](LICENSE). This is source-available software with restricted redistribution.

- You may study, compile, run and locally modify the covered material for your own use, and keep private copies.
- You may create GitHub forks, publish your source changes within those forks and submit pull requests to this repository.
- Other redistribution or republication of covered source, binaries, assets or documentation requires prior written permission, even when credit is provided.
- Preserve copyright, license and authorship notices. Identify your own changes without claiming authorship of the original project or presenting your fork as an official release.
- Third-party components retain their own licenses. Their notices are listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

The full LICENSE defines the permissions and restrictions. Canonical repository: [Vallemoss/voxel-lab](https://github.com/Vallemoss/voxel-lab).

## Local world files

Create a local directory with `New-Item -ItemType Directory -Force world-saves`. Run `.\build\release\voxel.exe --save world-saves/first.vlw` and close normally to save. Resume with `--load world-saves/first.vlw --save world-saves/second.vlw`. Choose a new destination each time. Existing files are preserved. Loaded settings override the default profile and cannot be combined with --world or --seed. Position resets to a safe origin spawn. There is no autosave; edited-region cache limits still apply.

The opt-in `--world frontier --seed 1337` profile combines climate, biome-dependent surface materials, hills and caves. New frontier worlds use generator profile 6. Profile 5 remains available to load compatible older saves. The default is now natural; saved profile IDs preserve older sampling rules.

Block and furniture texture tiers are 16/32/64 pixels. Character, equipment and tool tiers are 32/64/128 pixels. Low, Medium and High environment textures are available with --texture-quality low|medium|high (--textures remains an alias). Low remains the default. Character textures are planned separately. Runtime exports use `assets/textures/{low,medium,high}/atlas.png`. GIMP XCF masters stay private under `art/`, including the seamless base materials and the expanded surface assets.

Visual controls use F5 for the effects master switch, F6 to pause the day cycle, F7 for directional lighting, F8 for distance fog and F11 for the procedural sky. F5 off presents the unlit artwork with the flat background. The 20-minute cycle pauses when the application is inactive. Normal gameplay enables effects; controlled benchmark modes keep them off.

The current block textures are reconstructed directly from the approved ImageGen source through GIMP. Use --texture-quality high for the closest 64px rendition, or medium for 32px. All tiers are independently sampled from the same original crop, followed by narrow border corrections for continuous tiling. Resizing to a smaller grid necessarily removes detail. F5 disables optional lighting/sky/fog when comparing raw artwork.

Environment art is packaged as one padded atlas PNG per quality. [Texture atlas and tile continuity](https://github.com/Vallemoss/voxel-lab/wiki/Texture-Atlas) documents the layout, validation and paired measurements. Its 69 active layers are uploaded to a single 2D texture array. Matching tile edges reduce hard seams, and a visible chunk uses one indexed terrain draw. The central artwork is preserved. Periodic motifs remain visible because one tile per material still repeats.

## Wide worlds

New games use natural generator profile 11 with block heights in Y=-256..256 and sea reference Y=0. Static water/lava cells and their presentation are available; fluid propagation and entity simulation remain planned. Use --view-distance 12..32, default 12. Nearby voxels retain the bounded editable/collidable window. Distant terrain uses incrementally generated 1/2/4-block heightfield meshes and adaptive horizon fog. Distant caves and overhangs are approximate, and coarse LOD can omit small edits visually. Stored edits remain available when their detailed region is restored. The finite edited-region cache can still refuse shifts when full. F3 reports visual radius, complete rings and pending work. [Contracts and measurements](https://github.com/Vallemoss/voxel-lab/wiki/Wide-Worlds) and the [geography/habitat catalog](https://github.com/Vallemoss/voxel-lab/wiki/Geography-and-Habitats) document this stage.

Reproduce scoped lighting acceptance with `tools/compile_lighting_acceptance.py` and the versioned common harness. It links existing clean engine objects without modifying the historical checkout; Wiki acceptance distinguishes terrain-only comparisons, source effects and synchronous CPU updates.

Checkpoint 3.143 completed isolated clean-engine measurements and the four-configuration regression matrix. The 209x209 roof footprint remains synchronous: controlled full updates measured about 355 ms resident / 415 ms unallocated medians and can hitch. Connected lighting and volumetric effects also add scoped GPU cost; no speedup or gameplay-FPS claim is made. [Measured acceptance, tails and provenance](https://github.com/Vallemoss/voxel-lab/wiki/Hotbar-and-Torches#3143---measured-acceptance-and-remaining-synchronous-cost) record the limits. Performance captures identify ancestor f45ebbc; this final README-only record does not alter measured engine code.

Run `build/release/runtime_benchmark.exe benchmark-results/my-light-route --radius 12 --speed 6 --frames 480 --events` from the project root. Repeat with radii 16/24/32 and speed 10 for sprint-speed camera routes. The output directory must be new. `tools/summarize_runtime.py` preserves tails and missing GPU samples, groups lighting phases and rejects incompatible scope/configuration. Lighting and torch rendering were excluded by older runtime captures, so compare optimization stages against this new measured scope.

Checkpoint 3.147 completes initial roof coverage during loading and moves later 209x209 roof acquisition to one persistent CPU worker. The main thread clones at most eight relevant regions per frame with a soft 1 ms preparation gate; edits cancel obsolete snapshots and completed coverage publishes transactionally. Current-hand RGB and the 33x33x33 local field remain synchronous. Readiness checks the actual camera position against the eight-cell roof margin, and retained coverage is reported separately. Release regressions and GPU texture equivalence pass; [measurement scope and remaining limits](https://github.com/Vallemoss/voxel-lab/wiki/Lighting-Coverage-and-Geology) distinguish this roof change from a whole-frame speedup.

Checkpoint 3.148 reports requested view radius, CPU-prepared rings, GPU-presented rings and compatible resident fallback separately. A ring is presented only when every tile has the current mesh serial, LOD and representation uploaded; fog uses that presented coverage. Runtime captures identify `coverage_contract=gpu_presented_v2`, so old CPU-only coverage rows are not equivalent. [Coverage contracts and validation](https://github.com/Vallemoss/voxel-lab/wiki/Lighting-Coverage-and-Geology) include interrupted requests, edits and profile changes.

Checkpoint 3.149 limits distant terrain proxies to opaque full cubes and fluids. Torches keep their dedicated renderer instead of creating raised horizon surfaces or cave slabs. Cave meshes also reject mismatched seed/profile/height settings. Regression fixtures preserve solid/fluid geometry across LOD1/2/4 and edited-region residency.
