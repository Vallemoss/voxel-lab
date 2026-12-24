# VOXEL LAB

A C++ voxel-game study project with an original renderer, developed through tested milestones in programming, computer graphics and world simulation.

## Current state

The game and renderer use C++20, OpenGL 3.3 Core, GLFW, GLAD and GLM.

- Native 64 × 64 block textures and cached exposed-face meshes with tight spatial bounds.
- Chunk/region storage with signed global queries and tracked neighboring-mesh updates.
- Fixed-tick walking, gravity and jumping, with visual interpolation for camera and selection.
- Swept collision, wall sliding, safe reset and separate physical/visual placement guards.
- Player-driven terrain streaming, safe spawn, back-face and frustum culling, 27 CPU tests and an optional OpenGL integration test.

Checkpoint 3.38 extends the [repeatable exploration capture](https://github.com/Vallemoss/voxel-lab/wiki/Performance-Diagnostics) with a seeded hills route, automatic jumping, edit-preservation checks and repeated-run reconciliation. Run `exploration_benchmark.exe` from a game build directory while keeping the project root as the working directory. Run `python tools/capture_exploration.py --scenario hills --runs 3` from the project root for a verified series. Captures are stored under `benchmark-results/`. Terrain shifts remain staged across frames and edits last until the game closes.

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

## Controls

Left click captures the cursor without editing. With capture active: WASD walks horizontally, Space requests one grounded jump per fresh press, the mouse looks, left click breaks and right click places. Shift has no movement action. Use 1/2 for Grass/Dirt, Escape to release, R for a collision-checked pose reset and F9 for physical/visual, mesh-bound and culling diagnostics; F10 toggles interpolation. On procedural terrain, F9 also reports region ranges, cache occupancy and staging progress. R requests a safe return to the origin and preserves edits. The reset can fail if the cache cannot retain all edits or the spawn area is blocked. Holding an edit button or Space does not repeat the action; gravity continues with a free cursor while the window is active.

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
