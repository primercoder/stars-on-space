#include "app.h"
#include "check_gl.h"
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <ctime>
#include <vector>
#include <thread>
#include <chrono>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

// --- Static callbacks ---

void App::keyCB(GLFWwindow* w, int k, int, int a, int) {
    auto* app = static_cast<App*>(glfwGetWindowUserPointer(w));
    if (app) app->onKey(k, a);
}
void App::mouseCB(GLFWwindow* w, int b, int a, int) {
    auto* app = static_cast<App*>(glfwGetWindowUserPointer(w));
    if (app) app->onMouseButton(b, a);
}
void App::cursorCB(GLFWwindow* w, double x, double y) {
    auto* app = static_cast<App*>(glfwGetWindowUserPointer(w));
    if (app) app->onCursorPos(x, y);
}
void App::scrollCB(GLFWwindow* w, double, double y) {
    auto* app = static_cast<App*>(glfwGetWindowUserPointer(w));
    if (app) app->onScroll(y);
}
void App::resizeCB(GLFWwindow* w, int wi, int h) {
    auto* app = static_cast<App*>(glfwGetWindowUserPointer(w));
    if (app) app->onWindowSize(wi, h);
}

// --- App ---

App::~App() {
    if (window_) glfwDestroyWindow(window_);
    glfwTerminate();
}

bool App::init() {
    if (!glfwInit()) return false;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_FALSE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWmonitor* mon = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(mon);
    winH_ = mode->height * 3 / 4;
    winW_ = winH_ * 16 / 9;
    winX_ = (mode->width - winW_) / 2;
    winY_ = (mode->height - winH_) / 2;

    window_ = glfwCreateWindow(winW_, winH_, "Stars in Space", nullptr, nullptr);
    if (!window_) { glfwTerminate(); return false; }

    glfwSetWindowPos(window_, winX_, winY_);
    glfwMakeContextCurrent(window_);
    dumpGLInfo();
    glfwSwapInterval(0);

    aspect_ = static_cast<float>(winW_) / static_cast<float>(winH_);
    glViewport(0, 0, winW_, winH_);

    glfwSetWindowUserPointer(window_, this);

    glfwSetKeyCallback(window_, keyCB);
    glfwSetMouseButtonCallback(window_, mouseCB);
    glfwSetCursorPosCallback(window_, cursorCB);
    glfwSetScrollCallback(window_, scrollCB);
    glfwSetWindowSizeCallback(window_, resizeCB);

    renderer_.init();

    if (!gui_.init(window_)) return false;

    simulation_.presetSolarSystem();
    lastTime_ = glfwGetTime();

    return true;
}

void App::run() {
    while (!glfwWindowShouldClose(window_)) {
        double now = glfwGetTime();
        float dt = std::min(static_cast<float>(now - lastTime_), 0.05f);
        lastTime_ = now;

        gui_.beginFrame();
        gui_.draw(simulation_, camera_, renderer_, trails_, aspect_, dt);

        if (gui_.wantsReset()) {
            simulation_.reset();
            trails_.reset();
            camera_.offset = glm::vec2(0.0f);
            camera_.zoom = 1.0f;
            gui_.clearReset();
        }

        if (gui_.wantsScreenshot()) {
            saveScreenshot();
            gui_.clearScreenshot();
        }

        if (gui_.wantsCameraReset()) {
            camera_.offset = glm::vec2(0.0f);
            camera_.zoom = 1.0f;
            gui_.clearCameraReset();
        }

        if (gui_.wantsClearTrails()) {
            trails_.reset();
            camera_.offset = glm::vec2(0.0f);
            camera_.zoom = 1.0f;
            gui_.clearClearTrails();
        }

        clearGLErrors();

        bool paused = gui_.paused();
        if (!paused) {
            float speed = gui_.simSpeed();
            float effectiveDt = dt * speed;
            if (effectiveDt > 0.0f) {
                simulation_.advance(effectiveDt);
                simulation_.handleCollisions(trails_);
            }
        }

        // Star tracking: keep tracked star within central 50% of view
        if (gui_.trackingEnabled()) {
            int idx = gui_.trackedStarIdx();
            auto& stars = simulation_.stars();
            if (idx >= 0 && idx < (int)stars.size()) {
                auto& star = stars[idx];
                float limitX = 0.25f * aspect_ / camera_.zoom;
                float limitY = 0.25f / camera_.zoom;
                glm::vec2 rel = star.pos - camera_.offset;
                if (rel.x > limitX) camera_.offset.x += rel.x - limitX;
                if (rel.x < -limitX) camera_.offset.x += rel.x + limitX;
                if (rel.y > limitY) camera_.offset.y += rel.y - limitY;
                if (rel.y < -limitY) camera_.offset.y += rel.y + limitY;
            } else {
                gui_.disableTracking();
            }
        }

        // Handle delete star request from Star Inspector
        int delIdx = gui_.getDeleteRequest();
        if (delIdx >= 0 && delIdx < (int)simulation_.stars().size()) {
            trails_.orphanIndex(delIdx);
            simulation_.stars().erase(simulation_.stars().begin() + delIdx);
            gui_.clearDeleteRequest();
        }

        trails_.sample(simulation_, gui_.trailLen(), dt);

        renderer_.render(simulation_, trails_, camera_, window_, aspect_,
                         gui_.showGrid(), gui_.gridStep(), gui_.pointSize());

        gui_.endFrame();

        glfwSwapBuffers(window_);
        glfwPollEvents();

        // FPS limiting: sleep for remaining frame time
        float targetFrameTime = 1.0f / gui_.targetFps();
        double elapsed = glfwGetTime() - now;
        double remaining = static_cast<double>(targetFrameTime) - elapsed;
        if (remaining > 0.002) {
            std::this_thread::sleep_for(std::chrono::duration<double>(remaining));
        }
    }
}

