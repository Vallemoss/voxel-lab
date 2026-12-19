# VOXEL LAB

A study project focused on learning C++, Computer Graphics, and Game Engines, centered on a game featuring procedural world generation with voxels!

## PROJECT STATUS

Implemented an indexed square displaying an original 64 × 64 grass-side texture. Four vertices contain positions and UVs, and six indices form two triangles. stb_image decodes the PNG, which I upload to OpenGL and sample in a fragment shader. A centered square viewport preserves pixel proportions during resizing.

Validated texture orientation, filtering, repeated UVs, resizing, failure diagnostics and normal shutdown. My next rendering milestone is a textured cube with depth testing. The current main.cpp still draws the textured square.

Startup messages report GLFW, the OpenGL context and the loaded image path and dimensions. Normal closure returns 0. The existing initialization, shader and texture-input guards report failures in English and return 1.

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

Close the application before rebuilding and restore deliberate test changes before committing.

| Test | Expected result |
| --- | --- |
| Build and launch without moving the mouse. | Both triangles display grass_side.png over blue; grass is at the top and the log reports 64x64. |
| Resize wide and tall, then minimize and restore. | The image stays centered, retains square proportions and redraws correctly. |
| Load grass_top.png, then dirt.png instead. | Each image covers the square with correct orientation; restore grass_side.png. |
| Temporarily set the right vertices' u coordinates to 2.0. | The image repeats twice horizontally; restore 1.0. |
| Temporarily change the magnification filter from GL_NEAREST to GL_LINEAR. | Enlarged texels become softer; restore GL_NEAREST. |
| Temporarily draw only three indices. | Only the first textured triangle remains; restore six. |
| Temporarily use a missing PNG path. | An English load diagnostic identifies the path and the process returns 1. |
| Temporarily load art/textures/blocks/tiling-review.png. | The 576x192 image is rejected by the 64x64 size guard; the process returns 1. |
| Temporarily look up missingSampler instead of blockTexture. | The sampler guard reports the failure and the process returns 1. |
| Restore all test changes, rebuild and close normally. | The complete textured square appears and the process returns 0. |

Inspect `$LASTEXITCODE` immediately after the process ends. These checks were completed for the textured square and retain the earlier shader-compilation and null-source guards as regression checks.

### Debugging notes

`glTexImage2D` and texture parameter calls operate on the bound texture. Inside loadBlockTexture, bind the generated texture name before uploading pixels. Binding zero at that point leaves the returned texture without its intended image. A successful PNG decode and a printed Loaded texture message alone do not prove a successful GPU upload.

A vertex now contains five floats: x, y, z, u and v. Both attributes use that stride. Array elements still require commas, including before negative numbers on the next line.

The VAO, VBO, EBO, texture and program are released before destroying the context. CPU image pixels are released separately after upload.

## TEXTURE ASSETS AND DECODER

The approved grass-and-dirt material uses three original 64 × 64 PNG tiles: grass_top.png, grass_side.png and dirt.png under assets/textures/blocks/. Editable XCFs and review images are under art/textures/blocks/. The concept was created with ImageGen and the final tiles were produced in GIMP. I currently load the side tile on the square; I will reuse it on four faces of the cube.

The decoder header, license and pinned source record are under external/stb/. Its integration source enables STB_IMAGE_IMPLEMENTATION in exactly one translation unit and STBI_ONLY_PNG for this build. Preserve the upstream notices.

## NEXT RENDERING MILESTONE

Replace the square with a cube using 24 face-specific vertices and 36 indices, enable depth testing and assign separate top, side and bottom textures. I will first use a fixed orthographic view, then introduce camera transforms and perspective.

Evaluate texture arrays for uniform block tiles when I have a representative world mesh. I have not benchmarked an atlas against texture arrays yet.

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
- How to test changes, investigate errors and record progress with Git.

