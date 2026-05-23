#include "gui.h"
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <cstdio>
#include <cmath>

Gui::Gui() : initialized_(false) {}
Gui::~Gui() {
    if (initialized_) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }
}

bool Gui::init(GLFWwindow* window) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGui::StyleColorsDark();
    auto& style = ImGui::GetStyle();
    style.WindowRounding    = 4.0f;
    style.FrameRounding     = 3.0f;
    style.GrabRounding      = 3.0f;
    style.WindowBorderSize  = 1.0f;
    style.FrameBorderSize   = 0.0f;

    ImVec4* c = ImGui::GetStyle().Colors;
    c[ImGuiCol_WindowBg]          = ImVec4(0.06f, 0.06f, 0.10f, 0.94f);
    c[ImGuiCol_TitleBg]           = ImVec4(0.10f, 0.12f, 0.20f, 1.0f);
    c[ImGuiCol_TitleBgActive]     = ImVec4(0.15f, 0.18f, 0.30f, 1.0f);
    c[ImGuiCol_FrameBg]           = ImVec4(0.12f, 0.14f, 0.22f, 1.0f);
    c[ImGuiCol_FrameBgHovered]    = ImVec4(0.20f, 0.22f, 0.35f, 1.0f);
    c[ImGuiCol_FrameBgActive]     = ImVec4(0.25f, 0.28f, 0.42f, 1.0f);
    c[ImGuiCol_Button]            = ImVec4(0.20f, 0.30f, 0.55f, 1.0f);
    c[ImGuiCol_ButtonHovered]     = ImVec4(0.30f, 0.45f, 0.75f, 1.0f);
    c[ImGuiCol_ButtonActive]      = ImVec4(0.15f, 0.25f, 0.45f, 1.0f);
    c[ImGuiCol_Header]            = ImVec4(0.20f, 0.30f, 0.55f, 0.6f);
    c[ImGuiCol_HeaderHovered]     = ImVec4(0.30f, 0.45f, 0.75f, 0.8f);
    c[ImGuiCol_CheckMark]         = ImVec4(0.50f, 0.75f, 1.00f, 1.0f);
    c[ImGuiCol_SliderGrab]        = ImVec4(0.40f, 0.60f, 0.90f, 1.0f);
    c[ImGuiCol_SliderGrabActive]  = ImVec4(0.60f, 0.80f, 1.00f, 1.0f);
    c[ImGuiCol_Separator]         = ImVec4(0.30f, 0.35f, 0.50f, 0.8f);
    c[ImGuiCol_Border]            = ImVec4(0.25f, 0.30f, 0.45f, 1.0f);

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 130");
    initialized_ = true;
    return true;
}

void Gui::beginFrame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void Gui::endFrame() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

bool Gui::wantsMouse() const    { return ImGui::GetIO().WantCaptureMouse; }
bool Gui::wantsKeyboard() const { return ImGui::GetIO().WantCaptureKeyboard; }

