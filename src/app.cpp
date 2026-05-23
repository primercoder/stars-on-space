#include "app.h"
#include "check_gl.h"
#include <algorithm>
#include <cstdio>
#include <ctime>
#include <vector>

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

    // Request OpenGL 3.3 compatibility profile (supports legacy functions
    // like glPointSize, glBegin/glEnd while being available everywhere)
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_FALSE);

    // Center window on primary monitor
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
    glfwSwapInterval(1); // V-Sync on

    aspect_ = static_cast<float>(winW_) / static_cast<float>(winH_);
    glViewport(0, 0, winW_, winH_);

    // Store this pointer for callbacks (BEFORE setting them)
    glfwSetWindowUserPointer(window_, this);

    // Set callbacks
    glfwSetKeyCallback(window_, keyCB);
    glfwSetMouseButtonCallback(window_, mouseCB);
    glfwSetCursorPosCallback(window_, cursorCB);
    glfwSetScrollCallback(window_, scrollCB);
    glfwSetWindowSizeCallback(window_, resizeCB);

    // Init subsystems
    renderer_.init();

    if (!gui_.init(window_)) return false;

    // Start with a random preset
    simulation_.init(20);
    lastTime_ = glfwGetTime();

    return true;
}

void App::run() {
    while (!glfwWindowShouldClose(window_)) {
        double now = glfwGetTime();
        float dt = std::min(static_cast<float>(now - lastTime_), 0.05f);
        lastTime_ = now;

        // --- GUI ---
        gui_.beginFrame();
        gui_.draw(simulation_, camera_, renderer_, trails_, aspect_);

        // Process GUI triggers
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

        // Clear stale GL errors from ImGui before we render
        clearGLErrors();

        // --- Simulation ---
        bool paused = gui_.paused();
        if (!paused) {
            float speed = gui_.simSpeed();
            float effectiveDt = dt * speed;
            if (effectiveDt > 0.0f) {
                simulation_.advance(effectiveDt);
                simulation_.handleCollisions(trails_);
            }
        }

        // Sample trails every frame (handles aging even when paused)
        trails_.sample(simulation_, gui_.trailLen());

        // --- Sync UI parameters ---
        if (!gui_.wantsMouse()) {
            // Only update GUI params from keyboard when not interacting with UI
        }

        // --- Render ---
        renderer_.render(simulation_, trails_, camera_, window_, aspect_,
                         gui_.showGrid(), gui_.gridStep(), gui_.pointSize());

        gui_.endFrame();

        glfwSwapBuffers(window_);
        glfwPollEvents();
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

void App::onMouseButton(int button, int action) {
    if (gui_.wantsMouse()) return;

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        leftDragging_ = true;
        int w, h; glfwGetWindowSize(window_, &w, &h);
        double sx, sy; glfwGetCursorPos(window_, &sx, &sy);
        dragStart_ = screenToWorld(sx, sy);
    } else if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE && leftDragging_) {
        leftDragging_ = false;
        int w, h; glfwGetWindowSize(window_, &w, &h);
        double sx, sy; glfwGetCursorPos(window_, &sx, &sy);
        glm::vec2 end = screenToWorld(sx, sy);
        glm::vec2 vel = (end - dragStart_) * Config::MOUSE_SPEED_FACTOR;
        simulation_.addStar(dragStart_, vel, 1.0f);
    } else if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS) {
        rightDragging_ = true;
        glfwGetCursorPos(window_, &panStartX_, &panStartY_);
    } else if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_RELEASE) {
        rightDragging_ = false;
    }
}

void App::onCursorPos(double xpos, double ypos) {
    if (leftDragging_) {
        // Just track the drag end (visual feedback from star launch direction)
    } else if (rightDragging_) {
        int w, h;
        glfwGetWindowSize(window_, &w, &h);
        if (h == 0) h = 1;
        // Intuitive drag: mouse-right moves view right (Google Maps style)
        float dx = static_cast<float>((xpos - panStartX_) / w);
        float dy = static_cast<float>((panStartY_ - ypos) / h);
        camera_.pan(dx, dy, aspect_);
    }
}

void App::onScroll(double yoffset) {
    // Always allow scroll/zoom — it feels natural wheel action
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

    char filename[256];
    snprintf(filename, sizeof(filename), "screenshot_%ld.ppm", static_cast<long>(std::time(nullptr)));

    FILE* f = fopen(filename, "wb");
    if (!f) { perror("saveScreenshot"); return; }
    fprintf(f, "P6\n%d %d\n255\n", fbW, fbH);
    for (int y = fbH - 1; y >= 0; --y)
        fwrite(&pixels[y * fbW * 3], 1, fbW * 3, f);
    fclose(f);
    printf("Screenshot saved: %s\n", filename);
}
