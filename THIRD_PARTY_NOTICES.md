# Third-party notices

The root LICENSE applies only to original project material to the extent its rights are held by Vallemoss. It does not replace, narrow or revoke the licenses of the following components. Preserve their notices when redistributing material under a permission that allows redistribution.

| Component | Use | License and notice location |
| --- | --- | --- |
| GLAD 2.0.8 generated OpenGL 3.3 Core loader | external/glad/include and external/glad/src | The generated gl.h and gl.c declare (WTFPL OR CC0-1.0) AND Apache-2.0. The CC0-1.0 alternative and Apache-2.0 texts are supplied in external/glad/licenses. Original SPDX notices remain intact. |
| GLAD generator and bundled specification material | Upstream provenance for generated files | external/glad/LICENSE.upstream, copied from the v2.0.8 upstream license; includes the generator's MIT notice and specification licensing information. This does not relabel generated files as solely MIT. |
| Khronos khrplatform.h | GLAD platform types | The copyright and complete permissive notice remain in external/glad/include/KHR/khrplatform.h. |
| stb_image v2.34 | PNG decoding | external/stb/LICENSE and the notices in stb_image.h; upstream offers MIT or public-domain terms. The pinned source revision is recorded in external/stb/SOURCE.txt. |
| GLFW 3.5.1 | Window, context and input platform dependency installed through MSYS2 | zlib/libpng terms; notice reproduced in licenses/GLFW.txt. The repository does not bundle a GLFW DLL. |
| GLM 1.0.3 | Header-only vector and matrix calculations | MIT option from the upstream dual license; preserve licenses/GLM.txt. Installed through MSYS2 UCRT64. |

external/stb/stb_image.cpp is the project's small integration translation unit; stb_image.h itself remains third-party code. The project license does not take away the right to use or redistribute the dependency independently under its own terms.

Upstream references: [GLAD v2.0.8](https://github.com/Dav1dde/glad/tree/v2.0.8), [stb](https://github.com/nothings/stb), [GLFW license](https://www.glfw.org/license.html).

## Dear ImGui (editor only)

[Dear ImGui v1.91.9b-docking](https://github.com/ocornut/imgui/tree/v1.91.9b-docking) by Omar Cornut and contributors is used under the MIT License. The editor build copies the upstream notice to `licenses/ImGui.txt` in its build directory.
