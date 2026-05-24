#include "gui.h"
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <string>
#include <cstring>

// ── helpers ──────────────────────────────────────────────────────────

static void sliderD(const char* label, double* v, double min, double max,
                     const char* fmt) {
    float w = ImGui::CalcItemWidth();
    ImGui::SetNextItemWidth(w * 0.62f);
    ImGui::SliderScalar(("##sl" + std::string(label)).c_str(),
                        ImGuiDataType_Double, v, &min, &max, fmt);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(w * 0.36f);
    ImGui::InputDouble(("##in" + std::string(label)).c_str(), v, 0.0, 0.0, fmt,
                       ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CharsScientific);
    ImGui::SameLine();
    ImGui::TextUnformatted(label);
    *v = std::clamp(*v, min, max);
}

static void sliderF(const char* label, float* v, float min, float max,
                     const char* fmt) {
    float w = ImGui::CalcItemWidth();
    ImGui::SetNextItemWidth(w * 0.62f);
    ImGui::SliderFloat(("##sl" + std::string(label)).c_str(), v, min, max, fmt);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(w * 0.36f);
    ImGui::InputFloat(("##in" + std::string(label)).c_str(), v, 0.0f, 0.0f, fmt,
                      ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CharsScientific);
    ImGui::SameLine();
    ImGui::TextUnformatted(label);
    *v = std::clamp(*v, min, max);
}

// World (AU) → screen (pixel) coordinate conversion
static void worldToScreen(const Camera& cam, float aspect,
                           int fbW, int fbH,
                           float wx, float wy,
                           float& sx, float& sy) {
    sx = (wx - cam.offset.x) * cam.zoom * static_cast<float>(fbH) * 0.5f
         + static_cast<float>(fbW) * 0.5f;
    sy = static_cast<float>(fbH) * 0.5f
         - (wy - cam.offset.y) * cam.zoom * static_cast<float>(fbH) * 0.5f;
}

static void fmtDouble(char* buf, size_t sz, double val) {
    double av = std::fabs(val);
    if (av == 0.0)                snprintf(buf, sz, "0");
    else if (av >= 1e10)          snprintf(buf, sz, "%.2e", val);
    else if (av >= 1e4)           snprintf(buf, sz, "%.1f", val);
    else if (av >= 1.0)           snprintf(buf, sz, "%.4f", val);
    else if (av >= 1e-4)          snprintf(buf, sz, "%.6f", val);
    else                          snprintf(buf, sz, "%.2e", val);
}

static void fmtDist(char* buf, size_t sz, double au) {
    double m = au * Constants::AU;
    if (m >= Constants::AU * 0.5)
        snprintf(buf, sz, "%.4f AU", au);
    else if (m >= 1000.0)
        snprintf(buf, sz, "%.2f km", m / 1000.0);
    else
        snprintf(buf, sz, "%.1f m", m);
}

static void fmtTimeScale(char* buf, size_t sz, double speed) {
    if (speed >= Constants::EARTH_YEAR)
        snprintf(buf, sz, "1 real s = %.2f years", speed / Constants::EARTH_YEAR);
    else if (speed >= Constants::DAY_S)
        snprintf(buf, sz, "1 real s = %.2f days", speed / Constants::DAY_S);
    else if (speed >= 3600.0)
        snprintf(buf, sz, "1 real s = %.2f h", speed / 3600.0);
    else if (speed >= 60.0)
        snprintf(buf, sz, "1 real s = %.2f min", speed / 60.0);
    else
        snprintf(buf, sz, "1 real s = %.2f s", speed);
}

// ── background presets ──────────────────────────────────────────────
static const char* kBgNames[] = {
    "Deep Space", "Nebula", "Cosmic Dust", "Blood Moon",
    "Emerald", "Twilight", "Midnight Blue"
};
static const glm::vec3 kBgColors[] = {
    {0.00f,0.00f,0.02f}, {0.02f,0.01f,0.04f}, {0.03f,0.02f,0.01f},
    {0.06f,0.00f,0.00f}, {0.00f,0.03f,0.01f}, {0.01f,0.01f,0.05f},
    {0.00f,0.00f,0.06f}
};

enum { kBgPresetCount = sizeof(kBgNames) / sizeof(kBgNames[0]) };

