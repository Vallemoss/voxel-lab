# VOXEL LAB

A study project focused on learning C++, Computer Graphics, and Game Engines, centered on a game featuring procedural world generation with voxels!

## Current state

I am building the game and its renderer in C++20 with OpenGL 3.3 Core, GLFW, GLAD and GLM.

- Native 64 × 64 block textures and cached meshes built from exposed faces.
- Chunk/region storage with signed global queries and tracked neighboring-mesh updates.
- Free-flight camera, bounded ray selection, block breaking and Grass/Dirt placement.
- Player-body bounds, feet/eye conversion and bounded CPU collision queries.
- Nine independent CPU tests, CMake/Ninja builds and basic performance diagnostics.

The current default fixture has 27 occupied blocks. The collision queries are tested CPU APIs; the game still uses free flight and camera-point placement protection. The next checkpoint is 3.23: integrate the body with movement and placement safety. Procedural terrain, gravity, inventory and persistence remain planned. No controlled comparison with Minecraft has been made.

## Build and run on Windows

Follow [Getting Started](https://github.com/Vallemoss/voxel-lab/wiki/Getting-Started) for the MSYS2 UCRT64 dependency setup. From PowerShell in the project root, with those tools installed:

```powershell
cmake -S . -B build/debug -G Ninja "-DCMAKE_BUILD_TYPE=Debug" "-DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe" "-DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe" "-DCMAKE_MAKE_PROGRAM=C:/msys64/ucrt64/bin/ninja.exe" "-DCMAKE_PREFIX_PATH=C:/msys64/ucrt64" -DBUILD_TESTING=ON -DVOXEL_BUILD_GAME=ON -DVOXEL_ENABLE_MESH_EDIT_DEMO=OFF
cmake --build build/debug --parallel 2
ctest --test-dir build/debug --output-on-failure --no-tests=error
.\build\debug\voxel.exe
```

Run each command after the previous one succeeds. Start the executable from the project root so its relative asset paths resolve. [Release, data-only and development-demo commands](https://github.com/Vallemoss/voxel-lab/wiki/Getting-Started) are documented in the wiki.

## Controls

Click left to capture the cursor without editing. With capture active: WASD moves, Space/Shift moves up/down, the mouse looks, left click breaks and right click places. Use 1/2 for Grass/Dirt, Escape to release, R to reset only the camera and F9 for selection/framebuffer diagnostics. Holding an edit button does not repeat the action.

## Documentation

| Topic | Wiki pages |
| --- | --- |
| Start and test | [Home](https://github.com/Vallemoss/voxel-lab/wiki/Home) · [Getting Started](https://github.com/Vallemoss/voxel-lab/wiki/Getting-Started) · [Testing](https://github.com/Vallemoss/voxel-lab/wiki/Testing) |
| Design and code | [Architecture](https://github.com/Vallemoss/voxel-lab/wiki/Architecture) · [World and Regions](https://github.com/Vallemoss/voxel-lab/wiki/World-and-Regions) · [Rendering](https://github.com/Vallemoss/voxel-lab/wiki/Rendering) |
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
- Third-party components retain their own licenses. I list their notices in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

The full LICENSE defines the permissions and restrictions. My canonical repository is [Vallemoss/voxel-lab](https://github.com/Vallemoss/voxel-lab).
