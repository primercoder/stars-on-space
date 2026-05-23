#include "renderer.h"
#include "simulation.h"
#include "check_gl.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <algorithm>

static std::vector<glm::vec2>& circleVerts() {
    static std::vector<glm::vec2> verts;
    if (verts.empty()) {
        constexpr int N = 32;
        verts.reserve(N);
        for (int i = 0; i < N; ++i) {
            float a = i * 2.0f * 3.14159265f / N;
            verts.push_back(glm::vec2(std::cos(a), std::sin(a)));
        }
    }
    return verts;
}

void Renderer::init() {
    CHECK_GL(glEnable(GL_BLEND));
    CHECK_GL(glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA));
    CHECK_GL(glEnable(GL_MULTISAMPLE));
    CHECK_GL(glEnable(GL_LINE_SMOOTH));
    CHECK_GL(glHint(GL_LINE_SMOOTH_HINT, GL_NICEST));
}

void Renderer::render(const Simulation& sim, const TrailManager& trails,
                       const Camera& cam, GLFWwindow* window, float aspect,
                       bool showGrid, float gridStep, float pointSize) {
    CHECK_GL(glClearColor(bgColor_.x, bgColor_.y, bgColor_.z, 1.0f));
    CHECK_GL(glClear(GL_COLOR_BUFFER_BIT));

    CHECK_GL(glMatrixMode(GL_PROJECTION));
    CHECK_GL(glLoadIdentity());
    CHECK_GL(glOrtho(-aspect / cam.zoom, aspect / cam.zoom,
                     -1.0f / cam.zoom, 1.0f / cam.zoom, -1.0f, 1.0f));

    CHECK_GL(glMatrixMode(GL_MODELVIEW));
    CHECK_GL(glLoadIdentity());
    CHECK_GL(glTranslatef(-cam.offset.x, -cam.offset.y, 0.0f));

    if (showGrid) drawGrid(cam, aspect, gridStep);

    int fbW, fbH;
    glfwGetFramebufferSize(window, &fbW, &fbH);

    // Star size scales with zoom, but has a minimum pixel floor.
    // starScaleFactor = max(zoom, STAR_MIN_PIXEL_SCALE) / zoom, clamped to [STAR_MIN_PIXEL_SCALE, inf)
    // At zoom=1: factor=1.  At zoom=0.1: factor=0.15/0.1=1.5 -> pixel size = 1.5*base
    // Wait, that's wrong. When zoomed out, factor should be < 1 to make stars smaller.
    // Let me rethink:
    // pixelRadius = basePixelSize * starScaleFactor
    // starScaleFactor should be:
    //   - At zoom=1 (default): 1.0 (normal size)
    //   - At zoom=10 (zoomed in): 10.0 (10x bigger pixels)
    //   - At zoom=0.1 (zoomed out): 0.15 minimum (don't shrink below 15%)
    // So starScaleFactor = max(zoom, Config::STAR_MIN_PIXEL_SCALE)
    float starScale = std::max(cam.zoom, Config::STAR_MIN_PIXEL_SCALE);
    float worldRadiusScale = starScale / cam.zoom;
    float baseWorldSize = 2.0f / static_cast<float>(fbH);

    // Trail passes (trail width should also scale with zoom for consistency)
    float trailPxToWorld = baseWorldSize * worldRadiusScale;
    float glowW = pointSize * 1.4f * trailPxToWorld;
    drawTrails(trails.trails(), glowW, glowAlpha_, 2.0f);
    drawTrails(trails.orphans(), glowW, glowAlpha_, 2.0f);

    float coreW = pointSize * trailPxToWorld;
    drawTrails(trails.trails(), coreW, coreAlpha_, 3.0f);
    drawTrails(trails.orphans(), coreW, coreAlpha_, 3.0f);

    // Stars: radius scales with mass and zoom
    float massScaleBase = pointSize * baseWorldSize * worldRadiusScale;
    drawStarCircles(sim.stars(), massScaleBase, glowAlpha_ * 0.5f, 1.4f);
    drawStarCircles(sim.stars(), massScaleBase, 1.0f, 1.0f);
}

