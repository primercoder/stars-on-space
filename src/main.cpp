#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glut.h>
#include <glm/glm.hpp>
#include <glm/ext.hpp>
#include <GLFW/glfw3.h>
#include "check_gl.h"
#include <array>
#include <vector>
#include <algorithm>
#include <random>
#include <cmath>
#include <cstdio>

/* #define IS3D */
static const float pointsz = 16.0f;
static const float G = 0.1f;
static size_t initial_nstars = 0;
static float aspect = 1.0f;
static constexpr size_t INTEGRATOR_SUBSTEPS = 50;
static const float speed_scale = 0.85f;
static const float merge_distance = 0.035f; // world-space merge threshold
static const float mouse_speed_factor = 2.0f; // convert drag distance to initial velocity
static const float trail_max_age = 0.6f;
static const int trail_max_points_per_star = 2000;
static const float trail_min_dist = 0.006f;

// Global RNG (seeded in init)
static std::mt19937 rng;
static size_t total_stars_ever = 0;

struct Star {
#ifdef IS3D
    glm::vec3 pos;
    glm::vec3 vel;
#else
    glm::vec2 pos;
    glm::vec2 vel;
#endif
    float mass;
    glm::vec3 color; // light color for rendering
};

using StarVector = std::vector<Star>;
static StarVector stars;

struct TrailPoint {
#ifdef IS3D
    glm::vec3 pos;
#else
    glm::vec2 pos;
#endif
    float age;
};

struct Trail {
    std::vector<TrailPoint> points;
    glm::vec3 color;
};

static std::vector<Trail> trails;
static std::vector<Trail> orphan_trails;

// Simulation state
static bool paused = false;
static bool show_grid = false;

// Camera state for infinite canvas
static glm::vec2 camera_offset = glm::vec2(0.0f, 0.0f);
static GLFWwindow* g_window = nullptr;
static bool g_fullscreen = false;
static int g_win_x = 50, g_win_y = 50, g_win_w = 1280, g_win_h = 720;

// Utility: generate a light color (components in [0.6,1.0])
static glm::vec3 generate_light_color() {
    std::uniform_real_distribution<float> d(0.6f, 1.0f);
    return glm::vec3(d(rng), d(rng), d(rng));
}

// Ensure new color is sufficiently different from existing colors
static glm::vec3 distinct_color_from(const StarVector &existing) {
    const float min_dist = 0.45f;
    for (int tries = 0; tries < 20; ++tries) {
        glm::vec3 c = generate_light_color();
        bool ok = true;
        for (auto &s : existing) {
            if (glm::length(c - s.color) < min_dist) { ok = false; break; }
        }
        if (ok) return c;
    }
    return generate_light_color();
}

void init() {
    CHECK_GL(glEnable(GL_POINT_SMOOTH));
    CHECK_GL(glEnable(GL_BLEND));
    CHECK_GL(glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA));
    auto seed = std::random_device{}();
    printf("Seed: %u\n", seed);
    rng = std::mt19937(seed);
    auto unif = std::uniform_real_distribution<float>(-1.0f, 1.0f);
    auto unif2 = std::uniform_real_distribution<float>(-0.3f, 0.3f);

    stars.clear();
    stars.reserve(initial_nstars + 8);
    trails.clear();
    trails.reserve(initial_nstars + 8);
    for (size_t i = 0; i < initial_nstars; ++i) {
        Star s;
#ifdef IS3D
        s.pos = glm::vec3(unif(rng), unif(rng), unif(rng));
        s.vel = glm::vec3(unif2(rng), unif2(rng), unif2(rng)) * speed_scale;
        s.pos.x *= aspect;
#else
        s.pos = glm::vec2(unif(rng) * aspect, unif(rng));
        s.vel = glm::vec2(unif2(rng), unif2(rng)) * speed_scale;
#endif
        s.mass = 1.0f;
        s.color = distinct_color_from(stars);
        stars.push_back(s);
        trails.push_back(Trail{.points = {}, .color = s.color});
    }
    total_stars_ever += initial_nstars;
}

