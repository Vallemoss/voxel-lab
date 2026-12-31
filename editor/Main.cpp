// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include "terrain/recipe/Recipe.hpp"
#include "View.hpp"
#include "tests/DragCheck.hpp"
#include "Worker.hpp"
#include "Maps.hpp"
#include "History.hpp"
#include "Play.hpp"
#include <iostream>
#include <fstream>
#include <algorithm>
using namespace studio;
namespace ui = ImGui;
namespace {
DragCheck dragCheck;
bool waterCheck=false;
bool pt = true;
const char *tr(const char *en, const char *br) { return pt ? br : en; }
const char* oreLabel(int i){
    static const char* names[]={"Carvão","Cobre","Ferro","Prata","Ouro","Esmeralda","Diamante","Platina"};
    return tr(OreNames[i],names[i]);
}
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
    for (auto i : {ImGuiCol_TitleBg, ImGuiCol_TitleBgActive, ImGuiCol_FrameBg, ImGuiCol_Tab,
                   ImGuiCol_TabDimmed, ImGuiCol_Button, ImGuiCol_Header})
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
        if (size.x >= 1190) {
            auto right = ui::DockBuilderSplitNode(center, ImGuiDir_Right, 265.f / (size.x - 355.f), nullptr,
                                                  &center);
            ui::DockBuilderDockWindow("###maps", right);
        } else
            ui::DockBuilderDockWindow("###maps", left);
        ui::DockBuilderDockWindow("###layers", left);
        ui::DockBuilderDockWindow("###view", center);
        ui::DockBuilderFinish(dock);
    }
    ui::DockSpaceOverViewport(dock, ui::GetMainViewport());
}
bool slider(const char *title, int &value, int lo, int hi) {
    ui::TextUnformatted(title);
    ui::SetNextItemWidth(-1);
    ui::PushID(title);
    bool changed = ui::SliderInt("##value", &value, lo, hi, "%d", ImGuiSliderFlags_AlwaysClamp);
    ui::PopID();
    return changed;
}
void layers(std::vector<Octave> &stack, const char *title, bool cave = false) {
    ui::PushID(title);
    if (ui::CollapsingHeader(title, ImGuiTreeNodeFlags_DefaultOpen)) {
        int remove = -1;
        for (auto &o : stack) {
            ui::PushID(o.id);
            ui::Checkbox("##active", &o.enabled);
            ui::SameLine();
            ui::Text("%s %d", tr("Octave", "Oitava"), o.id);
            ui::SameLine();
            if (ui::SmallButton(tr("Remove", "Excluir")))
                remove = o.id;
            ui::PushStyleColor(ImGuiCol_Text, ImVec4(.72f, .81f, .78f, 1));
            ui::TextWrapped(
                "%s",
                !o.enabled || !o.amplitude ? tr("Muted. No effect on terrain.", "Sem efeito na geração.")
                : cave ? (o.spacing >= 48   ? tr("Broad voids and large chambers.",
                                                 "Grandes vazios e salões subterrâneos.")
                          : o.spacing >= 16 ? tr("Connects chambers and shapes passages.",
                                                 "Conexões entre salões e forma das passagens.")
                                            : tr("Fine pockets and cave wall detail.",
                                                 "Pequenas cavidades e detalhes das paredes."))
                       : (o.spacing >= 48 ? tr("Broad hills and valley silhouettes.",
                                               "Colinas amplas e silhueta dos vales.")
                          : o.spacing >= 16
                              ? tr("Local ridges and slopes.", "Cristas locais e ondulações das encostas.")
                              : tr("Small ridges and surface roughness.",
                                   "Pequenas cristas e rugosidade do solo.")));
            ui::PopStyleColor();
            ui::BeginDisabled(!o.enabled);
            slider(tr("Spacing", "Espaçamento"), o.spacing, 2, 512);
            slider(cave ? tr("Density weight", "Peso na densidade")
                        : tr("Amplitude (blocks)", "Amplitude (blocos)"),
                   o.amplitude, 0, 100);
            ui::EndDisabled();
            ui::Separator();
            ui::PopID();
        }
        std::erase_if(stack, [&](auto &o) { return o.id == remove; });
        ui::BeginDisabled(stack.size() >= 8);
        if (ui::Button(tr("+ Add octave", "+ Adicionar oitava"), {-1, 0})) {
            int id = 1;
            while (std::any_of(stack.begin(), stack.end(), [&](auto o) { return o.id == id; }))
                ++id;
            stack.push_back({id, 32, 5});
        }
        ui::EndDisabled();
    }
    ui::PopID();
}
void habitats(Recipe &r) {
    if (!ui::CollapsingHeader(tr("Climate and biomes", "Clima e biomas")))
        return;
    slider(tr("Temperature offset", "Temperatura"), r.temperature, -100, 100);
    slider(tr("Moisture offset", "Umidade"), r.moisture, -100, 100);
    slider(tr("Continentality offset", "Continentalidade"), r.continental, -100, 100);
    for (int i = 0; i < 3; ++i) {
        auto &h = r.zones[i];
        ui::PushID(i);
        ui::SeparatorText(i == 0   ? tr("Plains", "Planície")
                          : i == 1 ? tr("River valley", "Vale fluvial")
                                   : tr("Mountains", "Montanhas"));
        char label[97] = {};
        std::copy(h.label.begin(), h.label.end(), label);
        if (ui::InputText(tr("Name", "Nome"), label, sizeof label))
            h.label = label;
        ui::BeginDisabled(h.enabled && std::count_if(r.zones.begin(), r.zones.end(),
                                                     [](auto &z) { return z.enabled; }) == 1);
        ui::Checkbox(tr("Active", "Ativo"), &h.enabled);
        ui::EndDisabled();
        ui::BeginDisabled(!h.enabled);
        slider(tr("Elevation offset", "Desnível"), h.lift, -50, 50);
        slider(tr("Soil depth", "Espessura do solo"), h.soil, 1, 12);
        slider(tr("Grass and flowers", "Grama e flores"), h.cover, 0, 100);
        slider(tr("Tree proxies", "Árvores provisórias"), h.canopy, 0, 100);
        if(r.schema>=4 && ui::TreeNode(tr("Deposits","Depósitos"))){
            ui::Checkbox(tr("Ores","Minérios"),&h.ores);
            for(int j=0;j<8;++j)if(ui::TreeNode(oreLabel(j))){
                auto& d=h.deposits[j];
                ui::Checkbox(tr("Enabled","Ativo"),&d.enabled);
                slider(tr("Min Y","Y mínimo"),d.low,-253,d.high);
                slider(tr("Max Y","Y máximo"),d.high,d.low,256);
                slider(tr("Veins per 32^3","Veios por 32^3"),d.veins,0,64);
                slider(tr("Cluster radius","Raio do veio"),d.size,1,4);
                slider(tr("Fill (%)","Densidade (%)"),d.fill,0,100);
                ui::TreePop();
            }
            ui::TreePop();
        }
        ui::EndDisabled();
        ui::PopID();
    }
}
void controls(Recipe &r) {
    if (ui::BeginCombo("##preset", tr("Apply preset...", "Aplicar perfil..."))) {
        int i = 0;
        for (auto label : {tr("Valley of Springs", "Vale das Nascentes"), tr("Plains", "Planície"),
                           tr("Meanders", "Meandros"), tr("Cavern peaks", "Picos cavernosos")}) {
            if (ui::Selectable(label)) {
                auto name = r.name;
                const bool coastal=r.schema>=4;
                r = preset(i);
                if(coastal)r.schema=4;
                r.name = name;
            }
            i++;
        }
        ui::EndCombo();
    }
    char name[97] = {};
    std::copy(r.name.begin(), r.name.end(), name);
    ui::TextDisabled("%s", tr("BIOME NAME", "NOME DO BIOMA"));
    ui::SetNextItemWidth(-1);
    if (ui::InputText("##name", name, sizeof name))
        r.name = name;
    if (!valid(r))
        ui::TextColored({1, .5, .3, 1}, "%s", tr("Invalid recipe", "Receita inválida"));
    ui::TextDisabled("ID    %s", r.biomeId);
    ui::SetNextItemWidth(165);
    ui::InputScalar(tr("Seed", "Semente"), ImGuiDataType_U32, &r.seed);
    ui::SetNextItemWidth(165);
    ui::InputInt("X", &r.x, 16, 128);
    ui::SetNextItemWidth(165);
    ui::InputInt("Z", &r.z, 16, 128);
    r.x = std::clamp(r.x, -1000000, 1000000);
    r.z = std::clamp(r.z, -1000000, 1000000);
    if(r.schema<4){
        if(ui::Button(tr("Upgrade to coastal drainage (VLS 4)", "Ativar drenagem costeira (VLS 4)")))r.schema=4;
    }else ui::TextDisabled(tr("VLS 4 / Coastal drainage","VLS 4 / Drenagem costeira"));
    if(r.schema>=4 && ui::CollapsingHeader(tr("Springs","Nascentes"))){
        ui::Combo(tr("Fall type","Tipo de queda"),&r.springs.shape,tr("Auto\0Free drop\0Attached\0Stepped\0Broad\0","Auto\0Salto\0Cachoeira\0Cascata\0Catarata\0"));
        slider(tr("Maximum drop","Altura máxima da queda"),r.springs.height,4,48);
        slider(tr("Curtain width","Largura da cortina"),r.springs.width,1,4);
        slider(tr("Ledge offset","Recuo da parede"),r.springs.ledge,1,3);
        slider(tr("Plunge depth","Profundidade do poço"),r.springs.plunge,2,7);
        ui::TextWrapped("%s",tr("At seed 1337 and zero bend, try X -396, Z 18.",
                                 "Na semente 1337 sem curvatura extra, teste X -396, Z 18."));
        slider(tr("Channel grade (%)","Declive do canal (%)"),r.springs.grade,0,150);
        slider(tr("Waterfall chance (%)","Chance de queda (%)"),r.springs.fallChance,0,100);
        slider(tr("Lake outlets (%)","Saídas de lagos (%)"),r.springs.lakeChance,0,100);
        ui::Checkbox(tr("Groundwater","Água subterrânea"),&r.springs.groundwater);
        ui::BeginDisabled(!r.springs.groundwater);
        slider(tr("Recharge (%)","Recarga (%)"),r.springs.rechargePercent,0,200);
        ui::Checkbox(tr("Carbonate joints","Fraturas em carbonatos"),&r.springs.joints);
        ui::Checkbox(tr("Perched aquifers","Aquíferos suspensos"),&r.springs.perched);
        ui::Checkbox(tr("Hillside seeps","Surgências na encosta"),&r.springs.seeps);
        ui::EndDisabled();
        ui::TextWrapped("%s",tr("Only highland sites with space for a basin can feed falls from a lake.",
                                "Apenas locais altos com espaço para uma bacia podem receber lagos."));
        int index=0;
        for(auto name:{tr("Small","Pequena"),tr("Medium","Média"),tr("Large","Grande")}){
            auto& s=r.springs.sizes[index++];
            if(ui::TreeNode(name)){
                slider(tr("Weight","Peso"),s.weight,0,100);
                slider(tr("Discharge","Vazão"),s.discharge,1,6);
                slider(tr("Radius","Raio"),s.radius,2,7);
                slider(tr("Damp bank","Margem úmida"),s.damp,1,8);
                ui::TreePop();
            }
        }
    }
    habitats(r);
    if (ui::CollapsingHeader(tr("Elevation curve", "Curva de altitude"))) {
        slider(tr("Lowlands   Y 0", "Baixadas   Y 0"), r.curve[0], -50, 50);
        slider(tr("Slopes   Y 80", "Encostas   Y 80"), r.curve[1], -50, 50);
        slider(tr("Peaks   Y 160", "Picos   Y 160"), r.curve[2], -50, 50);
        float values[] = {float(r.curve[0]), 80.f + r.curve[1], 160.f + r.curve[2]};
        ui::PlotLines("##remap", values, 3, 0, nullptr, -50, 210, {-1, 70});
        slider(tr("Erosion", "Erosão"), r.erosion, 0, 100);
    }
    if (ui::CollapsingHeader(tr("Landforms", "Relevo e rios"), ImGuiTreeNodeFlags_DefaultOpen)) {
        slider(tr("Relief (%)", "Relevo (%)"), r.relief, 20, 180);
        slider(tr("River bend", "Curvatura do rio"), r.bend, 0, 120);
        slider(tr("River half-width", "Meia largura do rio"), r.width, 4, 30);
        if(r.schema<4)slider(tr("Basin extension", "Extensão dos lagos"), r.lake, 0, 40);
        slider(tr("Bed depth", "Profundidade do leito"), r.depth, 0, 20);
        dragCheck.target();
        slider(tr("Rock line", "Início da rocha"), r.rock, 20, 220);
        slider(tr("Rock overhangs", "Saliências rochosas"), r.arch, 0, 100);
        slider(tr("Cave threshold", "Limiar das cavernas"), r.threshold, 0, 75);
        slider(tr("Minimum roof", "Teto mínimo"), r.roof, 2, 24);
    }
    layers(r.surface, tr("2D   /   Surface", "2D   /   Superfície"));
    layers(r.caves, tr("3D   /   Caves", "3D   /   Cavernas"), true);
}
void diagnostics(Maps &maps, Snapshot p) {
    if(p->step==1 && p->recipe.schema>=4 && ui::TreeNode(tr("Ore counts by Y","Minérios por altura"))){
        for(int j=0;j<8;++j)if(ui::TreeNode(oreLabel(j))){
            for(int b=0;b<16;++b)if(p->ores[j][b])
                ui::Text("%d .. %d    %d",b*32-256,b*32-225,p->ores[j][b]);
            ui::TreePop();
        }
        ui::TreePop();
    }
    static bool noise = false, hydro = waterCheck;
    static int line = 64;
    ui::TextDisabled("%s", tr("SURFACE", "SUPERFÍCIE"));
    if (ui::RadioButton(tr("Height", "Altura"), !noise && !hydro))
        noise = hydro = false;
    ui::SameLine();
    if (ui::RadioButton(tr("Noise", "Ruído"), noise && !hydro)){
        noise = true;
        hydro = false;
    }
    ui::SameLine();
    if(ui::RadioButton(tr("Water","Água"), hydro))
        hydro = true;
    static int focus=64, feature=0;
    static bool missing=false;
    if(maps.source!=p)missing=false;
    if(hydro){
        ui::SetNextItemWidth(-1);
        if(ui::Combo("##feature",&feature,
            tr("Aquifer\0Perched water\0Joint\0Seep\0Lake\0Inlet\0Vent\0Sediment bar\0",
               "Aquífero\0Água suspensa\0Fratura\0Surgência\0Lago\0Afluente\0Fonte\0Banco de sedimentos\0")))
            missing=false;
        int direction=ui::Button(tr("< Prev","< Anterior"))?-1:0;
        ui::SameLine();
        if(ui::Button(tr("Next >","Próximo >")))direction=1;
        if(direction){
            const int i=p->nextSection(static_cast<Preview::Feature>(feature),line/p->step,direction);
            missing=i<0;
            if(!missing){
                line=i/p->side*p->step;
                focus=i%p->side*p->step;
            }
        }
        if(missing)ui::TextWrapped("%s",tr("No match in this preview","Sem resultado nesta prévia"));
    }
    int row = line / p->step;
    if(waterCheck && maps.source!=p){
        const int i=p->nextSection(Preview::Feature::Aquifer,0,1);
        if(i>=0){
            line=i/p->side*p->step;
            focus=i%p->side*p->step;
        }
    }
    static bool recharge=waterCheck;
    if(hydro)ui::Checkbox(tr("Recharge index","Índice de recarga"),&recharge);
    maps.refresh(p, row, noise, hydro, hydro && recharge);
    if(hydro && recharge)ui::TextWrapped("%s",tr("Amber 0 / Cyan 255 / Dark: no source",
                                                  "Âmbar 0 / Ciano 255 / Escuro: sem fonte"));
    else if(hydro)ui::TextWrapped("%s",tr("Gold: vent / Mint: lake / Violet: aquifer / Coral: perched / Green: seep",
                                         "Ouro: fonte / Menta: lago / Violeta: aquífero / Coral: suspenso / Verde: surgência"));
    float w = std::max(1.f, std::min(ui::GetContentRegionAvail().x, 300.f));
    auto origin = ui::GetCursorScreenPos();
    ui::Image(ImTextureID(maps.surface), {w, w});
    float pos = origin.y + w * (row + .5f) / p->side;
    ui::GetWindowDrawList()->AddLine({origin.x, pos}, {origin.x + w, pos}, IM_COL32(255, 235, 174, 255),
                                     1.5f);
    const float marker=w*(focus/p->step+.5f)/p->side;
    if(hydro)ui::GetWindowDrawList()->AddCircle({origin.x+marker,pos},4,IM_COL32(255,246,201,255),12,2);
    if (ui::IsItemHovered()) {
        auto m = ui::GetMousePos();
        auto scale = [&](float u) { return std::clamp(int(u * p->side / w), 0, p->side - 1); };
        int x = scale(m.x - origin.x), z = scale(m.y - origin.y);
        auto c = p->columns[x + p->side * z];
        ui::SetTooltip("%s\nX %d   Y %d   Z %d   /   %+d\nT %d    H %d    C %d",
                       p->recipe.zones[c.zone].label.c_str(), p->recipe.x - 64 + x * p->step, c.height,
                       p->recipe.z - 64 + z * p->step, c.noise, c.heat, c.humidity, c.inland);
        if(hydro && recharge && c.recharge>=0)
            ui::SetTooltip("%s %d / 255\nX %d   Z %d",tr("Recharge","Recarga"),c.recharge,
                           p->recipe.x-64+x*p->step,p->recipe.z-64+z*p->step);
        else if(hydro && c.aquiferTop!=-300)
            ui::SetTooltip("X %d   Z %d\n%s   Y %d .. %d",p->recipe.x-64+x*p->step,p->recipe.z-64+z*p->step,
                           c.perched?tr("Perched","Suspenso"):c.branch?tr("Joint","Fratura secundária"):
                           c.fractured?tr("Fracture","Fratura"):tr("Porous layer","Camada porosa"),
                           c.aquiferBottom,c.aquiferTop);
        if (ui::IsMouseDown(0)){
            line=z*p->step;
            focus=x*p->step;
            missing=false;
        }
    }
    ui::Text("%s   %.1f%%", tr("Water", "Água"), 100. * p->wet / (p->side * p->side));
    ui::Separator();
    ui::TextDisabled("%s", tr("GEOLOGICAL SECTION", "CORTE GEOLÓGICO"));
    ui::SetNextItemWidth(-1);
    ui::SliderInt("##row", &line, 0, 127, "Z +%d", ImGuiSliderFlags_AlwaysClamp);
    static bool detail=true;
    if(hydro)ui::Checkbox(tr("Focus 64 layers","Focar 64 camadas"),&detail);
    const auto& selected=p->columns[focus/p->step+row*p->side];
    const int depth=selected.aquiferTop!=-300 ? selected.aquiferTop : selected.water;
    const int levels=hydro && detail ? 64 : 513;
    const int start=std::clamp(256-depth-levels/2,0,513-levels);
    ui::Text("Z %d   Y %d .. %d",p->recipe.z-64+row*p->step,256-start,257-start-levels);
    float h = std::clamp(ui::GetContentRegionAvail().y - 65, 115.f, 425.f);
    if(hydro){
        const auto& c=p->columns[focus/p->step+row*p->side];
        ui::Text("X %d   Y %d",p->recipe.x-64+focus/p->step*p->step,
                 c.aquiferTop!=-300?c.aquiferTop:c.water);
    }
    const auto corner=ui::GetCursorScreenPos();
    ui::Image(ImTextureID(maps.cut), {w, h}, {0,start/513.f}, {1,(start+levels)/513.f});
    if(hydro)ui::GetWindowDrawList()->AddLine({corner.x+marker,corner.y},
        {corner.x+marker,corner.y+h},IM_COL32(255,235,174,170));
    if (ui::IsItemHovered()) {
        int y = 256 - start - std::clamp(int((ui::GetMousePos().y - ui::GetItemRectMin().y) * levels / h), 0, levels-1);
        int x=std::clamp(int((ui::GetMousePos().x-ui::GetItemRectMin().x)*p->side/w),0,p->side-1);
        const char* label=tr("Above ground","Acima do terreno");
        switch(p->section(x,y,row)){
        case Preview::Section::Rock: label=tr("Solid","Sólido");break;
        case Preview::Section::Dry: label=tr("Dry cavity","Cavidade seca");break;
        case Preview::Section::SurfaceWater: label=tr("Surface water","Água superficial");break;
        case Preview::Section::Saturated: label=tr("Saturated","Saturado");break;
        case Preview::Section::Perched: label=tr("Perched water","Água suspensa");break;
        default: break;
        }
        ui::SetTooltip("X %d   Y %d   Z %d\n%s",p->recipe.x-64+x*p->step,y,
                       p->recipe.z-64+row*p->step,label);
    }
    if(hydro)ui::TextWrapped("%s",tr("Ochre: dry / Violet: saturated / Mint: perched",
                                     "Ocre: seca / Violeta: saturada / Menta: suspensa"));
    ui::Text("%s %d  /  %s %d", tr("Plants", "Plantas"), p->plants, tr("Trees", "Árvores"), p->trees);
    ui::TextDisabled("%s", tr("Triangles", "Triângulos"));
    ui::SameLine();
    ui::Text("%zu", p->geometry.indices.size() / 3);
}
bool sameTerrain(Recipe a, const Recipe &b) {
    a.name = b.name;
    return a == b;
}
void viewport(View &view, const Recipe &r) {
    const auto &p = *view.shown;
    ui::TextColored({1, .76, .42, 1}, "%s", r.name.c_str());
    ui::SameLine();
    ui::TextDisabled("    Y %d .. %d     %d x %d     %.1f + %.1f ms", p.low, p.high, p.side, p.side,
                     p.sampleMs, p.meshMs);
    if (ui::IsItemHovered())
        ui::SetTooltip("%s", tr("Sampling + meshing, CPU only", "Amostragem + malha, somente CPU"));
    ui::TextDisabled("%s", tr("Drag to orbit   /   Wheel to zoom   /   Right drag to pan",
                              "Arraste para girar   /   Roda para zoom   /   Botão direito para mover"));
    auto size = ui::GetContentRegionAvail();
    if (size.x < 2 || size.y < 2)
        return;
    if (!view.draw(int(size.x), int(size.y)))
        return;
    ui::Image(ImTextureID(view.color), size, {0, 1}, {1, 0});
    if (ui::IsItemHovered()) {
        auto &io = ui::GetIO();
        view.distance = std::clamp(view.distance * std::pow(.87f, io.MouseWheel), 4.f, 600.f);
        if (ui::IsMouseDoubleClicked(0)) {
            view.angle = .62f;
            view.pitch = .78f;
            view.distance = 216;
            view.focus = {63.5f, (p.low + p.high) * .5f, 63.5f};
        }
        if (ui::IsMouseDown(0)) {
            view.angle -= io.MouseDelta.x * .008f;
            view.pitch = std::clamp(view.pitch + io.MouseDelta.y * .008f, -.5f, 1.55f);
        }
        if (ui::IsMouseDown(1)) {
            view.focus += view.distance * .001f *
                          glm::vec3(-io.MouseDelta.x * cos(view.angle), io.MouseDelta.y,
                                    io.MouseDelta.x * sin(view.angle));
        }
    }
}
struct Session {
    Play play;
    double yaw = 0, pitch = 0, mx = 0, my = 0;
    bool failed = false;
    bool enter(View &v, GLFWwindow *w) {
        failed = !play.enter(v.shown);
        if (failed)
            return false;
        v.walking = true;
        yaw = .65;
        pitch = -.16;
        if (w) {
            glfwSetInputMode(w, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            glfwGetCursorPos(w, &mx, &my);
        }
        return true;
    }
    bool walk(View &v, GLFWwindow *w) {
        auto key = [&](int k) { return w && glfwGetKey(w, k) == GLFW_PRESS; };
        if (w) {
            double x, y;
            glfwGetCursorPos(w, &x, &y);
            yaw += (x - mx) * .003;
            pitch = std::clamp(pitch + (my - y) * .003, -1.54, 1.54);
            mx = x;
            my = y;
        }
        const int f = key(GLFW_KEY_W) - key(GLFW_KEY_S), right = key(GLFW_KEY_D) - key(GLFW_KEY_A);
        const int up = key(GLFW_KEY_SPACE) - (key(GLFW_KEY_LEFT_SHIFT) || key(GLFW_KEY_RIGHT_SHIFT));
        if (!play.fly(sin(yaw) * f + cos(yaw) * right, up, sin(yaw) * right - cos(yaw) * f,
                      ui::GetIO().DeltaTime))
            return false;
        CollisionVector eye;
        if (!playerEyePosition(play.body, eye))
            return false;
        v.eyes = {eye[0], eye[1], eye[2]};
        v.direction = {sin(yaw) * cos(pitch), sin(pitch), -cos(yaw) * cos(pitch)};
        return true;
    }
};
int run(bool smoke, GLFWwindow *window, const char* fixture) {
    Recipe r;
    if(fixture && !load(fixture,r))return 10;
    if(waterCheck){
        r.schema=4;
        r.x=-468;
        r.z=-948;
    }
    const auto autosave = "studio-projects/autosave.vls";
    const auto project = "studio-projects/biome.vls";
    bool blocked = !smoke && std::filesystem::exists(autosave) && !load(autosave, r);
    History history(r);
    int feedback = blocked ? -1 : 0;
    double until = blocked ? 1e9 : 0;
    auto notify = [&](bool success) {
        feedback = success ? 1 : -1;
        until = glfwGetTime() + 3;
    };
    auto persist = [&]() {
        if (!smoke && !blocked && !save(autosave, r))
            notify(false);
    };
    View view;
    if (!view.init())
        return 5;
    Session session;
    bool playTested = false;
    int smokeFrames = 0;
    Maps maps;
    Worker worker;
    worker.request(r, false);
    Recipe requested = r;
    bool manual = false, wasDraft = false;
    double lastDraft = -1;
    double started = glfwGetTime();
    int frame = 0;
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        dragCheck.feed(playTested);
        ui::NewFrame();
        if (view.walking) {
            if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS ||
                !glfwGetWindowAttrib(window, GLFW_FOCUSED) || !session.walk(view, window)) {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
                view.walking = false;
            } else {
                int width, height;
                glfwGetFramebufferSize(window, &width, &height);
                if (width > 0 && height > 0 && view.draw(width, height)) {
                    auto *list = ui::GetForegroundDrawList();
                    list->AddImage(ImTextureID(view.color), {0, 0}, ui::GetIO().DisplaySize, {0, 1},
                                   {1, 0});
                    list->AddRectFilled({10, 10}, {500, 45}, IM_COL32(15, 27, 26, 200), 4);
                    list->AddText({20, 16}, IM_COL32_WHITE,
                                  tr("Flight 2x   /   WASD   Space up   Shift down   Esc to exit",
                                     "Voo 2x   /   WASD   Espaço sobe   Shift desce   Esc para sair"));
                }
            }
        } else {
            bool reset = false, force = false;
            if (ui::BeginMainMenuBar()) {
                ui::TextColored({1, .76, .43, 1}, "VOXEL LAB    /    WORLD STUDIO     ");
                if (ui::Button(pt ? "EN" : "PT"))
                    pt = !pt;
                if (ui::BeginMenu(tr("File", "Arquivo"))) {
                    if (ui::MenuItem(tr("Save biome", "Salvar bioma"), "Ctrl+S"))
                        notify(save(project, r));
                    if (ui::MenuItem(tr("Load biome", "Abrir bioma")))
                        notify(load(project, r));
                    ui::EndMenu();
                }
                if (ui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_S, ImGuiInputFlags_RouteGlobal))
                    notify(save(project, r));
                if (ui::Button(tr("Undo", "Desfazer")) && history.undo(r))
                    persist();
                if (ui::Button(tr("Redo", "Refazer")) && history.redo(r))
                    persist();
                force = ui::Button(tr("Generate", "Gerar"));
                ui::Checkbox("Manual", &manual);
                ui::BeginDisabled(!valid(r) || !view.shown || view.shown->step != 1 ||
                                  !sameTerrain(view.shown->recipe, r) || !sameTerrain(requested, r) ||
                                  wasDraft);
                if (ui::Button(tr("Play", "Jogar")))
                    session.enter(view, window);
                ui::EndDisabled();
                reset = ui::Button(tr("Layout", "Painéis"));
                ui::EndMainMenuBar();
            }
            layout(reset || (!frame && smoke));
            if (ui::Begin(tr("Biome###layers", "Bioma###layers"))) {
                if (glfwGetTime() < until)
                    ui::TextWrapped("%s", feedback == 1
                                              ? tr("File saved or loaded", "Arquivo salvo ou carregado")
                                              : tr("File error. Check studio-projects.",
                                                   "Erro de arquivo. Verifique studio-projects."));
                if (blocked)
                    ui::TextWrapped("%s", tr("Unreadable autosave preserved. Save manually.",
                                             "Salvamento inválido preservado. Salve manualmente."));
                if (session.failed)
                    ui::TextWrapped("%s", tr("No safe spawn. Change the location.",
                                             "Sem solo seguro. Mude a posição."));
                controls(r);
            }
            ui::End();
            if (!ui::IsAnyItemActive() && history.record(r))
                persist();
            const bool drag = ui::IsMouseDown(0) && ui::IsAnyItemActive();
            const auto now = glfwGetTime();
            if (valid(r) && (force || (!manual && (!sameTerrain(requested, r) || (wasDraft && !drag))))) {
                bool draft = drag && !force;
                if (!draft || now - lastDraft >= 1. / 60) {
                    if (worker.request(r, draft)) {
                        requested = r;
                        wasDraft = draft;
                        lastDraft = now;
                    }
                }
            }
            if (auto result = worker.take(); result && !view.walking) {
                if (!smoke) {
                    std::ofstream log("studio-projects/timings.csv", std::ios::app);
                    if (log.tellp() == 0)
                        log << "seed,x,z,stride,sample_ms,mesh_ms,triangles\n";
                    log << result->recipe.seed << ',' << result->recipe.x << ',' << result->recipe.z << ','
                        << result->step << ',' << result->sampleMs << ',' << result->meshMs << ','
                        << result->geometry.indices.size() / 3 << '\n';
                }
                dragCheck.received(*result);
                view.upload(std::move(result));
            }
            if (smoke && now - started > 40)
                return 6;
            if (ui::Begin(tr("Terrain###view", "Terreno###view"))) {
                if (worker.error())
                    ui::TextWrapped(
                        "%s",
                        tr("Preview budget exceeded. Reduce fine noise or cave density and regenerate.",
                           "Limite de prévia excedido. Reduza o ruído fino ou a densidade das cavernas e "
                           "gere novamente."));
                else if (!view.shown)
                    ui::TextUnformatted(tr("Generating terrain...", "Gerando terreno..."));
                else {
                    if (!sameTerrain(view.shown->recipe, r) || view.shown->step > 1)
                        ui::TextColored({1, .76, .42, 1}, "%s",
                                        manual ? tr("Pending changes", "Alterações pendentes")
                                               : tr("Draft   /   Updating", "Rascunho   /   Atualizando"));
                    viewport(view, r);
                }
            }
            ui::End();
            if (ui::Begin(tr("Analysis###maps", "Análise###maps")) && view.shown)
                diagnostics(maps, view.shown);
            ui::End();