void Renderer::drawGrid(const Camera& cam, float aspect, float step) {
    float left   = cam.offset.x - aspect / cam.zoom;
    float right  = cam.offset.x + aspect / cam.zoom;
    float bottom = cam.offset.y - 1.0f / cam.zoom;
    float top    = cam.offset.y + 1.0f / cam.zoom;

    float adaptiveStep = step;
    while ((right - left) / adaptiveStep > 100) adaptiveStep *= 2.0f;
    while ((right - left) / adaptiveStep < 20 && adaptiveStep > 0.001f) adaptiveStep /= 2.0f;

    float x0 = std::floor(left / adaptiveStep) * adaptiveStep;
    float y0 = std::floor(bottom / adaptiveStep) * adaptiveStep;

    CHECK_GL(glColor4f(0.6f, 0.6f, 0.6f, 0.25f));
    CHECK_GL(glLineWidth(1.0f));
    glBegin(GL_LINES);
    for (float x = x0; x <= right; x += adaptiveStep) {
        glVertex2f(x, bottom); glVertex2f(x, top);
    }
    for (float y = y0; y <= top; y += adaptiveStep) {
        glVertex2f(left, y); glVertex2f(right, y);
    }
    glEnd();

    CHECK_GL(glColor4f(0.4f, 0.5f, 0.8f, 0.4f));
    glBegin(GL_LINES);
    if (left <= 0.0f && right >= 0.0f) {
        glVertex2f(0.0f, bottom); glVertex2f(0.0f, top);
    }
    if (bottom <= 0.0f && top >= 0.0f) {
        glVertex2f(left, 0.0f); glVertex2f(right, 0.0f);
    }
    glEnd();
}

void Renderer::drawTrails(const std::vector<Trail>& tv, float baseW,
                           float aScale, float aPow) {
    for (size_t i = 0; i < tv.size(); ++i) {
        auto& pts = tv[i].points;
        if (pts.size() < 2) continue;
        auto const& c = tv[i].color;

        glBegin(GL_TRIANGLE_STRIP);
        for (size_t j = 0; j < pts.size(); ++j) {
            float t = 1.0f - (pts[j].age / Config::TRAIL_MAX_AGE);
            if (t < 0.0f) t = 0.0f;

            glm::vec2 dir;
            if (j == 0)
                dir = pts[1].pos - pts[0].pos;
            else if (j == pts.size() - 1)
                dir = pts[j].pos - pts[j - 1].pos;
            else
                dir = pts[j + 1].pos - pts[j - 1].pos;

            float len = glm::length(dir);
            glm::vec2 perp(0.0f);
            if (len > 0.0001f) {
                dir /= len;
                perp = glm::vec2(-dir.y, dir.x);
            }

            float w = t * baseW * 0.5f;
            float a = t * t;
            if (aPow > 2.5f) a = a * t;
            a *= aScale;

            CHECK_GL(glColor4f(c.x, c.y, c.z, a));
            glVertex3f(pts[j].pos.x + perp.x * w, pts[j].pos.y + perp.y * w, 0.0f);
            glVertex3f(pts[j].pos.x - perp.x * w, pts[j].pos.y - perp.y * w, 0.0f);
        }
        glEnd();
    }
}

void Renderer::drawStarCircles(const StarVector& stars, float baseRadius,
                               float alpha, float sizeMultiplier) {
    auto& cv = circleVerts();
    const int N = (int)cv.size();
    for (auto& s : stars) {
        float massScale = std::pow(s.mass, Config::MASS_SIZE_POWER);
        float radius = baseRadius * massScale * sizeMultiplier;
        CHECK_GL(glColor4f(s.color.x, s.color.y, s.color.z, alpha));
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(s.pos.x, s.pos.y);
        for (int i = 0; i < N; ++i)
            glVertex2f(s.pos.x + cv[i].x * radius, s.pos.y + cv[i].y * radius);
        glVertex2f(s.pos.x + cv[0].x * radius, s.pos.y + cv[0].y * radius);
        glEnd();
    }
}