void render([[maybe_unused]] float dt) {
    CHECK_GL(glClear(GL_COLOR_BUFFER_BIT));

    CHECK_GL(glMatrixMode(GL_PROJECTION));
    CHECK_GL(glLoadIdentity());
    CHECK_GL(glOrtho(-aspect, aspect, -1.0f, 1.0f, -1.0f, 1.0f));

    CHECK_GL(glMatrixMode(GL_MODELVIEW));
    CHECK_GL(glLoadIdentity());
    CHECK_GL(glTranslatef(-camera_offset.x, -camera_offset.y, 0.0f));

    if (show_grid) {
        const float grid_step = 0.1f;
        float left = camera_offset.x - aspect;
        float right = camera_offset.x + aspect;
        float bottom = camera_offset.y - 1.0f;
        float top = camera_offset.y + 1.0f;
        float x0 = std::floor(left / grid_step) * grid_step;
        float y0 = std::floor(bottom / grid_step) * grid_step;
        glColor4f(0.6f, 0.6f, 0.6f, 0.25f);
        glLineWidth(1.0f);
        glBegin(GL_LINES);
        for (float x = x0; x <= right; x += grid_step) {
            glVertex2f(x, bottom);
            glVertex2f(x, top);
        }
        for (float y = y0; y <= top; y += grid_step) {
            glVertex2f(left, y);
            glVertex2f(right, y);
        }
        glEnd();
    }

    const size_t count = stars.size();

    // Compute trail base width from point size (world-space)
    int fb_w, fb_h;
    glfwGetFramebufferSize(g_window, &fb_w, &fb_h);
    float px_to_world = 2.0f / fb_h;

    // Trail glow pass: variable width via triangle strip
    float glow_w = pointsz * 1.4f * px_to_world;
    auto render_trail_ribbon = [&](const std::vector<Trail> &tv, float base_w, float a_scale, float a_pow) {
        for (size_t i = 0; i < tv.size(); ++i) {
            auto &pts = tv[i].points;
            if (pts.size() < 2) continue;
            auto const &c = tv[i].color;
            glBegin(GL_TRIANGLE_STRIP);
            for (size_t j = 0; j < pts.size(); ++j) {
                float t = 1.0f - (pts[j].age / trail_max_age);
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
                float w = t * base_w * 0.5f;
                float a = t * t;
                if (a_pow > 2.5f) a = a * t;
                a *= a_scale;
                glColor4f(c.x, c.y, c.z, a);
                glVertex3f(pts[j].pos.x + perp.x * w, pts[j].pos.y + perp.y * w, 0.0f);
                glVertex3f(pts[j].pos.x - perp.x * w, pts[j].pos.y - perp.y * w, 0.0f);
            }
            glEnd();
        }
    };

    render_trail_ribbon(trails, glow_w, 0.12f, 2.0f);
    render_trail_ribbon(orphan_trails, glow_w, 0.12f, 2.0f);

    // Trail core pass: narrower, brighter
    float core_w = pointsz * px_to_world;
    render_trail_ribbon(trails, core_w, 1.0f, 3.0f);
    render_trail_ribbon(orphan_trails, core_w, 1.0f, 3.0f);

    // Glow layer
    CHECK_GL(glPointSize(pointsz * 1.4f));
    glBegin(GL_POINTS);
    for (size_t i = 0; i < count; ++i) {
        auto const &c = stars[i].color;
#ifdef IS3D
        auto const &p = stars[i].pos;
        glColor4f(c.x, c.y, c.z, 0.06f);
        glVertex3f(p.x, p.y, p.z);
#else
        auto const &p2 = stars[i].pos;
        glColor4f(c.x, c.y, c.z, 0.06f);
        glVertex3f(p2.x, p2.y, 0.0f);
#endif
    }
    CHECK_GL(glEnd());

    // Core points
    CHECK_GL(glPointSize(pointsz));
    glBegin(GL_POINTS);
    for (size_t i = 0; i < count; ++i) {
        auto const &c = stars[i].color;
#ifdef IS3D
        auto const &p = stars[i].pos;
        glColor4f(c.x, c.y, c.z, 1.0f);
        glVertex3f(p.x, p.y, p.z);
#else
        auto const &p2 = stars[i].pos;
        glColor4f(c.x, c.y, c.z, 1.0f);
        glVertex3f(p2.x, p2.y, 0.0f);
#endif
    }
    CHECK_GL(glEnd());

    // HUD: restore pixel-coordinate projection, render star count
    int w_w, w_h;
    glfwGetWindowSize(g_window, &w_w, &w_h);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, w_w, 0, w_h, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glColor3f(0.85f, 0.85f, 0.85f);
    char hud[128];
    snprintf(hud, sizeof(hud), "Stars: %zu  total: %zu%s", count, total_stars_ever, paused ? "  PAUSED" : "");
    glRasterPos2i(12, w_h - 18);
    for (char *p = hud; *p; ++p) {
        glutBitmapCharacter(GLUT_BITMAP_8_BY_13, *p);
    }

    // Controls hint
    const char *controls[] = {
        "LMB drag:  launch star",
        "RMB drag:  pan view",
        "Space:     pause",
        "R:         reset",
        "G:         toggle grid",
        "F11:       fullscreen",
        "ESC:       exit",
    };
    int nlines = sizeof(controls) / sizeof(controls[0]);
    glColor3f(0.55f, 0.55f, 0.55f);
    for (int i = 0; i < nlines; ++i) {
        glRasterPos2i(12, 12 + i * 14);
        for (const char *p = controls[i]; *p; ++p) {
            glutBitmapCharacter(GLUT_BITMAP_8_BY_13, *p);
        }
    }

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

float energy() {
    double potE = 0.0;
    for (size_t i = 0; i < stars.size(); i++) {
        for (size_t j = i + 1; j < stars.size(); j++) {
            auto p1 = stars[i].pos;
            auto p2 = stars[j].pos;
            double r = glm::length(p2 - p1);
            const double min_r = 0.05;
            if (r < min_r) r = min_r;
            potE += - static_cast<double>(G) * stars[i].mass * stars[j].mass / r;
        }
    }
    double movE = 0.0;
    for (size_t i = 0; i < stars.size(); i++) {
        double v = glm::length(stars[i].vel);
        movE += 0.5 * stars[i].mass * v * v;
    }
    return static_cast<float>(movE + potE);
}

// Solve using RK4 on dynamic vectors

static void derivative(const StarVector &src, StarVector &dst) {
    size_t n = src.size();
    dst.assign(n, Star());
    for (size_t i = 0; i < n; ++i) {
        // initialize dst[i].pos = velocity, dst[i].vel = acceleration
        dst[i].pos = src[i].vel;
#ifdef IS3D
        decltype(src[i].pos) acc(0.0f);
#else
        decltype(src[i].pos) acc(0.0f, 0.0f);
#endif
        for (size_t j = 0; j < n; ++j) {
            if (i == j) continue;
            auto r12 = src[j].pos - src[i].pos;
            float r2 = glm::dot(r12, r12);
            const float min_r2 = 0.05f * 0.05f;
            if (r2 < min_r2) r2 = min_r2;
            float inv_r = 1.0f / std::sqrt(r2);
            float inv_r3 = inv_r * inv_r * inv_r;
            // acceleration contribution: G * m_j * r12 * inv_r3
            acc += static_cast<float>(G * src[j].mass) * r12 * inv_r3;
        }
        dst[i].vel = acc;
    }
}

static void integrate_to(StarVector &out, const StarVector &base, const StarVector &k, float dt) {
    size_t n = base.size();
    out.resize(n);
    for (size_t i = 0; i < n; ++i) {
        out[i].pos = base[i].pos + k[i].pos * dt;
        out[i].vel = base[i].vel + k[i].vel * dt;
        out[i].mass = base[i].mass;
        out[i].color = base[i].color;
    }
}

static void integrate_inplace(StarVector &base, const StarVector &k, float dt) {
    size_t n = base.size();
    for (size_t i = 0; i < n; ++i) {
        base[i].pos += k[i].pos * dt;
        base[i].vel += k[i].vel * dt;
    }
}

// Sample trail points and age them — called multiple times per frame
static void sample_and_age_trails(float dt) {
    size_t n = stars.size();
    while (trails.size() < n) {
        trails.push_back(Trail{.points = {}, .color = stars[trails.size()].color});
    }
    for (size_t i = 0; i < n; ++i) {
        auto &trail = trails[i];
        trail.color = stars[i].color;

        for (auto &p : trail.points) p.age += dt;

        if (trail.points.empty()) {
            TrailPoint tp;
            tp.pos = stars[i].pos;
            tp.age = 0.0f;
            trail.points.push_back(tp);
        } else {
            float dist = glm::length(stars[i].pos - trail.points.back().pos);
            if (dist >= trail_min_dist) {
                TrailPoint tp;
                tp.pos = stars[i].pos;
                tp.age = 0.0f;
                trail.points.push_back(tp);
            }
        }

        size_t write = 0;
        for (size_t j = 0; j < trail.points.size(); ++j) {
            if (trail.points[j].age < trail_max_age) {
                if (write != j) trail.points[write] = trail.points[j];
                write++;
            }
        }
        trail.points.resize(write);

        if (trail.points.size() > trail_max_points_per_star) {
            trail.points.erase(trail.points.begin(), trail.points.end() - trail_max_points_per_star);
        }
    }
    while (trails.size() > n) {
        trails.pop_back();
    }

    // Age orphan trails (no new points added, they just fade out)
    for (auto it = orphan_trails.begin(); it != orphan_trails.end(); ) {
        for (auto &p : it->points) p.age += dt;
        size_t write = 0;
        for (size_t j = 0; j < it->points.size(); ++j) {
            if (it->points[j].age < trail_max_age) {
                if (write != j) it->points[write] = it->points[j];
                write++;
            }
        }
        it->points.resize(write);
        if (it->points.empty()) {
            it = orphan_trails.erase(it);
        } else {
            ++it;
        }
    }
}

// Merge collisions: if two items are closer than merge_distance, merge into one (inelastic)
static void handle_collisions(StarVector &starsv) {
    bool merged = true;
    while (merged) {
        merged = false;
        size_t n = starsv.size();
        for (size_t i = 0; i < n; ++i) {
            for (size_t j = i + 1; j < n; ++j) {
                float dist = glm::length(starsv[j].pos - starsv[i].pos);
                if (dist < merge_distance) {
                    Star s;
                    s.mass = starsv[i].mass + starsv[j].mass;
                    s.pos = (starsv[i].pos * starsv[i].mass + starsv[j].pos * starsv[j].mass) / s.mass;
                    s.vel = (starsv[i].vel * starsv[i].mass + starsv[j].vel * starsv[j].mass) / s.mass;
                    s.color = distinct_color_from(starsv);
                    // move both old trails to orphan_trails (they fade out naturally)
                    orphan_trails.push_back(std::move(trails[i]));
                    orphan_trails.push_back(std::move(trails[j]));
                    // erase old entries, create new empty trail for merged star
                    trails.erase(trails.begin() + j);
                    trails.erase(trails.begin() + i);
                    trails.push_back(Trail{.points = {}, .color = s.color});
                    // remove stars, push merged (j > i)
                    starsv.erase(starsv.begin() + j);
                    starsv.erase(starsv.begin() + i);
                    starsv.push_back(s);
                    merged = true;
                    goto next_round;
                }
            }
        }
    next_round: ;
    }
}

static void substep_rk4(float dt) {
    StarVector k1, k2, k3, k4, tmp;
    derivative(stars, k1);                  // k1 = f(y)
    integrate_to(tmp, stars, k1, dt / 2.0f);   // tmp = y + k1/2 dt
    derivative(tmp, k2);                    // k2 = f(tmp)
    integrate_to(tmp, stars, k2, dt / 2.0f);   // tmp = y + k2/2 dt
    derivative(tmp, k3);                    // k3 = f(tmp)
    integrate_to(tmp, stars, k3, dt);          // tmp = y + k3 dt
    derivative(tmp, k4);                    // k4 = f(tmp)

    // combine into k = 1/6 k1 + 1/3 k2 + 1/3 k3 + 1/6 k4
    size_t n = stars.size();
    StarVector k(n);
    for (size_t i = 0; i < n; ++i) {
        k[i].pos = (k1[i].pos + k2[i].pos * 2.0f + k3[i].pos * 2.0f + k4[i].pos) * (1.0f / 6.0f);
        k[i].vel = (k1[i].vel + k2[i].vel * 2.0f + k3[i].vel * 2.0f + k4[i].vel) * (1.0f / 6.0f);
        k[i].mass = stars[i].mass;
        k[i].color = stars[i].color;
    }
    integrate_inplace(stars, k, dt);
    handle_collisions(stars);
}

void advance(float dt) {
    constexpr size_t n = INTEGRATOR_SUBSTEPS;
    const float subdt = dt / static_cast<float>(n);
    constexpr size_t SAMPLE_EVERY = 5;
    for (size_t i = 0; i < n; ++i) {
        substep_rk4(subdt);
        if ((i + 1) % SAMPLE_EVERY == 0) {
            sample_and_age_trails(subdt * static_cast<float>(SAMPLE_EVERY));
        }
    }
    /* printf("Energy: %f\n", energy()); */
}

static bool dragging = false;
static glm::vec2 drag_start, drag_end;
static bool panning = false;
static glm::vec2 pan_cam_start;
static double pan_sx, pan_sy;
static int pan_w, pan_h;

static glm::vec2 screen_to_world(double sx, double sy, int width, int height) {
    float nx = static_cast<float>(sx) / static_cast<float>(width);
    float ny = static_cast<float>(sy) / static_cast<float>(height);
    float wx = (nx * 2.0f - 1.0f) * aspect + camera_offset.x;
    float wy = (1.0f - ny * 2.0f) + camera_offset.y;
    return glm::vec2(wx, wy);
}

static void add_star_world(const glm::vec2 &pos, const glm::vec2 &vel, float mass = 1.0f) {
    Star s;
    s.pos = pos;
    s.vel = vel;
    s.mass = mass;
    s.color = distinct_color_from(stars);
    stars.push_back(s);
    trails.push_back(Trail{.points = {}, .color = s.color});
    ++total_stars_ever;
}

static void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    (void)mods;
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            dragging = true;
            int w, h; glfwGetWindowSize(window, &w, &h);
            double sx, sy; glfwGetCursorPos(window, &sx, &sy);
            drag_start = screen_to_world(sx, sy, w, h);
            drag_end = drag_start;
        } else if (action == GLFW_RELEASE && dragging) {
            dragging = false;
            int w, h; glfwGetWindowSize(window, &w, &h);
            double sx, sy; glfwGetCursorPos(window, &sx, &sy);
            drag_end = screen_to_world(sx, sy, w, h);
            glm::vec2 vel = (drag_end - drag_start) * mouse_speed_factor;
            add_star_world(drag_start, vel, 1.0f);
        }
    } else if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        if (action == GLFW_PRESS) {
            panning = true;
            pan_cam_start = camera_offset;
            glfwGetCursorPos(window, &pan_sx, &pan_sy);
            glfwGetWindowSize(window, &pan_w, &pan_h);
        } else if (action == GLFW_RELEASE) {
            panning = false;
        }
    }
}

