#include "gui.h"
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <string>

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
    style.WindowMenuButtonPosition = ImGuiDir_None;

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

// Slider with editable input on the right
static void sliderFloat(const char* label, float* v, float min, float max,
                        const char* format, float power = 1.0f) {
    float w = ImGui::CalcItemWidth();
    ImGui::SetNextItemWidth(w * 0.62f);
    ImGui::SliderFloat(("##sl" + std::string(label)).c_str(), v, min, max, format, power);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(w * 0.36f);
    ImGui::InputFloat(("##in" + std::string(label)).c_str(), v, 0.0f, 0.0f, format,
                      ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CharsScientific);
    ImGui::SameLine();
    ImGui::TextUnformatted(label);
    *v = std::clamp(*v, min, max);
}

int Gui::draw(Simulation& sim, Camera& cam, Renderer& renderer,
               TrailManager&, float, float) {
    triggerScreenshot_ = false;
    triggerReset_      = false;
    triggerClearTrails_ = false;
    triggerCameraReset_ = false;
    requestDeleteIdx_  = -1;

    drawMenuBar(sim);

    if (showStarInspector_)
        drawStarInspector(sim, cam);

    if (showHelp_)
        drawHelp();

    if (showSettings_)
        drawSettings(renderer);

    if (showSimWindow_)
        drawSimWindow(sim);

    drawAboutPopup();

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
        if (trackingEnabled_) { ImGui::SameLine(); ImGui::TextColored(ImVec4(0,1,0.6f,1), " TRACKING"); }
    }
    ImGui::End();

    return -1;
}

