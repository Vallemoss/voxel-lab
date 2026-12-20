# VOXEL LAB

A study project focused on learning C++, Computer Graphics, and Game Engines, centered on a game featuring procedural world generation with voxels!

## PROJECT STATUS

The prototype stores a finite 5 × 3 × 5 block grid independently of rendering: 75 cells, 27 occupied blocks and 48 Air cells. The scene is a 5 × 5 Grass platform with Dirt and Grass stacked above its center. The renderer reuses one cube mesh and three shared native 64 × 64 textures.

The build is now described in CMakeLists.txt. CMake generates Ninja rules for the game, shared world-data code, vendored GLAD/stb_image and independent data tests. I validated Debug and Release builds, CTest execution, incremental rebuilding, header dependencies, controlled test failure and the data-only configuration. IntelliSense uses the generated compile_commands.json.

World contains bounds-checked cell access, initialization and counting using only the C++ standard library. Camera and Input retain time-based free-flight controls, mouse capture and focus handling. The camera starts/resets at (6,5,8); Space ascends and either Shift descends. There is no player collision or gravity yet.

The renderer still draws complete cubes, including internal faces. My next milestones are region/chunk representation and exposed-surface mesh generation, using the finite scene and data tests as a correctness baseline. Performance comparisons remain future work.

Startup diagnostics report GLFW/OpenGL, grid dimensions and counts, textures and controls. Normal closure returns 0; initialization, shader, uniform and texture failures report diagnostics in English and return 1.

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
| CMakeLists.txt | Build targets, dependency discovery, language standards, options and CTest registration. |
| main.cpp | Window/context setup, frame timing, orchestration and shutdown order. |
| Camera | Pose, direction, normalized movement and rotation math; depends on GLM. |
| Input | Keyboard/mouse controls, capture, focus and activity state; applies changes to the camera. |
| Renderer | Shaders, textures, shared geometry, transforms, world drawing and GPU resource cleanup. |
| World | Finite cell storage, coordinate bounds, block access, scene initialization and counts; standard-library only. |
| tests/world_tests.cpp | Independent executable for world-data checks. |

Only runtime assets are included in this public tree. I keep editable art masters locally under art/textures/blocks/, which is ignored by Git and backed up separately. They are not required to build or run the program.

Headers declare interfaces and shared types. Each implementation is compiled separately and linked once. Personal checkpoint guides and reference solutions remain outside this repository.

## BUILD, TEST AND RUN

Close the corresponding game executable before rebuilding. Run these commands one at a time from PowerShell in the project root and check `$LASTEXITCODE` after each process; continue when it is 0.

### Debug

Configure the Ninja build with the UCRT64 compilers and installed package prefix:

```powershell
cmake -S . -B build/debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DCMAKE_PREFIX_PATH=C:/msys64/ucrt64 -DBUILD_TESTING=ON -DVOXEL_BUILD_GAME=ON
```

Build and run the registered data test:

```powershell
cmake --build build/debug --parallel 2
ctest --test-dir build/debug --output-on-failure --no-tests=error
```

Expected: world_data passes, one test is executed and CTest returns 0. Launch the game from the project root:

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

Release uses the toolchain's optimized configuration. The world_tests target adds -UNDEBUG after the configuration flags to keep assert active, including in Release. The scene and control rules remain the same; build configuration alone is not a performance benchmark.

### Incremental builds and target options

After editing source, build again and run the tests. Ninja rebuilds the affected translation units and dependent targets; an unchanged build reports no work to do. Include dependencies track header changes. Register a new .cpp in the appropriate CMake target when adding source files.

World.cpp belongs to voxel_world and is compiled once per configuration for use by both executables. GLAD is compiled as C11; stb_image is implemented in one C++ translation unit. Imported glfw/glm targets provide their usage requirements, including GLFW_DLL from the installed glfw target. The game defines GLFW_INCLUDE_NONE.

| Option | Default used here | Purpose |
| --- | --- | --- |
| CMAKE_BUILD_TYPE | Debug or Release in separate directories | Select configuration-specific compiler options. |
| BUILD_TESTING | ON | Build world_tests and register world_data with CTest. |
| VOXEL_BUILD_GAME | ON | Build the OpenGL application and its dependencies. Set OFF for data-only work. |

Build caches belong to their build directories. Use a new directory under build/ when selecting a different compiler or generator. The UCRT64 PATH entry supplies the GLFW DLL and compiler runtime libraries for this setup. PNG edits take effect after restarting the application.

## WORLD DATA TESTS

CTest runs world_tests from the selected build directory. Add -V to see its output on success:

```powershell
ctest --test-dir build/debug -V --no-tests=error
```

For the default grid, the executable prints:

```text
World tests passed; cells: 75; blocks: 27
```

