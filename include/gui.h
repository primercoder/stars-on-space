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

    // Draw menu bar only. Returns -1 or a preset id.
    int draw(Simulation& sim, Camera& cam, Renderer& renderer,
             TrailManager& trails, float aspect);

    bool wantsMouse() const;
    bool wantsKeyboard() const;

    // Getters for App to read UI state
    float simSpeed()  const { return simSpeed_; }
    bool  showGrid()  const { return showGrid_; }
    float gridStep()  const { return gridStep_; }
    float pointSize() const { return pointSize_; }
    float trailLen()  const { return trailLen_; }
    bool  paused()    const { return paused_; }

    void togglePause() { paused_ = !paused_; }
    void toggleGrid()  { showGrid_ = !showGrid_; }

    bool wantsScreenshot() const { return triggerScreenshot_; }
    void clearScreenshot()       { triggerScreenshot_ = false; }
    bool wantsReset() const { return triggerReset_; }
    void clearReset()        { triggerReset_ = false; }

private:
    bool initialized_ = false;

    float simSpeed_   = 1.0f;
    bool  showGrid_   = false;
    float gridStep_   = 0.1f;
    float pointSize_  = Config::POINT_SIZE;
    float trailLen_   = Config::TRAIL_MAX_AGE;
    bool  paused_     = false;

    bool triggerScreenshot_ = false;
    bool triggerReset_      = false;

    // Star inspector state
    bool showStarInspector_ = false;
    int  selectedStarIdx_   = -1;

    void drawMenuBar(Simulation& sim);
    void drawStarInspector(Simulation& sim, Camera& cam);
    void drawSimControls(Simulation& sim);
    void drawDisplayControls(Renderer& renderer, Camera& cam);
};