void Gui::drawMenuBar(Simulation& sim) {
    if (!ImGui::BeginMainMenuBar()) return;

    if (ImGui::BeginMenu("File")) {
        if (ImGui::MenuItem("Save Screenshot (PNG)", "F2")) triggerScreenshot_ = true;
        ImGui::Separator();
        if (ImGui::MenuItem(paused_ ? "Resume" : "Pause", "Space")) paused_ = !paused_;
        if (ImGui::MenuItem("Reset", "R"))                          triggerReset_ = true;
        ImGui::Separator();
        if (ImGui::MenuItem("Exit", "ESC"))
            glfwSetWindowShouldClose(glfwGetCurrentContext(), GLFW_TRUE);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Simulation")) {
        ImGui::MenuItem("Show Controls", nullptr, &showSimWindow_);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Presets")) {
        if (ImGui::MenuItem("Random (30)")) {
            sim.presetRandom(30); setClearTrails();
            showStarInspector_ = false; showSimWindow_ = false;
            trackingEnabled_ = false;
        }
        if (ImGui::MenuItem("Binary Star")) {
            sim.presetBinary(); setClearTrails();
            showStarInspector_ = false; showSimWindow_ = false;
            trackingEnabled_ = false;
        }
        if (ImGui::MenuItem("Solar System")) {
            sim.presetSolarSystem(); setClearTrails();
            showStarInspector_ = false; showSimWindow_ = false;
            trackingEnabled_ = false;
        }
        if (ImGui::MenuItem("Ring (20)")) {
            sim.presetRing(20); setClearTrails();
            showStarInspector_ = false; showSimWindow_ = false;
            trackingEnabled_ = false;
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("View")) {
        ImGui::MenuItem("Star Inspector", "I", &showStarInspector_);
        ImGui::MenuItem("Grid", "G", &showGrid_);
        ImGui::Separator();
        ImGui::MenuItem("Settings", nullptr, &showSettings_);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Help")) {
        if (ImGui::MenuItem("Controls && Features")) showHelp_ = !showHelp_;
        if (ImGui::MenuItem("About")) showAboutPopup_ = true;
        ImGui::EndMenu();
    }

    ImGui::EndMainMenuBar();
}

// --- About popup (rendered outside menu bar) ---

void Gui::drawAboutPopup() {
    if (!showAboutPopup_) return;
    ImGui::OpenPopup("About Stars in Space");
    showAboutPopup_ = false;

    if (ImGui::BeginPopupModal("About Stars in Space", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Stars in Space v1.0");
        ImGui::Separator();
        ImGui::TextWrapped("N-body gravity simulation with real-time OpenGL rendering.");
        ImGui::TextWrapped("Newtonian physics + RK4 integration + trail visualization.");
        ImGui::TextWrapped("Star tracking, collision merging, configurable settings.");
        ImGui::Separator();
        ImGui::TextWrapped("GitHub: https://github.com/primercoder/stars-on-space");
        ImGui::Separator();
        if (ImGui::Button("Close", ImVec2(120, 0)))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

// --- Simulation standalone window ---

void Gui::drawSimWindow(Simulation& sim) {
    if (!ImGui::Begin("Simulation Controls", &showSimWindow_, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::End();
        return;
    }

    ImGui::SeparatorText("Physics");
    sliderFloat("Sim Speed", &simSpeed_, 0.0f, 10.0f, "%.2f");
    ImGui::SetItemTooltip("Simulation speed. 0 = paused, 1 = real-time.");

    float g = sim.getG();
    sliderFloat("Gravity G", &g, 0.001f, 1.0f, "%.3f");
    sim.setG(g);
    ImGui::SetItemTooltip("Gravitational constant. Higher = stronger pull.");

    ImGui::SeparatorText("Camera");
    sliderFloat("Pan Speed", &panSpeed_, 0.1f, 10.0f, "%.1f");
    ImGui::SetItemTooltip("Right-drag panning sensitivity.");

    ImGui::End();
}

// --- Star Inspector ---

void Gui::drawStarInspector(Simulation& sim, Camera& cam) {
    if (!showStarInspector_) return;
    ImGui::SetNextWindowSize(ImVec2(560, 460), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Star Inspector", &showStarInspector_)) {
        ImGui::End();
        return;
    }

    auto& stars = sim.stars();
    ImGui::Text("Total: %zu stars  |  Energy: %+.4f", stars.size(), sim.energy());

    float tableHeight = ImGui::GetContentRegionAvail().y - 140;
    if (tableHeight < 100) tableHeight = 100;

    ImGui::BeginChild("##table", ImVec2(0, tableHeight), true);
    if (ImGui::BeginTable("##stars", 8,
            ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY |
            ImGuiTableFlags_Borders | ImGuiTableFlags_Resizable)) {
        ImGui::TableSetupColumn("ID");
        ImGui::TableSetupColumn("Pos X");
        ImGui::TableSetupColumn("Pos Y");
        ImGui::TableSetupColumn("Vx");
        ImGui::TableSetupColumn("Vy");
        ImGui::TableSetupColumn("|V|");
        ImGui::TableSetupColumn("Mass");
        ImGui::TableSetupColumn("Radius");
        ImGui::TableHeadersRow();

        for (int i = 0; i < (int)stars.size(); ++i) {
            auto& s = stars[i];
            float speed = glm::length(s.vel);
            float rad = Simulation::physicalRadius(s.mass);
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            if (ImGui::Selectable(std::to_string(s.id).c_str(), selectedStarIdx_ == i,
                                  ImGuiSelectableFlags_SpanAllColumns)) {
                selectedStarIdx_ = i;
            }
            ImGui::TableSetColumnIndex(1); ImGui::Text("%.4f", s.pos.x);
            ImGui::TableSetColumnIndex(2); ImGui::Text("%.4f", s.pos.y);
            ImGui::TableSetColumnIndex(3); ImGui::Text("%.4f", s.vel.x);
            ImGui::TableSetColumnIndex(4); ImGui::Text("%.4f", s.vel.y);
            ImGui::TableSetColumnIndex(5); ImGui::Text("%.4f", speed);
            ImGui::TableSetColumnIndex(6); ImGui::Text("%.2f", s.mass);
            ImGui::TableSetColumnIndex(7); ImGui::Text("%.4f", rad);
        }
        ImGui::EndTable();
    }
    ImGui::EndChild();

    if (selectedStarIdx_ >= 0 && selectedStarIdx_ < (int)stars.size()) {
        auto& s = stars[selectedStarIdx_];
        float speed = glm::length(s.vel);
        ImGui::Separator();
        ImGui::Text("Star #%d (ID %d)  RGB: (%.2f,%.2f,%.2f)",
                    selectedStarIdx_, s.id, s.color.r, s.color.g, s.color.b);
        ImGui::Text("Pos: (%.4f, %.4f)  Vel: (%.4f, %.4f)  |V|: %.4f  Mass: %.2f",
                    s.pos.x, s.pos.y, s.vel.x, s.vel.y, speed, s.mass);

        if (ImGui::Button("Jump To", ImVec2(90, 0)))
            cam.jumpTo(s.pos);

        ImGui::SameLine();
        if (ImGui::Button(trackingEnabled_ && trackedStarIdx_ == selectedStarIdx_
                          ? "Untrack" : "Track", ImVec2(80, 0))) {
            if (trackingEnabled_ && trackedStarIdx_ == selectedStarIdx_) {
                trackingEnabled_ = false; trackedStarIdx_ = -1;
            } else {
                trackingEnabled_ = true; trackedStarIdx_ = selectedStarIdx_;
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Delete", ImVec2(70, 0))) {
            requestDeleteIdx_ = selectedStarIdx_;
            selectedStarIdx_ = -1;
            if (trackingEnabled_ && trackedStarIdx_ == selectedStarIdx_) {
                trackingEnabled_ = false; trackedStarIdx_ = -1;
            }
        }
        ImGui::SetItemTooltip("Remove this star from the simulation.");

        ImGui::SameLine();
        ImGui::SetNextItemWidth(80);
        static int lastSelected = -1;
        static float newMass = 1.0f;
        if (selectedStarIdx_ != lastSelected) {
            newMass = stars[selectedStarIdx_].mass;
            lastSelected = selectedStarIdx_;
        }
        ImGui::InputFloat("Mass", &newMass, 0.1f, 1.0f, "%.2f");
        ImGui::SameLine();
        if (ImGui::Button("Set", ImVec2(50, 0)))
            s.mass = std::max(newMass, 0.01f);
    } else if (!stars.empty()) {
        ImGui::Separator();
        ImGui::TextDisabled("Select a star in the table above");
    }

    ImGui::End();
}

// --- Settings ---

static const char* bgNames[] = {
    "Deep Space", "Nebula", "Cosmic Dust", "Blood Moon", "Emerald", "Twilight"
};
static const glm::vec3 bgPresets[] = {
    {0.00f, 0.00f, 0.02f},
    {0.02f, 0.01f, 0.04f},
    {0.03f, 0.02f, 0.01f},
    {0.06f, 0.00f, 0.00f},
    {0.00f, 0.03f, 0.01f},
    {0.01f, 0.01f, 0.05f},
};

void Gui::drawSettings(Renderer& renderer) {
    if (!ImGui::Begin("Settings", &showSettings_, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::End();
        return;
    }

    ImGui::SeparatorText("Display");
    ImGui::Checkbox("Show Grid", &showGrid_);
    sliderFloat("Grid Step", &gridStep_, 0.01f, 1.0f, "%.2f");
    ImGui::SetItemTooltip("Base grid spacing. Adaptive: auto-adjusts when too dense/sparse.");
    sliderFloat("Star Size", &pointSize_, 2.0f, 64.0f, "%.0f");
    ImGui::SetItemTooltip("Base pixel size. Scaled by mass^(1/3) and zoom.");
    sliderFloat("Trail Length", &trailLen_, 0.05f, 5.0f, "%.2f");
    ImGui::SetItemTooltip("Seconds of trail visible.");

    ImGui::SeparatorText("Background");
    ImGui::TextUnformatted("Presets:");
    ImGui::Indent(8);
    for (int i = 0; i < IM_ARRAYSIZE(bgNames); ++i) {
        if (i > 0) ImGui::SameLine();
        ImVec4 col(bgPresets[i].r, bgPresets[i].g, bgPresets[i].b, 1.0f);
        ImGui::PushStyleColor(ImGuiCol_Button, col);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, col);
        if (ImGui::Button(bgNames[i])) {
            renderer.setBackground(bgPresets[i]);
        }
        ImGui::PopStyleColor(2);
    }
    ImGui::Unindent(8);

    float bg[3] = {renderer.background().r, renderer.background().g, renderer.background().b};
    if (ImGui::ColorEdit3("Custom", bg, ImGuiColorEditFlags_Float))
        renderer.setBackground(glm::vec3(bg[0], bg[1], bg[2]));

    ImGui::SeparatorText("Performance");
    sliderFloat("Target FPS", &targetFps_, 24.0f, 480.0f, "%.0f");
    ImGui::SetItemTooltip("Frame rate cap. Higher = smoother, more CPU/GPU.");

    ImGui::Separator();
    if (ImGui::Button("Reset Camera", ImVec2(140, 0)))
        triggerCameraReset_ = true;
    ImGui::SameLine();
    if (ImGui::Button("Close", ImVec2(80, 0))) showSettings_ = false;

    ImGui::End();
}

// --- Help ---

void Gui::drawHelp() {
    ImGui::SetNextWindowSize(ImVec2(540, 520), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Controls & Features", &showHelp_, ImGuiWindowFlags_NoCollapse)) {
        ImGui::End();
        return;
    }

    if (ImGui::CollapsingHeader("Controls", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::BulletText("Left-drag:     Launch star (direction & speed = mouse throw)");
        ImGui::BulletText("  (click on empty space only)");
        ImGui::BulletText("Right-drag:    Pan camera");
        ImGui::BulletText("  (click on star = open Star Inspector)");
        ImGui::BulletText("Scroll:        Zoom in/out");
        ImGui::BulletText("Space:         Pause/Resume");
        ImGui::BulletText("R:             Reset simulation");
        ImGui::BulletText("G:             Toggle grid");
        ImGui::BulletText("I:             Toggle Star Inspector");
        ImGui::BulletText("U:             Stop star tracking");
        ImGui::BulletText("F2:            Save screenshot (PNG)");
        ImGui::BulletText("F11:           Toggle fullscreen");
        ImGui::BulletText("ESC:           Exit");
    }

    if (ImGui::CollapsingHeader("Simulation Controls", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::BulletText("Sim Speed:  Time multiplier. 0 = paused, 1 = real-time.");
        ImGui::BulletText("Gravity G:  Gravitational strength. Higher = stronger pull.");
        ImGui::BulletText("Pan Speed:  Right-drag camera sensitivity.");
    }

    if (ImGui::CollapsingHeader("Settings")) {
        ImGui::BulletText("Grid:       Coordinate overlay.");
        ImGui::BulletText("Grid Step:  Base spacing. Adaptive: auto-doubles if too dense.");
        ImGui::BulletText("Star Size:  Base pixel size. Scales with mass and zoom.");
        ImGui::BulletText("Trail Len:  Trail duration in seconds.");
        ImGui::BulletText("Background: Preset colors + custom color picker.");
        ImGui::BulletText("Target FPS: Frame rate cap. Higher = smoother, more GPU.");
        ImGui::BulletText("Merge is automatic based on 3D volume overlap.");
    }

    if (ImGui::CollapsingHeader("Star Tracking")) {
        ImGui::BulletText("In Star Inspector (I), select a star and click \"Track\".");
        ImGui::BulletText("Camera keeps star within central 50%% of the viewport.");
        ImGui::BulletText("Press U or click \"Untrack\" to stop tracking.");
        ImGui::BulletText("Only one star at a time.");
    }

    if (ImGui::CollapsingHeader("Presets")) {
        ImGui::BulletText("Random:        N random stars with random velocities.");
        ImGui::BulletText("Binary Star:   Two equal-mass stars in mutual circular orbit.");
        ImGui::BulletText("Solar System:  Sun (mass=50) + 5 planets in circular orbits.");
        ImGui::BulletText("Ring (20):     20 stars uniformly on a circular ring.");
    }

    if (ImGui::CollapsingHeader("Physics Model")) {
        ImGui::TextWrapped("Newtonian N-body: F = G * m1 * m2 / r^2 between every pair.");
        ImGui::TextWrapped("Integrator: 4th-order Runge-Kutta (RK4) with substeps.");
        ImGui::TextWrapped("Collisions: inelastic merge. Radius = R0 * M^(1/3) (3D volume).");
        ImGui::TextWrapped("Mercury-style trail rendering with age-based fade.");
    }

    ImGui::End();
}

void Gui::drawDisplayControls(Renderer& renderer, Camera& cam) {
    (void)renderer; (void)cam;
}
