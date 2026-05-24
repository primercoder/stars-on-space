#include "renderer.h"
#include "simulation.h"
#include "check_gl.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <algorithm>
#include <cfloat>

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

// Reference radius in AU for trail width scaling (≈ Sun radius)
static constexpr float REF_RADIUS_AU = 0.00465f;

void Renderer::render(const Simulation& sim, const TrailManager& trails,
                       const Camera& cam, GLFWwindow*, float aspect,
                       bool showGrid, bool, float pointSize,
                       float, int fbW, int fbH) {
    CHECK_GL(glClearColor(bgColor_.x, bgColor_.y, bgColor_.z, 1.0f));
    // Clear any lingering GL error from previous frame
    while (glGetError() != GL_NO_ERROR) {}
    CHECK_GL(glClear(GL_COLOR_BUFFER_BIT));

    float invZ = 1.0f / cam.zoom;
    CHECK_GL(glMatrixMode(GL_PROJECTION));
    CHECK_GL(glLoadIdentity());
    CHECK_GL(glOrtho(-aspect * invZ, aspect * invZ, -invZ, invZ, -1.0f, 1.0f));

    CHECK_GL(glMatrixMode(GL_MODELVIEW));
    CHECK_GL(glLoadIdentity());
    CHECK_GL(glTranslatef(-cam.offset.x, -cam.offset.y, 0.0f));

    if (showGrid) drawGrid(cam, aspect, fbH);

    // ── Trail rendering ──────────────────────────────────────────────
    // Width per trail = t * trailBaseAU * 0.5 * wScale.
    // With trailBaseAU = 2 * REF_RADIUS_AU, front (t=1) half-width = starRadiusAU,
    // matching the star's core rendering radius exactly.
    float trailBaseAU = 2.0f * REF_RADIUS_AU;

    drawTrails(trails.trails(), trailBaseAU, glowAlpha_, 2.0f);
    drawTrails(trails.orphans(), trailBaseAU, glowAlpha_, 2.0f);
    drawTrails(trails.trails(), trailBaseAU, coreAlpha_, 3.0f);
    drawTrails(trails.orphans(), trailBaseAU, coreAlpha_, 3.0f);

    // ── Star rendering ───────────────────────────────────────────────
    drawStarCircles(sim.stars(), cam, fbH, glowAlpha_ * 0.5f, 1.4f);
    drawStarCircles(sim.stars(), cam, fbH, 1.0f, 1.0f);
}

void Renderer::drawGrid(const Camera& cam, float aspect, int) {
    float left   = cam.offset.x - aspect / cam.zoom;
    float right  = cam.offset.x + aspect / cam.zoom;
    float bottom = cam.offset.y - 1.0f / cam.zoom;
    float top    = cam.offset.y + 1.0f / cam.zoom;

    float range = right - left;
    float step = 0.1f;
    const int target = 50;
    while (range / step > target) step *= 2.0f;
    while (range / step < target / 2 && step > 1e-12f) step /= 2.0f;

    float x0 = std::floor(left / step) * step;
    float y0 = std::floor(bottom / step) * step;

    CHECK_GL(glColor4f(0.6f, 0.6f, 0.6f, 0.2f));
    CHECK_GL(glLineWidth(1.0f));
    glBegin(GL_LINES);
    for (float x = x0; x <= right; x += step)
        { glVertex2f(x, bottom); glVertex2f(x, top); }
    for (float y = y0; y <= top; y += step)
        { glVertex2f(left, y); glVertex2f(right, y); }
    glEnd();

    CHECK_GL(glColor4f(0.4f, 0.5f, 0.8f, 0.4f));
    glBegin(GL_LINES);
    if (left <= 0.0f && right >= 0.0f)
        { glVertex2f(0.0f, bottom); glVertex2f(0.0f, top); }
    if (bottom <= 0.0f && top >= 0.0f)
        { glVertex2f(left, 0.0f); glVertex2f(right, 0.0f); }
    glEnd();
}

void Renderer::drawTrails(const std::vector<Trail>& tv, float baseW,
                           float aScale, float aPow) {
    for (size_t i = 0; i < tv.size(); ++i) {
        auto& pts = tv[i].points;
        if (pts.size() < 2) continue;
        auto const& c = tv[i].color;

        // Scale width by this star's radius relative to reference (strict)
        float wScale = tv[i].starRadiusAU / REF_RADIUS_AU;

        glBegin(GL_TRIANGLE_STRIP);
        for (size_t j = 0; j < pts.size(); ++j) {
            float t = 1.0f - (pts[j].age / Config::TRAIL_MAX_AGE);
            if (t < 0.0f) t = 0.0f;

            glm::dvec2 dir;
            if (j == 0)
                dir = pts[1].pos - pts[0].pos;
            else if (j == pts.size() - 1)
                dir = pts[j].pos - pts[j - 1].pos;
            else
                dir = pts[j + 1].pos - pts[j - 1].pos;

            double len = glm::length(dir);
            glm::dvec2 perp(0.0);
            if (len > 1e-10 && std::isfinite(len)) { dir /= len; perp = glm::dvec2(-dir.y, dir.x); }

            float w = t * baseW * 0.5f * wScale;
            float a = t * t;
            if (aPow > 2.5f) a = a * t;
            a *= aScale;

            glm::vec2 pos = toDisplay(pts[j].pos);
            CHECK_GL(glColor4f(c.x, c.y, c.z, a));
            glVertex3f(pos.x + static_cast<float>(perp.x) * w,
                       pos.y + static_cast<float>(perp.y) * w, 0.0f);
            glVertex3f(pos.x - static_cast<float>(perp.x) * w,
                       pos.y - static_cast<float>(perp.y) * w, 0.0f);
        }
        glEnd();
    }
}

void Renderer::drawStarCircles(const StarVector& stars, const Camera& cam,
                               int fbH, float alpha, float sizeMult) {
    (void)cam; (void)fbH;
    auto& cv = circleVerts();
    const int N = (int)cv.size();

    for (auto& s : stars) {
        float physAU = static_cast<float>(s.radius * Constants::DISPLAY_SCALE);
        if (physAU < FLT_MIN) physAU = REF_RADIUS_AU;
        float renderAU = physAU * sizeMult;
        if (!std::isfinite(renderAU) || renderAU <= 0.0f) continue;

        glm::vec2 pos = toDisplay(s.pos);
        CHECK_GL(glColor4f(s.color.x, s.color.y, s.color.z, alpha));
        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glTranslatef(pos.x, pos.y, 0.0f);
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(0.0f, 0.0f);
        for (int i = 0; i < N; ++i)
            glVertex2f(cv[i].x * renderAU, cv[i].y * renderAU);
        glVertex2f(cv[0].x * renderAU, cv[0].y * renderAU);
        glEnd();
        glPopMatrix();
    }
}
