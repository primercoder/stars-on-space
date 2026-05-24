#pragma once
#include <GLFW/glfw3.h>
#include <string>
#include "simulation.h"
#include "camera.h"
#include "trail.h"
#include "renderer.h"

class Gui {
public:
    Gui();
    ~Gui();

    bool init(GLFWwindow* window);
    void beginFrame();
    void endFrame();

    int draw(Simulation& sim, Camera& cam, Renderer& renderer,
             TrailManager& trails, float aspect);

    bool wantsMouse() const;
    bool wantsKeyboard() const;

    float simSpeed()  const { return simSpeed_; }
    bool  showGrid()  const { return showGrid_; }
    bool  showLabels() const { return showLabels_; }
    float pointSize() const { return pointSize_; }
    float trailLen()  const { return trailLen_; }
    bool  paused()    const { return paused_; }
    float panSpeed()     const { return panSpeed_; }
    float targetFps()    const { return targetFps_; }
    double spawnMass()   const { return spawnMass_; }
    double spawnRadius() const { return spawnRadius_; }
    double mouseSpeedFactor() const { return mouseSpeedFactor_; }

    void togglePause() { paused_ = !paused_; }
    void toggleGrid()  { showGrid_ = !showGrid_; }
    void toggleLabels() { showLabels_ = !showLabels_; }
    void toggleStarInspector() { showStarInspector_ = !showStarInspector_; }
    void showInspector() { showStarInspector_ = true; }
    void selectStar(int idx) { selectedStarIdx_ = idx; }

    bool wantsScreenshot() const { return triggerScreenshot_; }
    void clearScreenshot()       { triggerScreenshot_ = false; }
    bool wantsReset() const { return triggerReset_; }
    void clearReset()        { triggerReset_ = false; }
    bool wantsCameraReset() const { return triggerCameraReset_; }
    void clearCameraReset()       { triggerCameraReset_ = false; }
    bool wantsClearTrails() const { return triggerClearTrails_; }
    void clearClearTrails()       { triggerClearTrails_ = false; }
    void setClearTrails()         { triggerClearTrails_ = true; }

    bool wantsFullscreen() const { return triggerFullscreen_; }
    void clearFullscreen()       { triggerFullscreen_ = false; }

    bool  trackingEnabled() const { return trackingEnabled_; }
    int   trackedStarIdx() const { return trackedStarIdx_; }
    void  disableTracking() { trackingEnabled_ = false; trackedStarIdx_ = -1; }

    int   getDeleteRequest() const { return requestDeleteIdx_; }
    void  clearDeleteRequest() { requestDeleteIdx_ = -1; }

private:
    bool initialized_ = false;

    float simSpeed_     = 1.0f;
    bool  showGrid_     = false;
    bool  showLabels_   = false;
    float pointSize_    = Config::POINT_SIZE;
    float trailLen_     = Config::TRAIL_MAX_AGE;
    bool  paused_       = false;
    float panSpeed_     = Config::DEFAULT_PAN_SPEED;
    float targetFps_    = Config::DEFAULT_TARGET_FPS;
    double spawnMass_   = Config::SPAWN_MASS;
    double spawnRadius_ = Config::SPAWN_RADIUS;
    double mouseSpeedFactor_ = 30000.0; // m/s per AU of drag distance

    bool triggerScreenshot_ = false;
    bool triggerReset_      = false;
    bool triggerClearTrails_ = false;
    bool triggerFullscreen_  = false;
    bool triggerCameraReset_ = false;

    bool showStarInspector_ = false;
    int  selectedStarIdx_   = -1;
    int  requestDeleteIdx_  = -1;

    bool showHelp_      = false;
    bool showSettings_  = false;
    bool showAboutPopup_ = false;

    bool trackingEnabled_  = false;
    int  trackedStarIdx_   = -1;

    int  selBgPreset_ = 0;

    std::string addStatusMsg_;
    float addStatusTimer_ = 0.0f;

    void drawMenuBar(Simulation& sim, TrailManager& trails);
    void drawStarInspector(Simulation& sim, Camera& cam);
    void drawHelp();
    void drawAboutPopup();
    void drawSettings(Simulation& sim, Renderer& renderer, Camera& cam);
    void drawGridLabels(const Camera& cam, float aspect, int fbW, int fbH);
    void drawScaleBar(const Camera& cam, int fbW, int fbH);
};
