# VOXEL LAB

A C++ voxel-game study project with an original renderer, developed through tested milestones in programming, computer graphics and world simulation.

## Current state

Gameplay milestone [3.318](https://github.com/Vallemoss/voxel-lab/wiki/Mining-and-Collection) - Persist ground items and verify collection across boundaries.

The game and renderer use C++20, OpenGL 3.3 Core, GLFW, GLAD and GLM.

- A fantasy pixel-art hotbar, faithful floor/wall torches, cached volumetric fire, bounded smoke and animated held-torch light.
- Occluded skylight, persistent world-anchored sky observations and placed/held RGB emission; diffuse-bounce GI remains planned.
- Geology V9 links three sizes of spring pools to local recharge, routes streams through upland lakes and deposits sediment on inner bends. [Example coordinates and measurements](https://github.com/Vallemoss/voxel-lab/wiki/Water-and-World-Studio).
- Eight crystal veins embedded in smooth Stone across all Geology profiles and Studio recipes. [Ore distribution and art](https://github.com/Vallemoss/voxel-lab/wiki/Surface-Materials-and-Fluids#embedded-crystals).
- 64x64 block masters with 32x32 and 16x16 GIMP exports and cached exposed-face meshes with tight spatial bounds.
- Chunk/region storage with signed global queries and tracked neighboring-mesh updates.
- Fixed-tick walking, gravity and jumping, with visual interpolation for camera and selection.
- Swept collision, wall sliding, safe reset and separate physical/visual placement guards.
- Player-driven 3D terrain streaming, safe spawn, back-face culling and frustum culling.
- Exact voxel geometry throughout the requested 12–32 chunk visual radius, including caves and translucent water; edge fog follows verified resident coverage.
- 154 assertion-enabled C++ regression cases across subsystem suites, asset/capture validation and explicit OpenGL integration probes. [Current test matrix](https://github.com/Vallemoss/voxel-lab/wiki/Testing).

The original geological generator uses profile 14 with contextual soil, static watersheds and sparse habitats. [Lighting, coverage and geology](https://github.com/Vallemoss/voxel-lab/wiki/Lighting-Coverage-and-Geology) records its contracts and measured limits.

Checkpoints 3.158–3.160 add collision-safe flight, predictive terrain loading, shared maximum torch level 14, lunar directional shading and bounded native preparation. [Movement and lighting regressions](https://github.com/Vallemoss/voxel-lab/wiki/Movement-and-Lighting-Regressions) retain the tests, performance tradeoffs and unresolved black-face report. Normal gameplay writes bounded schema-v3 session logs under `benchmark-results/sessions/` with raw stalls, 14 stage timings, 23 static metrics and seven motion/daylight fields.

Live native preparation primes at most one vertical column per update; complete GPU column ownership is retained until replacement finishes. The time budget remains soft. Terrain shifts are staged across frames and use velocity lookahead; ready candidates publish only when the real player fits. Unknown contacts preserve fall momentum.

Without `--save` or `--resume`, edits last until the game closes. Run `python tools/capture_exploration.py --scenario hills --runs 3` for a verified series under `benchmark-results/`.

Solo survival starts with empty storage. Add `--developer` for temporary free building and flight. The sandbox cannot open or write survival saves. Use `--toggle-sprint` for one-tap sprint and `--invert-y` for inverted vertical look. Use `--hold-sprint` and `--normal-y` to restore the defaults. These preferences persist per saved session.

Launch the current terrain with `.\build\release\voxel.exe --world geology-v9 --texture-quality low`. Both --texture-quality and the earlier --textures spelling are accepted; `voxel.exe --help` lists the supported options and world profiles.

The hotbar uses an isolated PNG extracted directly from the approved concept, retaining its frame, ornaments, icons and numbers. Selection and temporary serif name plates are separate GPU sprites; editable GIMP masters stay private in art/.

The [source tree](https://github.com/Vallemoss/voxel-lab/wiki/Architecture) groups application code, diagnostics, player systems, rendering, terrain and world data in separate directories.

No controlled comparison with Minecraft Java Edition has been made.

Reference PC: Intel Core i5-9400F, RTX 2060 6 GB, 16 GB DDR4-3200 single-channel RAM and a 1 TB Kingston FURY Renegade NVMe M.2 SSD. [Benchmark environment and data sources](https://github.com/Vallemoss/voxel-lab/wiki/Benchmark-Environment) distinguish hardware declarations from capture-specific settings.

Runtime regression series are automated with `python tools/run_runtime_series.py benchmark-results/new-series --cases cold-day cold-night --runs 3 --no-present`. The runner requires clean matching source/build metadata, retains each run separately and records coverage completion alongside timing. Offscreen-flush and hidden-window-swap captures have distinct scopes. F3+J displays streaming readiness, bounded jobs and pending horizon work. [Performance and terrain evolution](https://github.com/Vallemoss/voxel-lab/wiki/Performance-and-Terrain-Evolution) records checkpoints 3.161 onward.

Current performance/terrain milestone: **3.190**. Exact visibility and water now have integrated persistence and graphics regressions. Captures record geometry preparation time and CPU/GPU payload separately. Current README and Wiki contracts distinguish implemented behavior, progressive coverage and remaining limitations. [Contracts and validation](https://github.com/Vallemoss/voxel-lab/wiki/Water-Visibility-and-Skylight).

## World Studio

Voxel Lab World Studio is an opt-in development tool. The player build excludes it by default. The bilingual editor blends three named habitats with climate, octave, soil, river, lake, cave and vegetation controls. Drag sliders for live drafts and release to refine the terrain. Play uses permanent 2x flight with Space to ascend and Shift to descend.

Save a recipe with Ctrl+S. Run `.\build\studio\voxel.exe --studio-recipe studio-projects/biome.vls` for a transient streamed world in the developer build. Select **Upgrade to coastal drainage (VLS 4)** for spring, waterfall, groundwater and ore controls. Under **Analysis > Water**, cycle through features, inspect recharge and focus the section on 64 layers around the selected column. The editor keeps thin water seams visible during slider drags at sampled locations. At seed 1337 with zero bend, inspect the stepped fall at X -396, Z 18. Saved VLS 4 studies use the revised coastal and river sampler when regenerated. See the [test sites and Release flight survey](https://github.com/Vallemoss/voxel-lab/wiki/Water-and-World-Studio). VLS 3 recipes use oak logs and leaf blocks in both the full preview and the streamed world. Earlier recipes keep the original terrain rules and preview silhouettes.

```powershell
cmake -S . -B build/studio -G Ninja -DCMAKE_BUILD_TYPE=Release -DVOXEL_BUILD_EDITOR=ON
cmake --build build/studio --target voxel world_studio studio_tests studio_benchmark
ctest --test-dir build/studio -R '^studio_' --output-on-failure
.\build\studio\world_studio.exe
```

[World Studio documentation](https://github.com/Vallemoss/voxel-lab/wiki/World-Studio)

## Project layout

| Start here | Purpose |
| --- | --- |
| [editor/](editor/) and [src/terrain/recipe/](src/terrain/recipe/) | World Studio workspace, preview tests and biome recipe sampler. |
| [main.cpp](main.cpp) and [src/](src/) | Application loop, simulation, persistence and diagnostics. |
| [src/render/](src/render/) and [tests/render/](tests/render/) | Renderer modules and matching CPU tests, grouped by feature. |
| [tests/](tests/) | Subsystem suites, [OpenGL checks](tests/gpu/) and [Python checks](tests/python/). |
| [tools/](tools/) | Python commands, [benchmarks](tools/benchmarks/), [probes](tools/probes/) and [terrain surveys](tools/surveys/). |
| [assets/](assets/) and [external/](external/) | Runtime assets and vendored dependencies. |

[Architecture](https://github.com/Vallemoss/voxel-lab/wiki/Architecture#project-structure) maps each subsystem to its files. Generated builds, local captures, saves and editable artwork stay outside version control.

## Build and run on Windows

Follow [Getting Started](https://github.com/Vallemoss/voxel-lab/wiki/Getting-Started) for the MSYS2 UCRT64 dependency setup. From PowerShell in the project root, with those tools installed:

```powershell
cmake -S . -B build/debug -G Ninja "-DCMAKE_BUILD_TYPE=Debug" "-DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe" "-DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe" "-DCMAKE_MAKE_PROGRAM=C:/msys64/ucrt64/bin/ninja.exe" "-DCMAKE_PREFIX_PATH=C:/msys64/ucrt64" -DBUILD_TESTING=ON -DVOXEL_BUILD_GAME=ON -DVOXEL_ENABLE_MESH_EDIT_DEMO=OFF
cmake --build build/debug --parallel 2
ctest --test-dir build/debug --output-on-failure --no-tests=error
.\build\debug\voxel.exe
```

Run each command after the previous one succeeds. Start the executable from the project root so its relative asset paths resolve. [Release, data-only and development-demo commands](https://github.com/Vallemoss/voxel-lab/wiki/Getting-Started) and controlled render capture commands are documented in the wiki. Captures are stored locally under the Git-ignored benchmark-results/ directory.

## Water and visibility

A block spans one world unit and 16 logical model pixels; texture resolution remains independently selectable at 16/32/64 pixels. An exposed source-water block is 0.9 units high (14.4 model pixels). Water has a separate translucent animated pass at every distance. Waterfall crest foam requires a drop longer than three blocks; receiving ripples have separate anchors.

Exact geometry is built progressively. Requested distance and completed resident rings are separate measurements. Greedy merging combines identical coplanar faces without changing the terrain shape. Simulation is limited to loaded physical regions; it does not allocate unknown regions or simulate all visible columns. [Water, visibility and skylight](https://github.com/Vallemoss/voxel-lab/wiki/Water-Visibility-and-Skylight) describes contracts, measurements and limits.

## World generation

Use .\build\release\voxel.exe --world geology-v9 --seed 1337 --view-distance 32 to explore the default generator at its largest supported view radius. Natural blends the current Plains and Highlands terrain. Use --world plains-v2 or --world highlands-v2 for current biome fixtures; --world reaches preserves the previous signed generator. Older profiles remain available for compatible saves. Heights span Y=-256..+256, with sea reference Y=0. Water uses scheduled source, flow and falling states, seven-block lateral reach, swimming and underwater fog. Lava remains a rendered material; lava flow and entities remain planned. Seeds are unsigned decimal integers in 0..4294967295. The fixed benchmark scenes and mesh demo reject world options.

Torches require a full opaque floor or wall support. Breaking the support removes its mounted torches. Native Low32 tool art is shared across environment quality tiers. [Hotbar and lighting contracts](https://github.com/Vallemoss/voxel-lab/wiki/Hotbar-and-Torches) document controls, limits and regression captures.

## Controls

Click once to capture the cursor. That click does not edit the world. Gravity continues while the window is active, even with the cursor released.

| Input | Action |
| --- | --- |
| WASD, mouse, Space | Walk at 6 blocks/s, look around and jump from the ground. |
| Shift + movement | Sprint at 10 blocks/s on the ground. Either Shift key works in hold or toggle mode. |
| Double-tap Space | In developer mode, toggle collision-safe flight. Space ascends, Shift descends; combined speed is 10 blocks/s. |
| Ctrl in water | Toggle fast swimming at half immersion. Use W/S and camera pitch to dive or surface. Speed is capped at 6 blocks/s. |
| Hold Space underwater | Swim upward while the cursor is captured. |
| Left / right click | In survival, hold left to mine and press right to place. Developer edits are instant. |
| 1–9 / mouse wheel | Select a slot. Dimmed materials are unavailable. The title reports the selected quantity or unlimited supply. |
| B | Switch between hold and tap-to-mine. In tap mode, click again to cancel. |
| T / V | Toggle automatic tools / cycle manual selection through pickaxe, shovel, axe and hand. |
| K | Craft and equip the selected starter tool. Hand defaults to pickaxe. |
| Tab | Switch between construction and nine reserved combat slots. Combat disables block edits and crafting. |
| P | In survival construction mode, convert one oak log into four planks if space permits. |
| Escape | Release the cursor. |
| R | In developer mode, request a safe reset to the origin. A blocked spawn or a full cache of edits can prevent a reset. |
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

Create a new file once, then use the second launch command for subsequent sessions. Close the game normally between launches.

```powershell
New-Item -ItemType Directory -Force world-saves
.\build\release\voxel.exe --save world-saves/first.vlw --toggle-sprint
.\build\release\voxel.exe --resume world-saves/first.vlw
```

`--save` requires a new path. `--resume` checks the previous contents before replacing a changed world and keeps the previous file as `.bak`, `.bak.1` and so on. Keep a single writer and use a local filesystem with hard links. Keep enough free space for backups. For recovery, open a known good backup with `--load world-saves/first.vlw.bak --save world-saves/recovered.vlw`. Loading alone leaves the source unchanged. Loaded worlds supply their own profile and seed.

Walk near drops to collect them. Harvest an oak log, press P to convert it into four planks, then press K to equip a wooden pickaxe. With three cobblestones and a plank, K makes a stone tool instead. Copper tools have extraction rules but no survival recipe yet.

VLWS v3 adds ground items and mining preferences when needed. The reader accepts v1 and v2 worlds. VLWS v2 stores edits, time of day, player pose, inventory, equipment, controls and both hotbar selections. Legacy worlds start at a safe spawn with empty storage. A blocked position triggers a safe spawn search. Saving runs on normal exit only. Edited-region limits still apply. The equipment UI, active abilities and smelting are pending. See [Survival foundation](https://github.com/Vallemoss/voxel-lab/wiki/Survival-Foundation) for tests and limitations.

The opt-in `--world frontier --seed 1337` profile combines climate, biome-dependent surface materials, hills and caves. New frontier worlds use generator profile 6. Profile 5 remains available to load compatible older saves. Saved profile IDs preserve the original sampling rules.

Block and furniture texture tiers are 16/32/64 pixels. Character, equipment and tool tiers are 32/64/128 pixels. Low, Medium and High environment textures are available with --texture-quality low|medium|high (--textures remains an alias). Low remains the default. Character textures are planned separately. Runtime exports use `assets/textures/{low,medium,high}/atlas.png`. GIMP XCF masters stay private under `art/`, including the seamless base materials and the expanded surface assets.

Visual controls use F5 for the effects master switch, F6 to pause the day cycle, F7 for directional lighting, F8 for distance fog and F11 for the procedural sky. F5 off presents the unlit artwork with the flat background. The 20-minute cycle pauses when the application is inactive. Normal gameplay enables effects; controlled benchmark modes keep them off.

The current block textures are reconstructed directly from the approved ImageGen source through GIMP. Use --texture-quality high for the closest 64px rendition, or medium for 32px. All tiers are independently sampled from the same original crop, followed by narrow border corrections for continuous tiling. Resizing to a smaller grid necessarily removes detail. F5 disables optional lighting/sky/fog when comparing raw artwork.

Environment art is packaged as one padded atlas PNG per quality. [Texture atlas and tile continuity](https://github.com/Vallemoss/voxel-lab/wiki/Texture-Atlas) documents the layout, validation and paired measurements. Its 77 active layers are uploaded to a single 2D texture array. Matching tile edges reduce hard seams, and a visible chunk uses one indexed terrain draw. The central artwork is preserved. Periodic motifs remain visible because one tile per material still repeats.

## Water comparison

With testing enabled, the water trace regression checks 240 simulation ticks in each of two mirrored channels. [Flight and water measurements](https://github.com/Vallemoss/voxel-lab/wiki/Water-and-World-Studio) cover both the camera route and moving water.

Build the optional CPU probe with `cmake --build build/release --target water_comparison`. Run `.\build\release\water_comparison.exe` to compare the game and a finite slice over 240 steps. The player executable keeps its existing flow rules.

## Wide worlds

New worlds default to Geology V9 (profile 22). The selectable radius is 12–32 chunks, or 192–512 horizontal blocks. Exact voxel meshes extend to the requested boundary as columns become available. F3 reports complete rings and pending work. Nearby simulation and editing use a smaller window. The renderer can retain an extra ring up to 16 MiB without drawing it. The [flight measurements](https://github.com/Vallemoss/voxel-lab/wiki/Exact-Terrain-Performance) cover parallel warmup, resident rings, GPU buffer usage and frame times.

Build the CPU terrain probe with `cmake --build build/release --target column_stages`. Run `./build/release/column_stages.exe` to compare column caching and mesh fingerprints.

Reproduce runtime camera surveys with `build/release/runtime_benchmark.exe benchmark-results/new-route --warm-lighting --pace60 --events --radius 12 --speed 6 --frames 480`. Use a fresh output directory; `tools/summarize_runtime.py` preserves phase tails, missing GPU samples and coverage-contract differences. These surface-camera surveys include dynamic/static lighting and torch rendering and exclude player physics and HUD. Add `--shaft --world geology --seed 1337 --radius 32 --width 1920 --height 1080 --frames 1800` for the controlled production-physics fall; shaft preparation is outside the timed rows. Read the checkpoint evidence before comparing routes.

Safety fog follows compatible GPU-resident coverage while F3 retains separate desired-LOD readiness; pending LOD upgrades do not hide valid resident terrain.

Legacy profiles include Natural (11), Geology (14), Geology V2 (15), Geology V3 (16), Geology V4 (17), Geology V5 (18), Geology V6 (19), Geology V7 (20) and Geology V8 (21). Select them explicitly for older comparisons. Runtime captures accept `--world natural|geology|geology-v2|geology-v3|geology-v4|geology-v5|geology-v6|geology-v7|geology-v8|geology-v9 --seed N` and record the profile. The benchmark default remains Natural for baseline continuity.

Use `geology_scene_probe OUTPUT spring 12` for a fixed view of the Geology V5 spring. Use `landform_survey` for deterministic near/far diagnostic overlays and `geology_survey` for material/depth histograms. `geology_scene_probe OUTPUT basin|ridge 12|32` produces fully prepared 1920x1080 GPU readbacks and scoped draw samples; it excludes world preparation and interactive updates. Read the [checkpoint contracts](https://github.com/Vallemoss/voxel-lab/wiki/Lighting-Coverage-and-Geology) before comparing captures.
