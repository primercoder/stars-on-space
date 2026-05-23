#pragma once
#include <GLFW/glfw3.h>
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
             TrailManager& trails, float aspect, float frameDt);

    bool wantsMouse() const;
    bool wantsKeyboard() const;

    float simSpeed()  const { return simSpeed_; }
    bool  showGrid()  const { return showGrid_; }
    float gridStep()  const { return gridStep_; }
    float pointSize() const { return pointSize_; }
    float trailLen()  const { return trailLen_; }
    bool  paused()    const { return paused_; }
    float panSpeed()  const { return panSpeed_; }
    float targetFps() const { return targetFps_; }

    void togglePause() { paused_ = !paused_; }
    void toggleGrid()  { showGrid_ = !showGrid_; }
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

    bool  trackingEnabled() const { return trackingEnabled_; }
    int   trackedStarIdx() const { return trackedStarIdx_; }
    void  disableTracking() { trackingEnabled_ = false; trackedStarIdx_ = -1; }

    int   getDeleteRequest() const { return requestDeleteIdx_; }
    void  clearDeleteRequest() { requestDeleteIdx_ = -1; }

private:
    bool initialized_ = false;

    float simSpeed_   = 1.0f;
    bool  showGrid_   = false;
    float gridStep_   = 0.1f;
    float pointSize_  = Config::POINT_SIZE;
    float trailLen_   = Config::TRAIL_MAX_AGE;
    bool  paused_     = false;
    float panSpeed_   = Config::DEFAULT_PAN_SPEED;
    float targetFps_  = Config::DEFAULT_TARGET_FPS;

    bool triggerScreenshot_ = false;
    bool triggerReset_      = false;
    bool triggerClearTrails_ = false;
    bool triggerCameraReset_ = false;

    bool showStarInspector_ = false;
    int  selectedStarIdx_   = -1;
    int  requestDeleteIdx_  = -1;

    bool showHelp_      = false;
    bool showSettings_  = false;
    bool showSimWindow_ = false;
    bool showAboutPopup_ = false;

    bool trackingEnabled_  = false;
    int  trackedStarIdx_   = -1;

    void drawMenuBar(Simulation& sim);
    void drawStarInspector(Simulation& sim, Camera& cam);
    void drawDisplayControls(Renderer& renderer, Camera& cam);
    void drawHelp();
    void drawAboutPopup();
    void drawSettings(Renderer& renderer);
    void drawSimWindow(Simulation& sim);
};