int Gui::draw(Simulation& sim, Camera& cam, Renderer& renderer,
               TrailManager&, float) {
    triggerScreenshot_ = false;
    triggerReset_      = false;

    drawMenuBar(sim);

    if (showStarInspector_)
        drawStarInspector(sim, cam);

    // Bottom-right HUD
    ImGui::SetNextWindowPos(
        ImVec2(ImGui::GetIO().DisplaySize.x - 10, ImGui::GetIO().DisplaySize.y - 10),
        ImGuiCond_Always, ImVec2(1.0f, 1.0f));
    ImGui::SetNextWindowBgAlpha(0.45f);
    if (ImGui::Begin("##status", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::Text("Stars: %zu  FPS: %.0f", sim.stars().size(), ImGui::GetIO().Framerate);
        if (paused_) { ImGui::SameLine(); ImGui::TextColored(ImVec4(1,0.8f,0,1), " PAUSED"); }
    }
    ImGui::End();

    return -1;
}

void Gui::drawMenuBar(Simulation& sim) {
    if (!ImGui::BeginMainMenuBar()) return;

    if (ImGui::BeginMenu("File")) {
        if (ImGui::MenuItem("Save Screenshot", "F2"))         triggerScreenshot_ = true;
        ImGui::Separator();
        if (ImGui::MenuItem(paused_ ? "Resume" : "Pause", "Space")) paused_ = !paused_;
        if (ImGui::MenuItem("Reset", "R"))                          triggerReset_ = true;
        ImGui::Separator();
        if (ImGui::MenuItem("Exit", "ESC"))
            glfwSetWindowShouldClose(glfwGetCurrentContext(), GLFW_TRUE);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Simulation")) {
        drawSimControls(sim);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Presets")) {
        if (ImGui::MenuItem("Random (30)",       "Ctrl+1")) sim.presetRandom(30);
        if (ImGui::MenuItem("Binary Star",       "Ctrl+2")) sim.presetBinary();
        if (ImGui::MenuItem("Solar System",      "Ctrl+3")) sim.presetSolarSystem();
        if (ImGui::MenuItem("Galaxy Spiral (100)","Ctrl+4")) sim.presetGalaxy(100);
        if (ImGui::MenuItem("Ring (20)",          "Ctrl+5")) sim.presetRing(20);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("View")) {
        ImGui::MenuItem("Star Inspector", nullptr, &showStarInspector_);
        ImGui::MenuItem("Grid", "G", &showGrid_);
        ImGui::EndMenu();
    }

    ImGui::EndMainMenuBar();
}

void Gui::drawSimControls(Simulation& sim) {
    // Spawner: inline in menu
    static float spawnMass  = 1.0f;
    static int   spawnCount = 5;

    ImGui::Text("Spawn:");
    ImGui::SliderFloat("Mass", &spawnMass, 0.1f, 10.0f, "%.1f");
    ImGui::SliderInt("Count", &spawnCount, 1, 100);
    if (ImGui::MenuItem("Spawn at Center")) {
        std::mt19937 rng((std::random_device{}()));
        std::uniform_real_distribution<float> d(-0.3f, 0.3f);
        for (int i = 0; i < spawnCount; ++i)
            sim.addStar(glm::vec2(d(rng), d(rng)), glm::vec2(0.0f), spawnMass);
    }

    ImGui::Separator();
    ImGui::Text("Physics:");
    ImGui::SliderFloat("Speed", &simSpeed_, 0.0f, 5.0f, "%.2fx");
    float g = sim.getG();
    if (ImGui::SliderFloat("Gravity", &g, 0.001f, 1.0f, "%.3f"))
        sim.setG(g);
    float md = sim.getMergeDistance();
    if (ImGui::SliderFloat("Merge Dist", &md, 0.001f, 0.2f, "%.3f"))
        sim.setMergeDistance(md);
}

void Gui::drawStarInspector(Simulation& sim, Camera& cam) {
    ImGui::SetNextWindowSize(ImVec2(480, 400), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Star Inspector", &showStarInspector_)) {
        ImGui::End();
        return;
    }

    auto& stars = sim.stars();
    ImGui::Text("Total: %zu stars  |  Energy: %+.4f", stars.size(), sim.energy());

    // Table
    ImGui::BeginChild("##table", ImVec2(0, 220), true);
    if (ImGui::BeginTable("##stars", 6,
            ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY |
            ImGuiTableFlags_Borders | ImGuiTableFlags_Resizable)) {
        ImGui::TableSetupColumn("#");
        ImGui::TableSetupColumn("Pos X");
        ImGui::TableSetupColumn("Pos Y");
        ImGui::TableSetupColumn("Vx");
        ImGui::TableSetupColumn("Vy");
        ImGui::TableSetupColumn("Mass");
        ImGui::TableHeadersRow();

        for (int i = 0; i < (int)stars.size(); ++i) {
            auto& s = stars[i];
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            if (ImGui::Selectable(std::to_string(i).c_str(), selectedStarIdx_ == i,
                                  ImGuiSelectableFlags_SpanAllColumns)) {
                selectedStarIdx_ = i;
            }
            ImGui::TableSetColumnIndex(1);
            ImGui::Text("%.4f", s.pos.x);
            ImGui::TableSetColumnIndex(2);
            ImGui::Text("%.4f", s.pos.y);
            ImGui::TableSetColumnIndex(3);
            ImGui::Text("%.4f", s.vel.x);
            ImGui::TableSetColumnIndex(4);
            ImGui::Text("%.4f", s.vel.y);
            ImGui::TableSetColumnIndex(5);
            ImGui::Text("%.2f", s.mass);
        }
        ImGui::EndTable();
    }
    ImGui::EndChild();

    // Selected star detail
    if (selectedStarIdx_ >= 0 && selectedStarIdx_ < (int)stars.size()) {
        auto& s = stars[selectedStarIdx_];
        float speed = glm::length(s.vel);
        ImGui::Separator();
        ImGui::Text("Selected: Star #%d", selectedStarIdx_);

        ImGui::Text("Position:  (%+.4f, %+.4f)", s.pos.x, s.pos.y);
        ImGui::Text("Velocity:  (%+.4f, %+.4f)  |v|=%.4f", s.vel.x, s.vel.y, speed);
        ImGui::Text("Mass:      %.2f", s.mass);

        if (ImGui::Button("Jump To", ImVec2(100, 0)))
            cam.jumpTo(s.pos);

        // Edit
        ImGui::SameLine();
        static float newMass = 1.0f;
        ImGui::SetNextItemWidth(80);
        ImGui::InputFloat("New Mass", &newMass, 0.1f, 1.0f, "%.2f");
        ImGui::SameLine();
        if (ImGui::Button("Set")) {
            s.mass = newMass;
        }
    } else if (!stars.empty()) {
        ImGui::Separator();
        ImGui::TextDisabled("Select a star in the table above");
    }

    ImGui::End();
}

void Gui::drawDisplayControls(Renderer& renderer, Camera& cam) {
    (void)cam;
    ImGui::MenuItem("Grid", "G", &showGrid_);
    ImGui::Text("Point Size");  ImGui::SliderFloat("##ps", &pointSize_, 2.0f, 64.0f, "%.0f");
    ImGui::Text("Trail Length"); ImGui::SliderFloat("##tl", &trailLen_, 0.05f, 3.0f, "%.2f");
    float ga = renderer.glowAlpha();
    if (ImGui::SliderFloat("Trail Glow", &ga, 0.0f, 1.0f, "%.2f"))
        renderer.setGlowAlpha(ga);
    ImGui::Text("Background");
    float bg[3] = {renderer.background().r, renderer.background().g, renderer.background().b};
    if (ImGui::ColorEdit3("##bg", bg, ImGuiColorEditFlags_Float))
        renderer.setBackground(glm::vec3(bg[0], bg[1], bg[2]));
}