// ── Gui implementation ──────────────────────────────────────────────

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
    auto& s = ImGui::GetStyle();
    s.WindowRounding = 4; s.FrameRounding = 3; s.GrabRounding = 3;
    s.WindowBorderSize = 1; s.FrameBorderSize = 0;
    s.WindowMenuButtonPosition = ImGuiDir_None;

    ImVec4* c = ImGui::GetStyle().Colors;
    c[ImGuiCol_WindowBg]         = ImVec4(0.06f,0.06f,0.10f,0.94f);
    c[ImGuiCol_TitleBg]          = ImVec4(0.10f,0.12f,0.20f,1.0f);
    c[ImGuiCol_TitleBgActive]    = ImVec4(0.15f,0.18f,0.30f,1.0f);
    c[ImGuiCol_FrameBg]          = ImVec4(0.12f,0.14f,0.22f,1.0f);
    c[ImGuiCol_FrameBgHovered]   = ImVec4(0.20f,0.22f,0.35f,1.0f);
    c[ImGuiCol_FrameBgActive]    = ImVec4(0.25f,0.28f,0.42f,1.0f);
    c[ImGuiCol_Button]           = ImVec4(0.20f,0.30f,0.55f,1.0f);
    c[ImGuiCol_ButtonHovered]    = ImVec4(0.30f,0.45f,0.75f,1.0f);
    c[ImGuiCol_ButtonActive]     = ImVec4(0.15f,0.25f,0.45f,1.0f);
    c[ImGuiCol_Header]           = ImVec4(0.20f,0.30f,0.55f,0.6f);
    c[ImGuiCol_HeaderHovered]    = ImVec4(0.30f,0.45f,0.75f,0.8f);
    c[ImGuiCol_CheckMark]        = ImVec4(0.50f,0.75f,1.00f,1.0f);
    c[ImGuiCol_SliderGrab]       = ImVec4(0.40f,0.60f,0.90f,1.0f);
    c[ImGuiCol_SliderGrabActive] = ImVec4(0.60f,0.80f,1.00f,1.0f);
    c[ImGuiCol_Separator]        = ImVec4(0.30f,0.35f,0.50f,0.8f);
    c[ImGuiCol_Border]           = ImVec4(0.25f,0.30f,0.45f,1.0f);

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 130");
    initialized_ = true;
    return true;
}

void Gui::beginFrame() { ImGui_ImplOpenGL3_NewFrame(); ImGui_ImplGlfw_NewFrame(); ImGui::NewFrame(); }
void Gui::endFrame()   { ImGui::Render(); ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData()); }
bool Gui::wantsMouse()    const { return ImGui::GetIO().WantCaptureMouse; }
bool Gui::wantsKeyboard() const { return ImGui::GetIO().WantCaptureKeyboard; }

// ── draw() ───────────────────────────────────────────────────────────

