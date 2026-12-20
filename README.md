# VOXEL LAB

A study project focused on learning C++, Computer Graphics, and Game Engines, centered on a game featuring procedural world generation with voxels!

## PROJECT STATUS

The prototype now stores a finite 5 × 3 × 5 block grid independently of rendering. Its 75 cells contain 27 blocks: a 5 × 5 Grass platform and a two-block center pillar with Dirt below Grass. The remaining 48 cells are Air.

World contains cell types, bounds-checked access, test-scene initialization and occupied-cell counting using the C++ standard library. Renderer reads the world and reuses one cube mesh and three shared native 64 × 64 textures. Camera and Input retain free-flight controls, mouse capture and focus handling; main.cpp coordinates startup, frame timing and shutdown.

Completed the world-data and visual acceptance checks, including a grid with unequal dimensions, cell removal, material changes, empty and single-block scenes, camera controls, resizing and normal shutdown. The data-test executable runs without a window or graphics libraries.

The camera starts and resets at (6, 5, 8), looking toward the origin. Space ascends and either Shift descends. Movement is normalized and time-based, with the existing 0.1-second camera-step cap. This remains a development fly camera without collision or gravity.

The renderer still submits complete cubes, including internal faces. Chunk storage, surface-mesh generation and performance comparisons remain future work. My next milestone is CMake automation for the application and its independent world-data tests.

Startup diagnostics report GLFW/OpenGL, grid dimensions, cell/block counts, textures and controls. Normal closure returns 0; initialization, shader, uniform and texture failures report diagnostics in English and return 1.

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
- [ ] Automate the build with CMake.

### Voxel world and interaction

- [x] Define basic block types independently of their meshes.
- [x] Store and draw a small finite block grid with shared geometry and textures.
- [x] Test world access, bounds, initialization and occupied-cell counts independently of graphics.
- [ ] Add block-specific states independently of their meshes.
- [ ] Store a small world in chunks.
- [ ] Build chunk meshes that omit fully hidden faces between opaque cubes.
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
- GLFW 3.5.1.
- GLAD 2.0.8, generated for OpenGL 3.3 Core with no extensions.
- GLM 1.0.3, installed through MSYS2 UCRT64 and used through its headers.
- stb_image v2.34, pinned to commit 1da9ade1e66195252114f5da497f244704a6c58d and compiled with PNG support only.

The OpenGL context version reported at runtime may be newer than 3.3.

## SETTING UP GLFW AND GLM ON WINDOWS