            if (smoke && view.shown)
                ++smokeFrames;
            if(waterCheck && view.shown){
                if(!maps.surface || !maps.cut || !maps.hydrology || !maps.recharge ||
                   view.shown->nextSection(Preview::Feature::Aquifer,0,1)<0)return 11;
            }
            if (smoke && view.shown && !playTested) {
                if (!session.enter(view, nullptr) || !session.walk(view, nullptr) || !view.draw(480, 320))
                    return 7;
                if (view.solidCount <= 0 ||
                    std::size_t(view.solidCount) >= view.shown->geometry.indices.size() ||
                    view.solidCount % 3)
                    return 8;
                view.eyes = {64, view.shown->columns[64 + 128 * 64].water - .2f, 64};
                if (!view.draw(480, 320))
                    return 9;
                view.walking = false;
                playTested = true;
            }
        }
        ui::Render();
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(.04, .06, .06, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ui::GetDrawData());
        ++frame;
        if (smoke && !view.shown)
            glfwWaitEventsTimeout(.01);
        if (dragCheck.enabled) {
            if (dragCheck.done(view.shown, r))
                return glGetError() == GL_NO_ERROR ? dragCheck.report(r) : 3;
            glfwWaitEventsTimeout(.016);
        } else if (smoke && smokeFrames >= 3 && playTested) {
            if (glGetError() != GL_NO_ERROR || w <= 0 || h <= 0)
                return 3;
            std::vector<unsigned char> pixels(w * h * 3);
            glPixelStorei(GL_PACK_ALIGNMENT, 1);
            glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
            std::ofstream f(waterCheck?"studio-water.ppm":"studio-smoke.ppm", std::ios::binary);
            f << "P6\n" << w << " " << h << "\n255\n";
            for (int y = h - 1; y >= 0; y--)
                f.write(reinterpret_cast<char *>(pixels.data() + y * w * 3), w * 3);
            return f && glGetError() == GL_NO_ERROR ? 0 : 4;
        }
        glfwSwapBuffers(window);
    }
    if (valid(r))
        persist();
    return 0;
}
} // namespace
int main(int argc, char **argv) {
    dragCheck.enabled = argc == 2 && std::string_view(argv[1]) == "--drag-check";
    waterCheck=argc==2 && std::string_view(argv[1])=="--water-check";
    bool smoke = waterCheck || dragCheck.enabled || ((argc == 2 || argc == 3) && std::string_view(argv[1]) == "--smoke");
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
    const int status = run(smoke, window, argc==3?argv[2]:nullptr);
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return status;
}