int Gui::draw(Simulation& sim, Camera& cam, Renderer& renderer,
               TrailManager& trails, float aspect) {
    triggerScreenshot_ = false;
    triggerReset_ = false;
    triggerClearTrails_ = false;
    triggerFullscreen_ = false;
    triggerCameraReset_ = false;
    requestDeleteIdx_ = -1;

    drawMenuBar(sim, trails);

    if (showStarInspector_) drawStarInspector(sim, cam);

    if (showHelp_)          drawHelp();
    if (showSettings_)      drawSettings(sim, renderer, cam);

    drawAboutPopup();

    // ── HUD (bottom-right) ──
    ImGui::SetNextWindowPos(ImVec2(ImGui::GetIO().DisplaySize.x-10,
                                   ImGui::GetIO().DisplaySize.y-10),
                            ImGuiCond_Always, ImVec2(1,1));
    ImGui::SetNextWindowBgAlpha(0.45f);
    if (ImGui::Begin("##status", nullptr,
                     ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|
                     ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoMove|
                     ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::Text("Stars: %zu  FPS: %.0f", sim.stars().size(), ImGui::GetIO().Framerate);
        if (paused_) { ImGui::SameLine(); ImGui::TextColored(ImVec4(1,0.8f,0,1)," PAUSED"); }
        if (trackingEnabled_) { ImGui::SameLine(); ImGui::TextColored(ImVec4(0,1,0.6f,1)," TRACK"); }
    }
    ImGui::End();

    // ── Grid coordinate labels and scale bar ──
    int fbW = (int)ImGui::GetIO().DisplaySize.x;
    int fbH = (int)ImGui::GetIO().DisplaySize.y;
    if (showLabels_) drawGridLabels(cam, aspect, fbW, fbH);
    drawScaleBar(cam, fbW, fbH);

    return -1;
}

// ── Menu bar ─────────────────────────────────────────────────────────

void Gui::drawMenuBar(Simulation& sim, TrailManager& trails) {
    if (!ImGui::BeginMainMenuBar()) return;

    if (ImGui::BeginMenu("File")) {
        if (ImGui::MenuItem("Save Screenshot (PNG)", "F2")) triggerScreenshot_ = true;
        ImGui::Separator();
        if (ImGui::MenuItem(paused_?"Resume":"Pause","Space")) paused_=!paused_;
        if (ImGui::MenuItem("Reset","R"))                     triggerReset_=true;
        ImGui::Separator();
        if (ImGui::MenuItem("Exit","ESC"))
            glfwSetWindowShouldClose(glfwGetCurrentContext(), GLFW_TRUE);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Presets")) {
        if (ImGui::MenuItem("Binary Star")) {
            sim.presetBinary(&trails);
            showStarInspector_=false; trackingEnabled_=false;
        }
        if (ImGui::MenuItem("Solar System")) {
            sim.presetSolarSystem(&trails);
            showStarInspector_=false; trackingEnabled_=false;
        }
        if (ImGui::MenuItem("Ring (20)")) {
            sim.presetRing(20, &trails);
            showStarInspector_=false; trackingEnabled_=false;
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("View")) {
        ImGui::MenuItem("Star Inspector","I",&showStarInspector_);
        ImGui::MenuItem("Grid Lines","G",&showGrid_);
        ImGui::MenuItem("Coordinate Labels","N",&showLabels_);
        ImGui::Separator();
        if (ImGui::MenuItem("Fullscreen","F11")) triggerFullscreen_ = true;
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Settings")) {
        ImGui::MenuItem("Open Settings",nullptr,&showSettings_);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Help")) {
        if (ImGui::MenuItem("Controls && Features")) showHelp_=!showHelp_;
        if (ImGui::MenuItem("About")) showAboutPopup_=true;
        ImGui::EndMenu();
    }
    ImGui::EndMainMenuBar();
}

// ── Settings (CollapsingHeader) ─────────────────────────────────────

void Gui::drawSettings(Simulation& sim, Renderer& renderer, Camera& cam) {
    ImGui::SetNextWindowSize(ImVec2(420,400),ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Settings",&showSettings_))
        { ImGui::End(); return; }

    // Physics
    if (ImGui::CollapsingHeader("Physics", ImGuiTreeNodeFlags_DefaultOpen)) {
        double g = sim.getG();
        sliderD("Grav. Constant G", &g, 1e-15, 1e-5, "%.2e");
        sim.setG(g);
        if (ImGui::SmallButton("Restore##G")) sim.setG(Constants::G_SI);
        ImGui::SetItemTooltip("Reset G to real physical value (6.674e-11)");
    }

    // Display
    if (ImGui::CollapsingHeader("Display", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Checkbox("Grid Lines", &showGrid_);
        ImGui::Checkbox("Coordinate Labels", &showLabels_);
        sliderF("Trail Length",&trailLen_,0.05f,5,"%.2f");
        ImGui::SetItemTooltip("Seconds of trail visible.");
    }

    // Spawn Defaults
    if (ImGui::CollapsingHeader("Spawn Defaults")) {
        ImGui::TextUnformatted("Properties for stars created by left-click drag:");
        sliderD("Mass (kg)",&spawnMass_, 1e20, 1e40, "%.2e");
        ImGui::SetItemTooltip("Mass in kg. Default = Earth mass (5.97e24).");
        sliderD("Radius (m)",&spawnRadius_, 1e5, 1e16, "%.2e");
        ImGui::SetItemTooltip("Radius in m. Default = Earth radius (6.37e6).");
        sliderD("Drag Speed (m/s per AU)",&mouseSpeedFactor_, 0.0, 1e7, "%.1e");
        ImGui::SetItemTooltip("Velocity imparted per AU of drag distance.\n"
                              "30,000 m/s/AU = Earth orbital speed.\n"
                              "Drag 1 screen-width at zoom=1 → ~2 AU.");
        if (ImGui::SmallButton("Restore Earth defaults")) {
            spawnMass_ = Constants::EARTH_MASS;
            spawnRadius_ = Constants::EARTH_RADIUS;
        }
    }

    // Background
    if (ImGui::CollapsingHeader("Background")) {
        int prev = selBgPreset_;
        ImGui::Combo("Preset",&selBgPreset_,kBgNames,kBgPresetCount);
        if (selBgPreset_ != prev)
            renderer.setBackground(kBgColors[selBgPreset_]);
        float bg[3] = {renderer.background().r,renderer.background().g,renderer.background().b};
        if (ImGui::ColorEdit3("Custom",bg,ImGuiColorEditFlags_Float))
            renderer.setBackground(glm::vec3(bg[0],bg[1],bg[2]));
    }

    // Performance
    if (ImGui::CollapsingHeader("Performance")) {
        sliderF("Target FPS",&targetFps_,24,480,"%.0f");
        ImGui::SetItemTooltip("Frame rate cap.");
        sliderF("Sim Speed",&simSpeed_,0.0f,1e10f,"%.2e");
        ImGui::SetItemTooltip("Time multiplier. 1 = real-time, 86400 = 1 day/s.");
        sliderF("Pan Speed",&panSpeed_,0.1f,10.0f,"%.1f");
        ImGui::SetItemTooltip("Right-click drag camera speed multiplier.");
    }

    ImGui::Separator();
    if (ImGui::Button("Reset Camera",ImVec2(140,0))) triggerCameraReset_=true;
    ImGui::SameLine();
    if (ImGui::Button("Close",ImVec2(80,0))) showSettings_=false;

    ImGui::End();
}

// ── Star Inspector ───────────────────────────────────────────────────

void Gui::drawStarInspector(Simulation& sim, Camera& cam) {
    if (!showStarInspector_) return;
    ImGui::SetNextWindowSize(ImVec2(600,460),ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Star Inspector",&showStarInspector_))
        { ImGui::End(); return; }

    auto& stars = sim.stars();
    ImGui::Text("Total: %zu  Energy: %+.4e J",stars.size(),sim.energy());

    float fullH = ImGui::GetContentRegionAvail().y;
    static float splitRatio = 0.55f;
    float tabH = fullH * splitRatio;
    if (tabH < 80.0f) tabH = 80.0f;
    if (tabH > fullH - 190.0f) tabH = fullH - 190.0f;

    // ── Table ──
    ImGui::BeginChild("##tab",ImVec2(0,tabH),ImGuiChildFlags_Borders);
    if (ImGui::BeginTable("##st",9,
            ImGuiTableFlags_RowBg|ImGuiTableFlags_ScrollY|
            ImGuiTableFlags_Borders|ImGuiTableFlags_Resizable|
            ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("ID",ImGuiTableColumnFlags_WidthStretch,0);
        ImGui::TableSetupColumn("Pos X (AU)",ImGuiTableColumnFlags_WidthStretch,0);
        ImGui::TableSetupColumn("Pos Y (AU)",ImGuiTableColumnFlags_WidthStretch,0);
        ImGui::TableSetupColumn("Vx (km/s)",ImGuiTableColumnFlags_WidthStretch,0);
        ImGui::TableSetupColumn("Vy (km/s)",ImGuiTableColumnFlags_WidthStretch,0);
        ImGui::TableSetupColumn("|V| (km/s)",ImGuiTableColumnFlags_WidthStretch,0);
        ImGui::TableSetupColumn("Mass (kg)",ImGuiTableColumnFlags_WidthStretch,0);
        ImGui::TableSetupColumn("Radius (m)",ImGuiTableColumnFlags_WidthStretch,0);
        ImGui::TableSetupColumn("Dens.",ImGuiTableColumnFlags_WidthStretch,0);
        ImGui::TableHeadersRow();

        for (int i = 0; i < (int)stars.size(); ++i) {
            auto& s = stars[i];
            double spd = glm::length(s.vel);
            double px = s.pos.x / Constants::AU;
            double py = s.pos.y / Constants::AU;
            double vxk = s.vel.x / 1000.0, vyk = s.vel.y / 1000.0, spdk = spd / 1000.0;
            double dens = s.mass / (4.0/3.0*Constants::PI*s.radius*s.radius*s.radius);
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            if (ImGui::Selectable(std::to_string(s.id).c_str(),selectedStarIdx_==i,
                                  ImGuiSelectableFlags_SpanAllColumns))
                selectedStarIdx_ = i;
            ImGui::TableSetColumnIndex(1); ImGui::Text("%.4e",px);
            ImGui::TableSetColumnIndex(2); ImGui::Text("%.4e",py);
            ImGui::TableSetColumnIndex(3); ImGui::Text("%.4e",vxk);
            ImGui::TableSetColumnIndex(4); ImGui::Text("%.4e",vyk);
            ImGui::TableSetColumnIndex(5); ImGui::Text("%.4e",spdk);
            ImGui::TableSetColumnIndex(6); ImGui::Text("%.2e",s.mass);
            ImGui::TableSetColumnIndex(7); ImGui::Text("%.2e",s.radius);
            ImGui::TableSetColumnIndex(8); ImGui::Text("%.1f",dens);
        }
        ImGui::EndTable();
    }
    ImGui::EndChild();

    // ── Draggable splitter ──
    ImGui::Separator();
    ImGui::InvisibleButton("##inspSplit",ImVec2(-1,6));
    if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);
    if (ImGui::IsItemActive()) {
        float dy = ImGui::GetIO().MouseDelta.y;
        if (fullH > 0.0f) splitRatio += dy / fullH;
        if (splitRatio < 0.15f) splitRatio = 0.15f;
        if (splitRatio > 0.85f) splitRatio = 0.85f;
    }

    if (selectedStarIdx_ >= 0 && selectedStarIdx_ < (int)stars.size()) {
        ImGui::PushID("##editstarsection");
        auto& s = stars[selectedStarIdx_];
        double spd = glm::length(s.vel);
        ImGui::Separator();
        ImGui::Text("Star #%d (ID %d)  RGB (%.2f,%.2f,%.2f)",
                    selectedStarIdx_,s.id,s.color.r,s.color.g,s.color.b);

        // Editable properties
        static int lastPropSel = -1;
        static double editPosX = 0, editPosY = 0;
        static double editVelX = 0, editVelY = 0;
        static double editMass = 0, editRad = 0;
        if (selectedStarIdx_ != lastPropSel) {
            editPosX = s.pos.x; editPosY = s.pos.y;
            editVelX = s.vel.x; editVelY = s.vel.y;
            editMass = s.mass; editRad = s.radius;
            lastPropSel = selectedStarIdx_;
        }
        ImGui::TextUnformatted("Position (m):");
        ImGui::SetNextItemWidth(180); ImGui::InputDouble("X##posx",&editPosX,0,0,"%.2e",ImGuiInputTextFlags_CharsScientific);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(180); ImGui::InputDouble("Y##posy",&editPosY,0,0,"%.2e",ImGuiInputTextFlags_CharsScientific);
        ImGui::TextUnformatted("Velocity (m/s):");
        ImGui::SetNextItemWidth(180); ImGui::InputDouble("Vx##velx",&editVelX,0,0,"%.2e",ImGuiInputTextFlags_CharsScientific);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(180); ImGui::InputDouble("Vy##vely",&editVelY,0,0,"%.2e",ImGuiInputTextFlags_CharsScientific);
        ImGui::TextUnformatted("Mass & Radius:");
        ImGui::SetNextItemWidth(180); ImGui::InputDouble("Mass (kg)",&editMass,0,0,"%.2e",ImGuiInputTextFlags_CharsScientific);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(180); ImGui::InputDouble("Radius (m)",&editRad,0,0,"%.2e",ImGuiInputTextFlags_CharsScientific);
        if (ImGui::Button("Apply",ImVec2(80,0))) {
            s.pos.x = editPosX; s.pos.y = editPosY;
            s.vel.x = editVelX; s.vel.y = editVelY;
            s.mass = std::max(editMass, 1.0);
            s.radius = std::max(editRad, 1.0);
        }

        ImGui::Separator();
        if (ImGui::Button("Jump To",ImVec2(90,0))) {
            float physAU = static_cast<float>(s.radius * Constants::DISPLAY_SCALE);
            if (physAU < 1e-12f) physAU = 0.005f;
            float desiredZoom = 20.0f / (physAU * 720.0f); // ~10 px at 720p
            if (desiredZoom < 1.0f) desiredZoom = 1.0f;
            cam.offset = toDisplay(s.pos);
            cam.zoom = desiredZoom;
        }
        ImGui::SameLine();
        if (ImGui::Button(trackingEnabled_&&trackedStarIdx_==selectedStarIdx_
                          ?"Untrack":"Track",ImVec2(80,0))) {
            if (trackingEnabled_&&trackedStarIdx_==selectedStarIdx_)
                { trackingEnabled_=false; trackedStarIdx_=-1; }
            else {
                trackingEnabled_=true; trackedStarIdx_=selectedStarIdx_;
                // Auto-zoom to show star at ~10px
                float physAU = static_cast<float>(s.radius * Constants::DISPLAY_SCALE);
                if (physAU < 1e-12f) physAU = 0.005f;
                float desiredZoom = 20.0f / (physAU * 720.0f);
                if (desiredZoom < 1.0f) desiredZoom = 1.0f;
                cam.zoom = desiredZoom;
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Delete",ImVec2(70,0))) {
            requestDeleteIdx_ = selectedStarIdx_;
            selectedStarIdx_ = -1;
            trackingEnabled_=false; trackedStarIdx_=-1;
        }
        ImGui::PopID();
    } else if (!stars.empty()) {
        ImGui::Separator();
        ImGui::TextDisabled("Select a star in the table");
    }

    // ── Add Star section ───────────────────────────────────────────
    ImGui::Separator();
    if (ImGui::CollapsingHeader("Add Star", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::PushID("##addstarsection");
        static double addPosX = 0.0, addPosY = 0.0;
        static double addVelX = 0.0, addVelY = 0.0;
        static double addMass = Constants::EARTH_MASS;
        static double addRadius = Constants::EARTH_RADIUS;
        static int    addLastFilledIdx = -1;

        if (selectedStarIdx_ != addLastFilledIdx
            && selectedStarIdx_ >= 0 && selectedStarIdx_ < (int)stars.size()) {
            auto& sel = stars[selectedStarIdx_];
            addPosX = sel.pos.x; addPosY = sel.pos.y;
            addVelX = sel.vel.x; addVelY = sel.vel.y;
            addMass = sel.mass; addRadius = sel.radius;
            addLastFilledIdx = selectedStarIdx_;
        }

        ImGui::TextUnformatted("Position (m):");
        ImGui::SetNextItemWidth(180); ImGui::InputDouble("X##addposx",&addPosX,0,0,"%.2e",ImGuiInputTextFlags_CharsScientific);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(180); ImGui::InputDouble("Y##addposy",&addPosY,0,0,"%.2e",ImGuiInputTextFlags_CharsScientific);
        ImGui::TextUnformatted("Velocity (m/s):");
        ImGui::SetNextItemWidth(180); ImGui::InputDouble("Vx##addvelx",&addVelX,0,0,"%.2e",ImGuiInputTextFlags_CharsScientific);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(180); ImGui::InputDouble("Vy##addvely",&addVelY,0,0,"%.2e",ImGuiInputTextFlags_CharsScientific);
        ImGui::TextUnformatted("Mass & Radius:");
        ImGui::SetNextItemWidth(180); ImGui::InputDouble("Mass (kg)##addmass",&addMass,0,0,"%.2e",ImGuiInputTextFlags_CharsScientific);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(180); ImGui::InputDouble("Radius (m)##addrad",&addRadius,0,0,"%.2e",ImGuiInputTextFlags_CharsScientific);

        if (ImGui::Button("Add Star", ImVec2(100,0))) {
            double m = std::max(addMass, 1.0);
            double r = std::max(addRadius, 1.0);
            if (!sim.addStar(glm::dvec2(addPosX, addPosY),
                             glm::dvec2(addVelX, addVelY), m, r)) {
                addStatusMsg_ = "Cannot add — star limit reached";
                addStatusTimer_ = 3.0f;
            } else {
                addStatusMsg_ = "Star added";
                addStatusTimer_ = 1.5f;
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Reset to Earth defaults", ImVec2(170,0))) {
            addPosX = 0.0; addPosY = 0.0;
            addVelX = 0.0; addVelY = 0.0;
            addMass = Constants::EARTH_MASS;
            addRadius = Constants::EARTH_RADIUS;
        }
        if (addStatusTimer_ > 0.0f) {
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(0.5f,0.9f,0.5f,1.0f), "%s", addStatusMsg_.c_str());
            addStatusTimer_ -= ImGui::GetIO().DeltaTime;
        }
        ImGui::PopID();
    }

    ImGui::End();
}

// ── Grid coordinate labels (ImGui overlay) ──────────────────────────

void Gui::drawGridLabels(const Camera& cam, float aspect, int fbW, int fbH) {
    float left   = cam.offset.x - aspect / cam.zoom;
    float right  = cam.offset.x + aspect / cam.zoom;
    float bottom = cam.offset.y - 1.0f / cam.zoom;
    float top    = cam.offset.y + 1.0f / cam.zoom;

    // Same adaptive step as renderer grid
    float range = right - left;
    float step = 0.1f;
    const int target = 50;
    while (range / step > target) step *= 2.0f;
    while (range / step < target/2 && step > 1e-12f) step /= 2.0f;

    // Throttle label density: want labels ~150 px apart
    float labelPx = step * cam.zoom * fbH * 0.5f;
    float labelStep = step;
    if (labelPx < 120.0f) {
        int mult = (int)(150.0f / labelPx) + 1;
        int p2 = 1; while (p2 < mult) p2 *= 2;
        labelStep *= (float)p2;
    }

    auto* dl = ImGui::GetForegroundDrawList();
    ImU32 col = IM_COL32(120,140,230,200);
    char buf[48];

    // Compute scale bar reference length (same as drawScaleBar)
    double worldSpan = 200.0 * 2.0 / (cam.zoom * (double)fbH);
    double nice = worldSpan;
    double sc = std::pow(10.0, std::floor(std::log10(nice)));
    nice = std::floor(nice / sc) * sc;
    if (nice < sc * 0.1) nice = sc * 0.1;
    if (nice > worldSpan) nice /= 10.0;
    if (nice <= 0.0) nice = worldSpan * 0.5;
    float scaleRef = (float)nice; // reference unit: coordinate = position / scaleRef

    // X labels (bottom edge)
    float x0 = std::floor(left / labelStep) * labelStep;
    for (float x = x0; x <= right; x += labelStep) {
        if (std::fabs(x) < labelStep * 0.01f) continue;
        float fy = bottom;
        float sx, sy;
        worldToScreen(cam, aspect, fbW, fbH, x, fy, sx, sy);
        float ratio = x / scaleRef;
        snprintf(buf, sizeof(buf), "%.1f", ratio);
        dl->AddText(ImVec2(sx-16, sy-20), col, buf);
    }
    // Y labels (left edge)
    float y0 = std::floor(bottom / labelStep) * labelStep;
    for (float y = y0; y <= top; y += labelStep) {
        if (std::fabs(y) < labelStep * 0.01f) continue;
        float fx = left;
        float sx, sy;
        worldToScreen(cam, aspect, fbW, fbH, fx, y, sx, sy);
        float ratio = y / scaleRef;
        snprintf(buf, sizeof(buf), "%.1f", ratio);
        dl->AddText(ImVec2(sx+24, sy-8), col, buf);
    }
}

// ── Scale bar (ImGui overlay) ───────────────────────────────────────

void Gui::drawScaleBar(const Camera& cam, int fbW, int fbH) {
    auto* dl = ImGui::GetForegroundDrawList();
    int bx = 20, by = fbH - 60;
    int maxW = 200;

    // World span of maxW pixels at current zoom
    double worldSpan = (double)maxW * 2.0 / (cam.zoom * (double)fbH);
    double nice = worldSpan;
    double sc = std::pow(10.0, std::floor(std::log10(nice)));
    nice = std::floor(nice / sc) * sc;
    if (nice < sc * 0.1) nice = sc * 0.1;
    if (nice > worldSpan) nice /= 10.0;
    if (nice <= 0.0) nice = worldSpan * 0.5;

    int pw = (int)(nice * cam.zoom * fbH * 0.5);
    if (pw > maxW) pw = maxW;
    if (pw < 20) pw = 20;

    ImU32 lineCol = IM_COL32(200,200,200,200);
    dl->AddLine(ImVec2((float)bx,(float)by), ImVec2((float)(bx+pw),(float)by), lineCol);
    dl->AddLine(ImVec2((float)bx,(float)(by-5)), ImVec2((float)bx,(float)(by+5)), lineCol);
    dl->AddLine(ImVec2((float)(bx+pw),(float)(by-5)), ImVec2((float)(bx+pw),(float)(by+5)), lineCol);

    char buf[64];
    fmtDist(buf, sizeof(buf), nice);
    dl->AddText(ImVec2((float)bx, (float)(by-20)), lineCol, buf);

    // Time scale
    fmtTimeScale(buf, sizeof(buf), (double)simSpeed_);
    ImU32 timeCol = IM_COL32(180,200,255,180);
    dl->AddText(ImVec2((float)bx, (float)(by+10)), timeCol, buf);
}

// ── Help ────────────────────────────────────────────────────────────

void Gui::drawHelp() {
    ImGui::SetNextWindowSize(ImVec2(560,540),ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Controls && Features",&showHelp_,ImGuiWindowFlags_NoCollapse))
        { ImGui::End(); return; }

    if (ImGui::CollapsingHeader("Controls",ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::BulletText("Left-drag:   Launch star (drag from empty space)");
        ImGui::BulletText("Right-click: Open Star Inspector (on a star)");
        ImGui::BulletText("Right-drag:  Pan camera");
        ImGui::BulletText("Scroll:      Zoom in/out");
        ImGui::BulletText("Space:       Pause/Resume  |  R: Reset");
        ImGui::BulletText("G:           Grid  |  N: Labels  |  I: Inspector");
        ImGui::BulletText("U:           Stop tracking  |  F2: Screenshot");
        ImGui::BulletText("F11:         Fullscreen  |  ESC: Exit");
    }
    if (ImGui::CollapsingHeader("Settings",ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::BulletText("Physics: Gravitational constant G (SI), merge by volume.");
        ImGui::BulletText("Display: Star size, trail length, grid/labels toggles.");
        ImGui::BulletText("Spawn:   Default mass & radius for left-click stars.");
        ImGui::BulletText("Background: Preset colors or custom picker.");
        ImGui::BulletText("Perf:    Frame rate cap (FPS), simulation speed.");
    }
    if (ImGui::CollapsingHeader("Star Tracking")) {
        ImGui::BulletText("In Inspector (I), select a star -> \"Track\".");
        ImGui::BulletText("Camera keeps star within central 50%% of viewport.");
        ImGui::BulletText("Press U or \"Untrack\" to release.");
    }
    if (ImGui::CollapsingHeader("Physics Model")) {
        ImGui::TextWrapped("Newtonian N-body: F = G*m1*m2/r^2, SI units (m, kg, s).");
        ImGui::TextWrapped("Integrator: RK4 with substeps for stability.");
        ImGui::TextWrapped("Collisions: volume-conservative merge: R^3 = R1^3 + R2^3.");
        ImGui::TextWrapped("Star radius independent of mass (variable density).");
        ImGui::TextWrapped("Scale bar at bottom-left shows AU/km/m + time ratio.");
    }
    ImGui::End();
}

// ── About popup (simple dropdown) ────────────────────────────────────

void Gui::drawAboutPopup() {
    if (showAboutPopup_) {
        ImGui::OpenPopup("About##popup");
        showAboutPopup_ = false;
    }
    if (ImGui::BeginPopup("About##popup")) {
        ImGui::Text("Stars in Space v1.0");
        ImGui::Text("N-body gravity, RK4, real-world SI units.");
        ImGui::Separator();
        ImGui::TextUnformatted("https://github.com/primercoder/stars-on-space");
        ImGui::SameLine();
        if (ImGui::SmallButton("Copy")) ImGui::SetClipboardText("https://github.com/primercoder/stars-on-space");
        ImGui::EndPopup();
    }
}