The tests check distinct addresses on all axes, invalid-write rejection without storage changes, outside queries as Air, replacement/removal, counts and repeatable initialization. They do not open a window. CTest treats nonzero process status as failure; --no-tests=error also rejects an empty test run. Build before testing after source changes.

For a configuration that needs only world data and tests:

```powershell
cmake -S . -B build/data-only -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DVOXEL_BUILD_GAME=OFF -DBUILD_TESTING=ON
cmake --build build/data-only --parallel 2
ctest --test-dir build/data-only --output-on-failure --no-tests=error
```

This mode skips graphics-package discovery and game targets. It produces world_tests.exe and the world library, with no voxel.exe or graphics dependencies.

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

I completed the CMake acceptance checks below, restoring temporary edits before the final builds. The finite scene remains 75 cells and 27 occupied blocks.

| Test | Expected result |
| --- | --- |
| Configure Debug with Ninja and the UCRT64 compilers. | GNU toolchain detected, installed dependencies found, configuration/generation complete and exit 0. |
| Build Debug. | voxel, world_tests and local libraries built without warnings or errors. |
| Run CTest in Debug. | One world_data test passes; exit 0. |
| Run build/debug/voxel.exe from the root. | Existing 27-block scene, native materials, controls, focus handling and normal shutdown are preserved. |
| Build again without edits. | No compilation work is necessary. |
| Temporarily add and then remove a comment in World.hpp. | Dependent units rebuild; unrelated units retain their objects; restored tests pass. |
| Configure/build/test Release and launch it. | Separate optimized build, passing data tests and the same scene/control rules. |
| Temporarily return 7 at the start of the test main, rebuild world_tests and run CTest. | Failure is detected. After restoring and rebuilding, the test passes again. |
| Configure/build/test with VOXEL_BUILD_GAME=OFF. | World library and data test only; test passes without game/graphics sources or a game executable. |
| Use the generated compilation database for IntelliSense. | C/C++ suggestions work with the build's include paths and definitions. |
| Check ignore rules and Git status. | CMakeLists.txt is source; build caches, objects, libraries, executables, local editor settings and art remain ignored. |

Check `$LASTEXITCODE` immediately after each command. I retain the earlier grid-access, material, camera, projection and cleanup checks as regressions. No performance comparison is claimed for this build-system milestone.

### Implementation notes

The build graph separates voxel_world, voxel_glad, voxel_stb, voxel and world_tests. Public include directories and imported package usage requirements reach consumers through target dependencies. The two executables have distinct mains; the data test does not link the game's graphics libraries. CTest registers the test target and resolves its executable path.

World remains a fixed std::array of Air, Grass and Dirt cells with checked coordinate access. Renderer reads const World&, skips Air and translates shared cube geometry. View/projection are frame-wide, model is per block, and complete internal cube faces are still submitted. These rendering/data rules were not changed by the build automation.

The application keeps input state alive until its window association is detached, releases GPU resources with the context current and then destroys the window. Debug/Release are build configurations; runtime resource paths and ownership remain explicit in the program.

## TEXTURE ASSETS AND DECODER

The grass-and-dirt material uses three approved PNG tiles authored natively at 64 × 64: grass_top.png, grass_side.png and dirt.png under assets/textures/blocks/. The four sides share grass_side.png, the top uses grass_top.png and the bottom uses dirt.png.

Using Aseprite 1.3.18.7 with layered masters and 1:1 PNG export. The current tiles were composed directly on the 64 × 64 grid using Lua-assisted bases and editable detail layers. The earlier concept was explored with ImageGen; these replacement tiles were produced locally in Aseprite without resampling the earlier images.

Editable .aseprite masters and earlier .xcf/review files remain in my local art/textures/blocks/ folder. The entire art/ directory is ignored and is not part of the public source tree. I maintain a separate private backup because ignored files are not protected by normal Git commits. A clean checkout needs only the exported PNGs to run.

Texture review includes native size, integer nearest-neighbor enlargement, repeated tiles and the material on the cube. Image dimensions alone do not establish the scale or quality of its drawn details. Production PNGs keep their native dimensions; enlargement is used only for review.

The decoder header, license and pinned source record remain under external/stb/. Its integration source enables STB_IMAGE_IMPLEMENTATION in exactly one translation unit and STBI_ONLY_PNG for this build. Preserve upstream notices.

## NEXT RENDERING MILESTONE

Define region/chunk representation, coordinate conversion and boundary access. After validating that data layer, I will build an exposed-surface mesh for opaque full cubes and compare its face counts and rendering with the current finite-grid baseline.

Partial shapes will require their own coverage rules. Texture arrays, batching and further optimization will be evaluated on representative meshes with measurements.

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
- How to test changes, investigate errors and record progress with Git.