Install GLFW and GLM from the MSYS2 UCRT64 terminal.

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-glfw mingw-w64-ucrt-x86_64-glm
```

Use the UCRT64 packages for the compiler, GLFW and GLM. With the default MSYS2 installation, add `C:\msys64\ucrt64\bin` to your user PATH and reopen the terminal.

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
  main.cpp
  src/
    Camera.hpp
    Camera.cpp
    Input.hpp
    Input.cpp
    Renderer.hpp
    Renderer.cpp
    World.hpp
    World.cpp
  tests/
    world_tests.cpp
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
| main.cpp | Window/context setup, frame timing, orchestration and shutdown order. |
| Camera | Pose, direction, normalized movement and rotation math; depends on GLM. |
| Input | Keyboard/mouse controls, capture, focus and activity state; applies changes to the camera. |
| Renderer | Shaders, textures, shared geometry, transforms, world drawing and GPU resource cleanup. |
| World | Finite cell storage, coordinate bounds, block access, scene initialization and counts; standard-library only. |
| tests/world_tests.cpp | Independent executable for world-data checks. |

Only runtime assets are included in this public tree. I keep editable art masters locally under art/textures/blocks/, which is ignored by Git and backed up separately. They are not required to build or run the program.

Headers declare interfaces and shared types. Each implementation is compiled separately and linked once. Personal checkpoint guides and reference solutions remain outside this repository.

## COMPILE AND RUN

Close the application before rebuilding. Run these commands one at a time from PowerShell in the project root. Check `$LASTEXITCODE` after each compile/link command; continue when it is 0.

Compile the dependencies. GLAD is C11; the PNG decoder implementation is C++ and is compiled exactly once.

```powershell
gcc -std=c11 -Iexternal/glad/include -c external/glad/src/gl.c -o gl.o
g++ -std=c++20 -Wall -Wextra -Wpedantic -Iexternal/stb -c external/stb/stb_image.cpp -o stb_image.o
```

Compile the five application translation units.

```powershell
g++ -std=c++20 -Wall -Wextra -Wpedantic -c src/World.cpp -o world.o
g++ -std=c++20 -Wall -Wextra -Wpedantic -c src/Camera.cpp -o camera.o
g++ -std=c++20 -Wall -Wextra -Wpedantic -DGLFW_DLL -DGLFW_INCLUDE_NONE -c src/Input.cpp -o input.o
g++ -std=c++20 -Wall -Wextra -Wpedantic -Iexternal/glad/include -Iexternal/stb -c src/Renderer.cpp -o renderer.o
g++ -std=c++20 -Wall -Wextra -Wpedantic -DGLFW_DLL -DGLFW_INCLUDE_NONE -Iexternal/glad/include -c main.cpp -o main.o
```

Link all seven objects with GLFW, then run.

```powershell
g++ main.o camera.o input.o renderer.o world.o gl.o stb_image.o -o voxel.exe -lglfw3
.\voxel.exe
```

After editing a .cpp, recompile its object and link again. After editing a header, recompile all application units that depend on it directly or indirectly; rebuilding all five application units is a simple option at this scale. Rebuild the data tests when World.hpp or World.cpp changes. Reuse dependency objects while their source, headers and build options remain unchanged. GLM requires no separate object or -lglm.

Run from the project root for relative texture paths. PNG changes take effect after restarting the application. The UCRT64 PATH entry supplies the GLFW DLL and compiler runtime libraries for this development setup.

## WORLD DATA TESTS

Build and run the separate test executable from the project root. These commands need only the standard C++ library; do not link this test main into voxel.exe.

```powershell
g++ -std=c++20 -Wall -Wextra -Wpedantic tests/world_tests.cpp src/World.cpp -o world-tests.exe
.\world-tests.exe
```

Expected output for the restored default dimensions:

```text
World tests passed; cells: 75; blocks: 27
```

Both compilation and execution should return 0. The tests use assert and are compiled without NDEBUG. They check distinct cell addresses on all axes, invalid-write rejection without array changes, outside queries as Air, replacement/removal, counts and repeatable initialization. The executable is ignored; its source is tracked under tests/.

## USEFUL SETTINGS

These settings are edited in source and take effect after recompilation and linking. Values below describe the current defaults, not runtime controls.

| Setting | Location | Default | Useful change and effect |
| --- | --- | --- | --- |
| moveSpeed | src/Camera.hpp, CameraState | 3.0f world units/second | 6.0f doubles flight speed. Use a positive value. |
| mouseSensitivity | src/Input.hpp, InputState | 0.10f degrees/cursor unit | 0.05f halves mouse-look sensitivity. |
| verticalFovDegrees | src/Renderer.hpp, RendererState | 45.0f degrees | 60.0f gives a wider vertical field of view. Keep it strictly between 0 and 180 degrees. |
| nearPlane / farPlane | src/Renderer.hpp, RendererState | 0.1f / 100.0f world units | Increase farPlane to see farther. Keep 0 < nearPlane < farPlane; very small near values reduce depth precision. |
| Startup/reset position | src/Camera.cpp, resetCameraPose | (6.0f, 5.0f, 8.0f) | Startup and R call this function. Keep CameraState::position in Camera.hpp aligned when editing; reset aims at the origin, so choose a nonzero position. |
| Window dimensions | main.cpp, glfwCreateWindow arguments | 960 × 540 | Try 1280 × 720. These are initial window dimensions; framebuffer size is queried every frame. |
| VSync request | main.cpp, glfwSwapInterval argument | 1 | 0 disables requested synchronization for a timing experiment; the driver may override it. Movement remains time-based. |
| Background color | src/Renderer.cpp, glClearColor arguments | (0.10f, 0.20f, 0.35f, 1.0f) | Edit RGB components between 0 and 1 to change the background. Keep alpha 1 for an opaque clear color. |
| Face texture paths | src/Renderer.cpp, texturePaths | grass_side.png, grass_top.png, dirt.png | Assign other 64 × 64 PNGs to sides, top and bottom in that order. |
| Test-grid dimensions | src/World.hpp, WorldWidth / WorldHeight / WorldDepth | 5 / 3 / 5 cells | Each dimension is at least 3 for this exercise. A 3 / 4 / 4 grid has 48 cells and 14 blocks. Rebuild dependent units and data tests. |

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

I completed these checks for the finite block grid. Restore temporary changes before the final build and commit.

| Test | Expected result |
| --- | --- |
| Build and run world-tests.exe. | No window; success message with 75 cells and 27 blocks; exit 0. |
| Compile the five application units and link all seven objects. | No compiler warnings or unresolved references. |
| Launch without clicking. | A 5 × 5 platform and two-block center pillar; free cursor; grid diagnostic reports 75 cells and 27 blocks. |
| Inspect the pillar and platform. | Grass platform, Dirt at center y=1 and Grass at center y=2. |
| Fly around and below the scene. | Adjacent cubes meet, textures retain their orientation, and bottom materials remain correct. |
| Temporarily set cell (4,0,4) to Air after initialization. | Corner hole; count becomes 26. |
| Temporarily change center cell (2,1,2) from Dirt to Grass. | Material changes; count remains 27. |
| Temporarily clear all cells to Air. | Count 0 and the blue background; application remains responsive. |
| Temporarily clear the world and place one Grass at (2,0,2). | One central cube; count 1. |
| Temporarily use dimensions 3 × 4 × 4 and rebuild the application/tests. | A 3 × 4 platform and pillar; 48 cells, 14 blocks and passing data tests. Restore 5 × 3 × 5. |
| Use mouse/WASD, Space/Shift, Escape and R. | Existing controls work; R returns to (6,5,8) looking toward the origin. |
| Switch focus, minimize/restore and resize wide/tall. | No accumulated movement jump, free cursor on return and correct proportions. |
| Restore changes, rebuild and close normally. | Default scene of 27 blocks and exit 0. |
| Inspect git status --short. | World sources and test source are tracked when added; objects, executables and local art remain ignored. |

Inspect `$LASTEXITCODE` immediately after each process ends. Retain the earlier control, projection, shader, texture and failure-cleanup checks as regressions. Timing benchmarks have not been performed for this milestone.

### Implementation notes

World stores BlockType values in a fixed std::array. The prototype types are Air, Grass and Dirt; their numbers are not a save-file format. Coordinates are checked before converting to a linear index. X varies first, then Z and then Y: index = x + WorldWidth × (z + WorldDepth × y). Queries outside the finite grid return Air; invalid writes return false without modifying storage.

The renderer receives const World&, skips Air and translates the shared unit cube to each occupied cell. For the default grid, X/Z cell coordinates 0..4 become cube-center positions -2..2. View/projection are uploaded once per frame; model is uploaded per block. Grass uses the three existing material groups, and Dirt uses one material for all faces. Complete cube faces are still submitted, including surfaces hidden by neighbors.

World depends only on the standard library. Camera/Input continue to own their respective pose/control state, and the window holds a non-owning InputState pointer. main keeps states alive, detaches input and releases GPU resources before destroying the context. World does not own or copy those graphics resources.

## TEXTURE ASSETS AND DECODER

The grass-and-dirt material uses three approved PNG tiles authored natively at 64 × 64: grass_top.png, grass_side.png and dirt.png under assets/textures/blocks/. The four sides share grass_side.png, the top uses grass_top.png and the bottom uses dirt.png.

Using Aseprite 1.3.18.7 with layered masters and 1:1 PNG export. The current tiles were composed directly on the 64 × 64 grid using Lua-assisted bases and editable detail layers. The earlier concept was explored with ImageGen; these replacement tiles were produced locally in Aseprite without resampling the earlier images.

Editable .aseprite masters and earlier .xcf/review files remain in my local art/textures/blocks/ folder. The entire art/ directory is ignored and is not part of the public source tree. I maintain a separate private backup because ignored files are not protected by normal Git commits. A clean checkout needs only the exported PNGs to run.

Texture review includes native size, integer nearest-neighbor enlargement, repeated tiles and the material on the cube. Image dimensions alone do not establish the scale or quality of its drawn details. Production PNGs keep their native dimensions; enlargement is used only for review.

The decoder header, license and pinned source record remain under external/stb/. Its integration source enables STB_IMAGE_IMPLEMENTATION in exactly one translation unit and STBI_ONLY_PNG for this build. Preserve upstream notices.

## NEXT RENDERING MILESTONE

Automate the application build and independent world-data tests with CMake. There are now five application translation units and a separate test executable, making the build rules a useful next responsibility to encode.

After that, I will develop region/chunk storage and surface-mesh generation from block data. The finite full-cube scene provides a correctness baseline for face counts, borders and rendering comparisons. Texture arrays and batching will be evaluated with representative world meshes and measurements.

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
- How to test changes, investigate errors and record progress with Git.