static void cursor_pos_callback(GLFWwindow* window, double xpos, double ypos) {
    if (dragging) {
        int w, h; glfwGetWindowSize(window, &w, &h);
        drag_end = screen_to_world(xpos, ypos, w, h);
    } else if (panning) {
        float dx = static_cast<float>((pan_sx - xpos) / pan_w * 2.0 * aspect);
        float dy = static_cast<float>((ypos - pan_sy) / pan_h * 2.0);
        camera_offset.x = pan_cam_start.x + dx;
        camera_offset.y = pan_cam_start.y + dy;
    }
}

static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    (void)scancode; (void)mods;
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
    if (key == GLFW_KEY_SPACE && action == GLFW_PRESS) {
        paused = !paused;
    }
    if (key == GLFW_KEY_R && action == GLFW_PRESS) {
        stars.clear();
        trails.clear();
        orphan_trails.clear();
        total_stars_ever = 0;
        paused = false;
    }
    if (key == GLFW_KEY_G && action == GLFW_PRESS) {
        show_grid = !show_grid;
    }
    if (key == GLFW_KEY_F11 && action == GLFW_PRESS) {
        g_fullscreen = !g_fullscreen;
        if (g_fullscreen) {
            glfwGetWindowPos(window, &g_win_x, &g_win_y);
            glfwGetWindowSize(window, &g_win_w, &g_win_h);
            GLFWmonitor *mon = glfwGetPrimaryMonitor();
            const GLFWvidmode *m = glfwGetVideoMode(mon);
            glfwSetWindowMonitor(window, mon, 0, 0, m->width, m->height, m->refreshRate);
        } else {
            glfwSetWindowMonitor(window, NULL, g_win_x, g_win_y, g_win_w, g_win_h, 0);
        }
    }
}

