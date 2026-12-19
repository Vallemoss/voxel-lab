# VOXEL LAB

A learning project in C++ and computer graphics, with the long-term goal of building an original voxel exploration and construction game with procedural terrain.

## PROJECT STATUS

Checkpoint 3.5 adds an orange triangle over a dark blue background, using vertex and fragment shaders, a VAO and a VBO. The viewport follows the framebuffer dimensions when the picture is redrawn.

**Checkpoint 3.5 validated.** The developer completed the acceptance tests for the triangle, shader diagnostics, null-source guard, viewport resizing and normal shutdown.

Startup messages report the GLFW and OpenGL context versions. Normal window closure returns exit code 0. Initialization, missing shader source, shader compilation and program linking failures produce English diagnostics and return exit code 1.

## TECHNICAL DIRECTION

- Write the game and its renderer in C++20.
- Start with OpenGL 3.3 Core features.
- Use GLFW for windows, context creation and input.
- Use GLAD 2 to load OpenGL functions.
- Keep world data independent of rendering details.
- Learn through small, working milestones with explicit tests and Git history.

Our long-term performance goal is lower resource consumption in scenarios comparable to Minecraft Java Edition with optimization mods. Performance comparisons have not been made yet. Future measurements will document hardware, settings, scene complexity and simulation differences.

## VISUAL COMMITMENTS

| Area | Planned direction |
| --- | --- |
| Block surfaces | Pixel art at 64 × 64 texels per full block face, with independent face assignments and shared textures where appropriate. |
| World objects and items | Volumetric models built from block-shaped parts, including flowers, stairs, rails, tools and item previews. |
| Characters and skins | Detailed silhouettes and raised skin layers with thickness, including features such as hair, cuffs and boots. |
| Animation | Expressive poses, weight shifts, anticipation, follow-through and smooth transitions. |
| Lighting | A rich, shader-enhanced voxel landscape, developed through separate lighting, shadow, atmosphere and water milestones. |

Actions & Stuff and Fresh Animations are movement references. 3D Skin Layers is a reference for skin volume. The project will develop original models, textures, rigs and animations.

## ROAD MAP

Checked items have been implemented and tested. Unchecked items describe planned work. The order may change as the project develops.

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
- [ ] Draw an indexed square using two triangles.
- [x] Adjust the rendering viewport when the framebuffer is resized.
- [ ] Display the first 64 × 64 pixel-art texture.
- [ ] Draw a cube with independent materials on its faces.
- [ ] Add a controllable 3D camera.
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

The current development environment uses the following tools.

- Windows.
- GCC 16.2.0 from MSYS2 UCRT64, available on PATH.
- C++20 for project code and C11 for the generated GLAD source.
- GLFW 3.5.1.
- GLAD 2.0.8, generated for OpenGL 3.3 Core with no extensions.

The OpenGL context version reported at runtime may be newer than 3.3.

## SETTING UP GLFW ON WINDOWS

Install GLFW from the MSYS2 UCRT64 terminal.

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-glfw
```

Make sure the compiler and GLFW use the same UCRT64 environment. With the default MSYS2 installation, add `C:\msys64\ucrt64\bin` to your user PATH and reopen the terminal.

## GLAD DEPENDENCY

The generated GLAD source and headers are included under `external/glad`.

```text
external/glad/
  include/
    glad/gl.h
    KHR/khrplatform.h
  src/gl.c
```

The files were produced with the [GLAD 2 generator](https://gen.glad.sh/) using these settings.

- Generator set to C/C++.
- API set to gl 3.3 with the Core profile.
- No extensions.
- All optional switches disabled, including loader and header only.

GLFW supplies the function-address lookup used by GLAD. Preserve the notices included in the generated source and headers.

## COMPILE AND RUN

Open PowerShell in the project root. Run the commands one at a time, checking that each build step succeeds before continuing.

Compile the GLAD dependency as C.

```powershell
gcc -std=c11 -Iexternal/glad/include -c external/glad/src/gl.c -o gl.o
```

Compile the application as C++.

```powershell
g++ -std=c++20 -Wall -Wextra -Wpedantic -DGLFW_DLL -DGLFW_INCLUDE_NONE -Iexternal/glad/include -c main.cpp -o main.o
```

Link both object files with GLFW.

```powershell
g++ main.o gl.o -o voxel.exe -lglfw3
```

Run the program.

```powershell
.\voxel.exe
```

If only `main.cpp` changed, reuse `gl.o` and repeat the application compilation, linking and execution commands. Recompile GLAD when its inputs or compilation settings change.

The GLFW DLL and the compiler runtime libraries must be available at execution time. The PATH entry described above supplies them for the current development setup.

## CURRENT MILESTONE CHECKS

Close the running application before rebuilding. Restore all deliberate test changes before committing the working milestone.

| Test | Expected result |
| --- | --- |
| Rebuild main.o, link with gl.o and GLFW, and launch without moving the mouse. | A filled orange triangle appears over the dark blue background. |
| Change the top vertex x from 0.0 to 0.25, rebuild and run. | Only the top corner moves right. Restore 0.0. |
| Change only the fragment shader color to opaque green, rebuild and run. | The triangle turns green while the background stays blue. Restore the original orange. |
| Change the draw count from 3 to 2, rebuild and run. | No complete triangle appears. Restore 3. |
| Misspell gl_Position inside the GLSL string, rebuild and run. | The C++ build succeeds. Runtime output reports a shader compilation error and the application returns 1. Restore the correct spelling. |
| Temporarily pass nullptr as the fragment source to createShaderProgram, rebuild and run. | The guard reports Shader source is null and the application returns 1 without forwarding the null source to the driver. Restore fragmentSource. |
| Resize horizontally and vertically, then minimize and restore. | The triangle stays centered and redraws. Its pixel proportions may stretch with the window aspect ratio in this lesson. |
| Restore all original values, rebuild, launch and close with X. | The application returns 0. |

Immediately after each run ends, inspect the process exit code.

```powershell
$LASTEXITCODE
```

The developer has completed these checks for checkpoint 3.5. Keep them as regression checks when changing the renderer. The indexed square is the next milestone.

### Debugging notes

Each shader source must point to valid GLSL text. The original fragment-source argument was nullptr, which was forwarded to glShaderSource. The fragment source is now supplied explicitly and compileShader checks for a null source before calling the driver.

The vertex input name position and fragment output name FragColor are valid. These names do not need to match a tutorial's naming choices.

The VAO, VBO and linked program are explicitly released before destroying the OpenGL context.

## LEARNING SO FAR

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
- How to draw the first triangle and release its GPU resources.
- How to test changes, investigate errors and record progress with Git.

