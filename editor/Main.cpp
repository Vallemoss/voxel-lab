// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include "terrain/recipe/Recipe.hpp"
#include <iostream>
#include <fstream>
#include <algorithm>
using namespace studio;
namespace ui = ImGui;
namespace {
bool pt = true;
const char *tr(const char *en, const char *br) { return pt ? br : en; }
void theme() {
    auto &s = ui::GetStyle();
    s.WindowPadding = {15, 12};
    s.FramePadding = {7, 5};
    s.ItemSpacing = {9, 8};
    s.FrameRounding = 3;
    s.GrabRounding = 3;
    s.DockingSeparatorSize = 3;
    auto *c = s.Colors;
    c[ImGuiCol_Text] = {.91, .92, .87, 1};
    c[ImGuiCol_TextDisabled] = {.6, .68, .65, 1};
    c[ImGuiCol_WindowBg] = {.075, .115, .12, 1};
    c[ImGuiCol_MenuBarBg] = {.05, .085, .09, 1};
    c[ImGuiCol_Border] = {.22, .3, .29, 1};
    for (auto i : {ImGuiCol_FrameBg, ImGuiCol_Tab, ImGuiCol_TabDimmed, ImGuiCol_Button, ImGuiCol_Header})
        c[i] = {.13, .22, .22, 1};
    for (auto i : {ImGuiCol_TabSelected, ImGuiCol_TabDimmedSelected, ImGuiCol_FrameBgHovered,
                   ImGuiCol_ButtonHovered, ImGuiCol_HeaderHovered, ImGuiCol_TabHovered})
        c[i] = {.18, .34, .32, 1};
    for (auto i :
         {ImGuiCol_SliderGrab, ImGuiCol_TabSelectedOverline, ImGuiCol_CheckMark, ImGuiCol_SliderGrabActive})
        c[i] = {.97, .73, .37, 1};
}
void layout(bool reset) {
    const auto dock = ui::GetID("StudioRoot");
    if (reset || !ui::DockBuilderGetNode(dock)) {
        ui::DockBuilderRemoveNode(dock);
        ui::DockBuilderAddNode(dock, ImGuiDockNodeFlags_DockSpace);
        const auto size = ui::GetMainViewport()->WorkSize;
        ui::DockBuilderSetNodeSize(dock, size);
        ImGuiID center = dock;
        auto left = ui::DockBuilderSplitNode(center, ImGuiDir_Left, std::clamp(355.f / size.x, .22f, .43f),
                                             nullptr, &center);
        ui::DockBuilderDockWindow("###layers", left);
        ui::DockBuilderDockWindow("###view", center);
        ui::DockBuilderFinish(dock);
    }
    ui::DockSpaceOverViewport(dock, ui::GetMainViewport());
}
int run(bool smoke, GLFWwindow *window) {
    Recipe r;
    int frame = 0;
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ui::NewFrame();
        bool reset = false;
        if (ui::BeginMainMenuBar()) {
            ui::TextColored({1, .76, .43, 1}, "VOXEL LAB    /    WORLD STUDIO     ");
            if (ui::Button(pt ? "EN" : "PT"))
                pt = !pt;
            reset = ui::Button(tr("Layout", "Painéis"));
            ui::EndMainMenuBar();
        }
        layout(reset || (!frame && smoke));
        if (ui::Begin(tr("Biome###layers", "Bioma###layers")))
            ui::TextUnformatted(r.name.c_str());
        ui::End();
        if (ui::Begin(tr("Terrain###view", "Terreno###view")))
            ui::Text("X %d    Z %d", r.x, r.z);
        ui::End();
        ui::Render();
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(.04, .06, .06, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ui::GetDrawData());
        ++frame;
        if (smoke && frame >= 6) {
            if (glGetError() != GL_NO_ERROR || w <= 0 || h <= 0)
                return 3;
            std::vector<unsigned char> pixels(w * h * 3);
            glPixelStorei(GL_PACK_ALIGNMENT, 1);
            glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
            std::ofstream f("studio-smoke.ppm", std::ios::binary);
            f << "P6\n" << w << " " << h << "\n255\n";
            for (int y = h - 1; y >= 0; y--)
                f.write(reinterpret_cast<char *>(pixels.data() + y * w * 3), w * 3);
            return f && glGetError() == GL_NO_ERROR ? 0 : 4;
        }
        glfwSwapBuffers(window);
    }
    return 0;
}
} // namespace
int main(int argc, char **argv) {
    bool smoke = argc == 2 && std::string_view(argv[1]) == "--smoke";
    if (argc > 1 && !smoke)
        return 1;
    if (!glfwInit())
        return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    if (smoke)
        glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    auto *window = glfwCreateWindow(1440, 900, "Voxel Lab World Studio", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 2;
    }
    glfwSetWindowSizeLimits(window, 960, 640, GLFW_DONT_CARE, GLFW_DONT_CARE);
    glfwMakeContextCurrent(window);
    glfwSwapInterval(smoke ? 0 : 1);
    if (!gladLoadGL(glfwGetProcAddress)) {
        glfwTerminate();
        return 2;
    }
    ui::CreateContext();
    auto &io = ui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.IniFilename = smoke ? nullptr : "studio-projects/layout.ini";
    if (!smoke)
        std::filesystem::create_directories("studio-projects");
    if (std::filesystem::exists("C:/Windows/Fonts/segoeui.ttf"))
        io.Fonts->AddFontFromFileTTF("C:/Windows/Fonts/segoeui.ttf", 18);
    theme();
    if (!ImGui_ImplGlfw_InitForOpenGL(window, true) || !ImGui_ImplOpenGL3_Init("#version 330 core"))
        return 2;
    const int status = run(smoke, window);
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return status;
}
