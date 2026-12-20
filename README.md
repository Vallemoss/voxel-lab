# VOXEL LAB

A study project focused on learning C++, Computer Graphics, and Game Engines, centered on a game featuring procedural world generation with voxels!

## PROJECT STATUS

Implemented a textured cube using 24 face-specific vertices and 36 indices. Each vertex contains a position and UV coordinates. The top uses grass_top.png, the four sides share grass_side.png and the bottom uses dirt.png. All three images are 64 × 64.

Validated face assignments and orientation, depth testing, draw-order independence, resizing, partial texture-loading failures and normal shutdown. A fixed orthographic pose reveals the top and two sides, while a centered square viewport preserves pixel proportions. My next rendering milestone is explicit model, view and projection transforms with a perspective camera.

Startup messages report GLFW, the OpenGL context and all three loaded image paths and dimensions. Normal closure returns 0. The existing initialization, shader and texture-input guards report failures in English and return 1.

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
- [ ] Add explicit model, view and perspective projection transforms.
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

- Windows 11.
- GCC 16.2.0 from MSYS2 UCRT64, available on PATH.
- C++20 for project code and C11 for the generated GLAD source.
- GLFW 3.5.1.
- GLAD 2.0.8, generated for OpenGL 3.3 Core with no extensions.
- stb_image v2.34, pinned to commit 1da9ade1e66195252114f5da497f244704a6c58d and compiled with PNG support only.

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

These files were generated with the [GLAD 2 generator](https://gen.glad.sh/) using these settings.

- Generator set to C/C++.
- API set to gl 3.3 with the Core profile.
- No extensions.
- All optional switches disabled, including loader and header only.

GLFW supplies the function-address lookup used by GLAD. Preserve the notices included in the generated source and headers.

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

## CURRENT MILESTONE CHECKS

Close the application before rebuilding and restore deliberate test changes before committing. I completed these checks for the textured cube:

| Test | Expected result |
| --- | --- |
| Build and launch without moving the mouse. | A complete cube appears with a grass top and two visible grass-and-dirt sides. The log reports three 64x64 images. |
| Resize wide and tall, then minimize and restore. | The cube stays centered, retains its proportions and redraws correctly. |
| Temporarily set both rotation angles to 0.0. | The front face appears square; the remaining faces are hidden or edge-on. Restore y=35.0 and x=25.0. |
| Temporarily set the y rotation to 215.0. | The back and opposite side become visible, with grass bands at the top. Restore 35.0. |
| Temporarily set the x rotation to -25.0. | The dirt-only bottom becomes visible instead of the top. Restore 25.0. |
| Temporarily bind blockTextures[2] for the top group. | Only the top changes from grass to dirt. Restore blockTextures[1]. |
| Draw the bottom material group before the other groups, keeping their offsets. | The opaque image remains unchanged with depth testing enabled. Restore the original order. |
| Temporarily disable GL_DEPTH_TEST. | Distant faces can overwrite closer faces. Restore depth testing. |
| Temporarily use a missing second PNG path. | The first image loads, the second reports a load failure and the process returns 1. Restore the path. |
| Temporarily use the 576x192 tiling review image as the third texture. | The size guard rejects it after the first two images load, and the process returns 1. Restore dirt.png. |
| Restore all test changes, rebuild and close normally. | The complete textured cube appears and the process returns 0. |

Inspect `$LASTEXITCODE` immediately after the process ends. I retain the earlier shader-compilation, null-source and sampler-uniform guards as regression checks.

### Implementation notes

The cube has eight geometric corner positions but 24 complete vertex entries because different faces need their own UV assignments. Each entry still contains five floats: x, y, z, u and v. Thirty-six indices form twelve triangles.

Three material groups use the same EBO and texture unit zero. The side group reads 24 indices at byte offset zero. The top and bottom each read six indices, starting at 24 * sizeof(unsigned int) and 30 * sizeof(unsigned int). A draw count and a byte offset serve different purposes.

I clear both color and depth buffers before each frame. GL_LESS keeps closer fragments, and the cleared depth value is 1.0. The fixed shader pose uses orthographic scaling; camera transforms and perspective are planned next.

Textures are bound before pixel upload and parameter configuration. The four sides reuse one texture object. CPU image pixels are released after upload; textures, buffers, the VAO and the program are released before destroying the context. If a later image fails to load, previously created textures are also released.

## TEXTURE ASSETS AND DECODER

The approved grass-and-dirt material uses three original 64 × 64 PNG tiles: grass_top.png, grass_side.png and dirt.png under assets/textures/blocks/. Editable XCFs and review images are under art/textures/blocks/. The concept was created with ImageGen and the final tiles were produced in GIMP. The four side faces now share grass_side.png, the top uses grass_top.png and the bottom uses dirt.png.

The decoder header, license and pinned source record are under external/stb/. Its integration source enables STB_IMAGE_IMPLEMENTATION in exactly one translation unit and STBI_ONLY_PNG for this build. Preserve the upstream notices.

## NEXT RENDERING MILESTONE

Introduce explicit model, view and projection transforms and replace the fixed shader pose with a perspective camera. I will check field of view, aspect ratio and near/far clipping before adding keyboard and mouse camera controls.

I will evaluate texture arrays for uniform block tiles when I have a representative world mesh. The current three material groups make face assignments explicit; terrain batching and atlas-versus-array measurements remain future work.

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
- How to test changes, investigate errors and record progress with Git.

