#pragma once
#include "types.h"
#include "trail.h"
#include "camera.h"
#include <GLFW/glfw3.h>

class Simulation;

class Renderer {
public:
    Renderer() = default;
    void init();

    void render(const Simulation& sim, const TrailManager& trails,
                const Camera& cam, GLFWwindow* window, float aspect,
                bool showGrid, bool showLabels, float pointSize,
                float simSpeed, int fbW, int fbH);

    void setBackground(const glm::vec3& bg) { bgColor_ = bg; }
    const glm::vec3& background() const     { return bgColor_; }

    void setGlowAlpha(float a)  { glowAlpha_ = a; }
    float glowAlpha() const     { return glowAlpha_; }
    void setCoreAlpha(float a)  { coreAlpha_ = a; }
    float coreAlpha() const     { return coreAlpha_; }

private:
    glm::vec3 bgColor_ = glm::vec3(0.0f, 0.0f, 0.02f);
    float glowAlpha_ = Config::TRAIL_GLOW_ALPHA;
    float coreAlpha_ = Config::TRAIL_CORE_ALPHA;

    void drawGrid(const Camera& cam, float aspect, int fbH);
    void drawTrails(const std::vector<Trail>& tv, float baseW, float aScale, float aPow);
    void drawStarCircles(const StarVector& stars, const Camera& cam, int fbH, float alpha, float sizeMult);
};