// --- Input Handling ---

void App::onKey(int key, int action) {
    if (action != GLFW_PRESS) return;
    if (gui_.wantsKeyboard()) return;

    switch (key) {
        case GLFW_KEY_ESCAPE:
            glfwSetWindowShouldClose(window_, GLFW_TRUE);
            break;
        case GLFW_KEY_SPACE:
            gui_.togglePause();
            break;
        case GLFW_KEY_R:
            simulation_.reset();
            trails_.reset();
            camera_.offset = glm::vec2(0.0f);
            camera_.zoom = 1.0f;
            break;
        case GLFW_KEY_G:
            gui_.toggleGrid();
            break;
        case GLFW_KEY_U:
            gui_.disableTracking();
            break;
        case GLFW_KEY_I:
            gui_.toggleStarInspector();
            break;
        case GLFW_KEY_F11:
            fullscreen_ = !fullscreen_;
            if (fullscreen_) {
                glfwGetWindowPos(window_, &winX_, &winY_);
                glfwGetWindowSize(window_, &winW_, &winH_);
                GLFWmonitor* mon = glfwGetPrimaryMonitor();
                const GLFWvidmode* m = glfwGetVideoMode(mon);
                glfwSetWindowMonitor(window_, mon, 0, 0, m->width, m->height, m->refreshRate);
            } else {
                glfwSetWindowMonitor(window_, nullptr, winX_, winY_, winW_, winH_, 0);
            }
            break;
        case GLFW_KEY_F2:
            saveScreenshot();
            break;
    }
}

static int findStarAt(const Simulation& sim, const glm::vec2& worldPos) {
    auto& stars = sim.stars();
    for (size_t i = 0; i < stars.size(); ++i) {
        float dist = glm::length(stars[i].pos - worldPos);
        if (dist < Simulation::physicalRadius(stars[i].mass))
            return (int)i;
    }
    return -1;
}

void App::onMouseButton(int button, int action) {
    if (gui_.wantsMouse()) return;

    double sx, sy;
    glfwGetCursorPos(window_, &sx, &sy);
    glm::vec2 worldPos = screenToWorld(sx, sy);

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        if (findStarAt(simulation_, worldPos) >= 0)
            return; // clicked on a star, don't spawn
        leftDragging_ = true;
        dragStart_ = worldPos;
    } else if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE && leftDragging_) {
        leftDragging_ = false;
        glm::vec2 vel = (worldPos - dragStart_) * Config::MOUSE_SPEED_FACTOR;
        simulation_.addStar(dragStart_, vel, 1.0f);
    } else if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS) {
        rightDragging_ = true;
        glfwGetCursorPos(window_, &panPrevX_, &panPrevY_);
    } else if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_RELEASE) {
        rightDragging_ = false;
        double cx, cy;
        glfwGetCursorPos(window_, &cx, &cy);
        double dist = std::hypot(cx - panPrevX_, cy - panPrevY_);
        if (dist < 8.0) {
            glm::vec2 wp = screenToWorld(cx, cy);
            int hit = findStarAt(simulation_, wp);
            if (hit >= 0) {
                gui_.selectStar(hit);
                gui_.showInspector();
            }
        }
    }
}

void App::onCursorPos(double xpos, double ypos) {
    if (leftDragging_) {
    } else if (rightDragging_) {
        int w, h;
        glfwGetWindowSize(window_, &w, &h);
        if (h == 0) h = 1;

        float dx = static_cast<float>((xpos - panPrevX_) / w);
        float dy = static_cast<float>((panPrevY_ - ypos) / h);
        camera_.pan(dx, dy, aspect_, gui_.panSpeed());

        panPrevX_ = xpos;
        panPrevY_ = ypos;
    }
}

void App::onScroll(double yoffset) {
    if (gui_.wantsMouse()) return;
    camera_.zoomBy(yoffset, aspect_);
}

void App::onWindowSize(int width, int height) {
    if (height == 0) height = 1;
    glViewport(0, 0, width, height);
    aspect_ = static_cast<float>(width) / static_cast<float>(height);
}

// --- Utility ---

glm::vec2 App::screenToWorld(double sx, double sy) const {
    int w, h;
    glfwGetWindowSize(window_, &w, &h);
    return camera_.screenToWorld(sx, sy, w, h, aspect_);
}

void App::saveScreenshot() {
    int fbW, fbH;
    glfwGetFramebufferSize(window_, &fbW, &fbH);
    std::vector<unsigned char> pixels(fbW * fbH * 3);
    glReadPixels(0, 0, fbW, fbH, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    // Flip vertically (OpenGL has origin at bottom-left, PNG at top-left)
    std::vector<unsigned char> flipped(fbW * fbH * 3);
    for (int y = 0; y < fbH; ++y) {
        std::copy(pixels.begin() + y * fbW * 3,
                  pixels.begin() + (y + 1) * fbW * 3,
                  flipped.begin() + (fbH - 1 - y) * fbW * 3);
    }

    char filename[256];
    snprintf(filename, sizeof(filename), "screenshot_%ld.png", static_cast<long>(std::time(nullptr)));

    int success = stbi_write_png(filename, fbW, fbH, 3, flipped.data(), fbW * 3);
    if (success) {
        printf("Screenshot saved: %s (%dx%d)\n", filename, fbW, fbH);
    } else {
        fprintf(stderr, "Failed to save screenshot: %s\n", filename);
    }
}