static void window_size_callback(GLFWwindow* window, int width, int height) {
    (void)window;
    if (height == 0) height = 1;
    glViewport(0, 0, width, height);
    aspect = (float)width / (float)height;
}

int main() {
    if (!glfwInit()) {
        return -1;
    }
    int argn = 1;
    char arg0[] = "opencode";
    char *argv[1] = {arg0};
    glutInit(&argn, argv);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    GLFWmonitor *monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode *mode = glfwGetVideoMode(monitor);
    g_win_h = mode->height * 3 / 4;
    g_win_w = g_win_h * 16 / 9;
    g_win_x = (mode->width - g_win_w) / 2;
    g_win_y = (mode->height - g_win_h) / 2;
    GLFWwindow *window = glfwCreateWindow(g_win_w, g_win_h, "Trisolar", NULL, NULL);
    glfwSetWindowPos(window, g_win_x, g_win_y);
    aspect = (float)g_win_w / (float)g_win_h;
    if (!window) {
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glViewport(0, 0, g_win_w, g_win_h);
    g_window = window;
    glfwSetKeyCallback(window, key_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_pos_callback);
    glfwSetWindowSizeCallback(window, window_size_callback);

    init();
    double t0 = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        double t1 = glfwGetTime();
        float dt = (float)(t1 - t0);
        if (!paused) advance(dt);
        render(dt);
        t0 = t1;
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
