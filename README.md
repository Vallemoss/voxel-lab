# VOXEL LAB

A study project focused on learning C++, Computer Graphics, and Game Engines, centered on a game featuring procedural world generation with voxels!

## PROJECT STATUS

Implemented a free-flight camera with keyboard movement, mouse look and elapsed-time updates. WASD moves relative to the view, E/Q moves along the world's vertical axis, and R restores the initial camera pose. Clicking captures the mouse; Escape releases it and pauses movement. Focus loss also releases the cursor, and returning to the window requires a fresh click.

Validated continuous movement, mouse orientation, normalized diagonals, opposite inputs, pitch limits, reset behavior, capture and release, focus changes, minimization, resizing and normal shutdown. Movement speed is expressed in world units per second. I cap each camera update at 0.1 seconds to limit jumps after interruptions; excess time is discarded rather than recovered.

The renderer uses explicit model, view and perspective projection transforms through GLM 1.0.3. The view is rebuilt from the camera position and forward direction each active frame. The cube retains 24 face-specific vertices, 36 indices and three 64 × 64 textures: grass on top, shared grass-and-dirt sides and dirt on the bottom.

This camera is a development tool without collision or gravity. My next milestone is separating camera, input and rendering responsibilities into manageable source and header files.

Startup messages report GLFW, the OpenGL context, the loaded texture paths and dimensions, and the camera controls. Normal closure returns 0. Initialization, shader, transform-uniform and texture-input guards report failures in English and return 1.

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
- [x] Draw a cube with independent materials on its faces.
- [x] Enable depth testing and clear the depth buffer each frame.
- [x] Add explicit model, view and perspective projection transforms.
- [x] Add a controllable 3D camera.
- [x] Base camera movement on elapsed time and normalize combined movement.
- [x] Handle mouse capture, release, focus changes and camera reset.
- [ ] Separate camera, input and rendering responsibilities into source and header files.
- [ ] Automate the build with CMake.

### Voxel world and interaction

- [ ] Define block types and block states separately from their meshes.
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

## COMPILE AND RUN

Run these commands from PowerShell in the project root, checking that each step succeeds before continuing.

Compile the GLAD dependency as C.

```powershell
gcc -std=c11 -Iexternal/glad/include -c external/glad/src/gl.c -o gl.o
```

Compile the PNG decoder as C++. This implementation is compiled exactly once.

```powershell
g++ -std=c++20 -Wall -Wextra -Wpedantic -Iexternal/stb -c external/stb/stb_image.cpp -o stb_image.o
```

Compile the application as C++.

```powershell
g++ -std=c++20 -Wall -Wextra -Wpedantic -DGLFW_DLL -DGLFW_INCLUDE_NONE -Iexternal/glad/include -Iexternal/stb -c main.cpp -o main.o
```

Link all three object files with GLFW.

```powershell
g++ main.o gl.o stb_image.o -o voxel.exe -lglfw3
```

Run the program.

```powershell
.\voxel.exe
```

If only `main.cpp` changed, reuse `gl.o` and `stb_image.o` and repeat application compilation, linking and execution. Rebuild a dependency object when its source, headers or build settings change. When only a PNG changes, restart the application; the image is loaded at startup. Run from the project root so relative asset paths resolve correctly.

The GLFW DLL and the compiler runtime libraries must be available at execution time. The PATH entry described above supplies them for the current development setup.

## CAMERA CONTROLS

The camera starts with a free cursor. Click inside the active window to begin controlling it. After switching back from another application, click again to capture the mouse.

| Input | Action |
| --- | --- |
| Left click | Capture the mouse. |
| Captured mouse movement | Change yaw and pitch. |
| W / S | Move forward / backward along the viewing direction, including its vertical component. |
| A / D | Move left / right relative to the camera. |
| E / Q | Move up / down along the world's Y axis. |
| Escape | Release the cursor and stop movement control. |
| R | Restore the initial position and orientation, including while the cursor is free. |
| Window close button | Exit normally. |

## CURRENT MILESTONE CHECKS

Close the application before rebuilding and restore deliberate test changes before committing. These checks were completed for the free-flight camera:

