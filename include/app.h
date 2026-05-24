#pragma once
#include "simulation.h"
#include "camera.h"
#include "trail.h"
#include "renderer.h"
#include "gui.h"
#include <GLFW/glfw3.h>

class App {
public:
    App() = default;
    ~App();
    bool init();
    void run();

    void onKey(int key, int action);
    void onMouseButton(int button, int action);
    void onCursorPos(double xpos, double ypos);
    void onScroll(double yoffset);
    void onWindowSize(int width, int height);

private:
    GLFWwindow* window_ = nullptr;
    Simulation   simulation_;
    Camera       camera_;
    TrailManager trails_;
    Renderer     renderer_;
    Gui          gui_;

    int winW_ = Config::DEFAULT_WIDTH, winH_ = Config::DEFAULT_HEIGHT;
    int winX_ = 50, winY_ = 50;
    float aspect_ = 1.0f;
    bool fullscreen_ = false;

    bool leftDragging_ = false, rightDragging_ = false;
    glm::vec2 dragStart_;
    double panPrevX_, panPrevY_;
    double rightClickPressX_ = 0.0, rightClickPressY_ = 0.0;
    int rightClickHitIdx_ = -1;
    bool triggerFullscreen_ = false;

    double lastTime_ = 0.0;

    void saveScreenshot();
    glm::vec2 screenToWorld(double sx, double sy) const;

    static void keyCB(GLFWwindow* w, int k, int, int a, int);
    static void mouseCB(GLFWwindow* w, int b, int a, int);
    static void cursorCB(GLFWwindow* w, double x, double y);
    static void scrollCB(GLFWwindow* w, double, double y);
    static void resizeCB(GLFWwindow* w, int wi, int h);
};