| Test | Expected result |
| --- | --- |
| Build and launch without clicking. | The textured perspective cube appears in the initial camera pose; the cursor is free and the console lists the controls. |
| Press WASD before capturing the mouse. | The camera does not move. |
| Click and move the mouse horizontally and vertically. | The view follows the motion without an initial jump. |
| Hold W, S, A and D separately. | Movement is continuous in the corresponding direction. |
| Use E and Q. | Movement follows the world's vertical axis. |
| Hold W+S or E+Q. | Opposite movement directions cancel. |
| Compare one direction with W+D. | The diagonal has the same speed magnitude. |
| Look far upward and downward. | Pitch stays within its limits, with no upside-down flip or invalid lateral direction. |
| Press Escape during movement. | The cursor becomes visible, movement stops, and free cursor motion does not rotate the view. |
| Keep the left button held while releasing capture with Escape. | Capture stays released until the button is released and clicked again. |
| Switch away with Alt+Tab, wait and return. | The camera pauses while inactive and returns with a free cursor and no large jump; a fresh click is needed. |
| Minimize, wait and restore. | Time spent inactive does not become a large movement step. |
| Move away, rotate and press R. | The initial camera pose returns; holding R does not repeatedly reset it. |
| Move through the cube. | The free-flight camera passes through it; collision and gravity are not implemented. |
| Temporarily compare VSync enabled and disabled over similar movement durations. | Speed is approximately equivalent at typical update rates, although presentation cadence may change. Restore glfwSwapInterval(1). |
| Resize between wide and tall windows. | Perspective proportions remain correct across the framebuffer. |
| Restore all temporary changes, rebuild and close normally. | The program exits with code 0. |

Inspect `$LASTEXITCODE` immediately after the process ends. Manual timing comparisons are approximate, not precise distance or performance measurements. I retain the earlier projection, material, depth-order, shader, uniform and texture-loading checks as regression checks.

### Implementation notes

CameraState groups the pose, movement settings and input state. Update functions take references to this state. The GLFW window stores its address for the focus callback without taking ownership; the state remains alive until callbacks are detached and the window is destroyed.

Keyboard displacement is a normalized, nonzero movement direction multiplied by speed and elapsed seconds. Mouse look uses the accumulated cursor displacement and sensitivity without multiplying by elapsed time again. The first mouse sample establishes a reference, and pitch is limited to avoid alignment with the world-up vector. Raw mouse motion is enabled when supported.

The active loop processes events with glfwPollEvents and updates the camera continuously. Without focus, while minimized or with a zero-area framebuffer, the prototype pauses and uses glfwWaitEventsTimeout. Timing and mouse sampling are reset on reactivation. A latched focus-loss event also handles losing and regaining focus between frame updates. Click and reset actions use input transitions rather than repeating while held.

Each camera step is capped at 0.1 seconds. This avoids large steps after interruptions but deliberately slows motion if updates consistently take longer than that limit. It is not a fixed-step simulation. VSync requests presentation pacing; it does not replace elapsed-time movement.

The vertex shader applies projection * view * model to each local position. The view uses the current position and position + forward as its target. GLM supplies column-major matrix data through glm::value_ptr for glUniformMatrix4fv with GL_FALSE. The full framebuffer viewport and floating-point aspect ratio preserve projection proportions.

The cube retains its face-specific vertices, indexed material groups and depth testing. Color and depth are cleared each frame. Decoded CPU pixels are freed after upload; buffers, textures and the shader program are released before the OpenGL context is destroyed. Cursor capture and the window's camera association are cleared during normal shutdown.

## TEXTURE ASSETS AND DECODER

The approved grass-and-dirt material uses three original 64 × 64 PNG tiles: grass_top.png, grass_side.png and dirt.png under assets/textures/blocks/. Editable XCFs and review images are under art/textures/blocks/. The concept was created with ImageGen and the final tiles were produced in GIMP. The four side faces now share grass_side.png, the top uses grass_top.png and the bottom uses dirt.png.

The decoder header, license and pinned source record are under external/stb/. Its integration source enables STB_IMAGE_IMPLEMENTATION in exactly one translation unit and STBI_ONLY_PNG for this build. Preserve the upstream notices.

## NEXT RENDERING MILESTONE

Separate camera, input and rendering responsibilities into manageable source and header files while preserving the current behavior and acceptance checks. After that, I will introduce a small grid of blocks with explicit world data before expanding to chunks and mesh generation.

Texture arrays will be evaluated for uniform block tiles when I have a representative world mesh. Terrain batching and atlas-versus-array measurements remain future work.

## WHAT I'VE LEARNED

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
- How a struct groups camera pose, configuration and input state.
- How references, const references and non-owning user pointers affect state access and lifetime.
- How yaw, pitch and vector products define camera orientation and lateral movement.
- Why keyboard movement uses elapsed time while mouse displacement does not need another time multiplier.
- Why combined movement must be normalized and zero input handled separately.
- How input transitions differ from held keys and operating-system key repeat.
- How capture, initial mouse samples and focus handling prevent unexpected camera changes.
- How a continuous event loop differs from waiting for events in an idle scene.
- Why a capped camera interval and VSync are separate from fixed-step simulation.
- How to test changes, investigate errors and record progress with Git.

