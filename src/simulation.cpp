#include "simulation.h"
#include "trail.h"
#include <algorithm>
#include <cmath>

glm::vec3 Simulation::generateLightColor() {
    std::uniform_real_distribution<float> d(Config::COLOR_LOW, Config::COLOR_HIGH);
    return glm::vec3(d(rng_), d(rng_), d(rng_));
}

glm::vec3 Simulation::distinctColorFrom(const StarVector& existing) {
    for (int tries = 0; tries < Config::COLOR_MAX_TRIES; ++tries) {
        auto c = generateLightColor();
        bool ok = true;
        for (auto& s : existing)
            if (glm::length(c - s.color) < Config::COLOR_MIN_DIST) { ok = false; break; }
        if (ok) return c;
    }
    return generateLightColor();
}

void Simulation::init() {
    stars_.clear();
    nextId_ = 0;
    totalEver_ = 0;
}

void Simulation::reset() {
    stars_.clear();
    nextId_ = 0;
    totalEver_ = 0;
}

void Simulation::removeStar(size_t index) {
    if (index < stars_.size())
        stars_.erase(stars_.begin() + index);
}

double Simulation::energy() const {
    double potE = 0.0;
    for (size_t i = 0; i < stars_.size(); i++) {
        for (size_t j = i + 1; j < stars_.size(); j++) {
            double r = glm::length(stars_[j].pos - stars_[i].pos);
            const double minR = Config::MIN_RADIUS;
            if (r < minR) r = minR;
            potE += -G_ * stars_[i].mass * stars_[j].mass / r;
        }
    }
    double movE = 0.0;
    for (auto& s : stars_) {
        double v = glm::length(s.vel);
        movE += 0.5 * s.mass * v * v;
    }
    return movE + potE;
}

bool Simulation::addStar(const glm::dvec2& pos, const glm::dvec2& vel,
                          double mass, double radius) {
    if (stars_.size() >= Config::MAX_STARS) return false;
    Star s;
    s.pos = pos;
    s.vel = vel;
    s.mass = mass;
    s.radius = radius;
    s.color = distinctColorFrom(stars_);
    s.id = nextId_++;
    stars_.push_back(s);
    ++totalEver_;
    return true;
}

// --- Presets ---

void Simulation::presetBinary(TrailManager* trails) {
    reset();
    if (trails) trails->reset();
    auto seed = std::random_device{}();
    rng_ = std::mt19937(seed);

    // Two solar-mass stars separated by 0.05 AU
    double dist = 0.3 * Constants::AU;
    double mass = Constants::SOLAR_MASS;

    // Circular orbit around common COM
    // v = sqrt(G * M_total / (4 * r_com)) where r_com = dist/2
    // For equal masses: each orbits COM at dist/2
    // G * M1 * M2 / dist^2 = M1 * v^2 / (dist/2)
    // v^2 = G * M_other / (2 * dist)
    double v = std::sqrt(G_ * mass / (2.0 * dist));

    Star s1, s2;
    s1.pos = glm::dvec2(-dist / 2.0, 0.0);
    s1.vel = glm::dvec2(0.0, v);
    s1.mass = mass;
    s1.radius = Constants::SOLAR_RADIUS;
    s1.color = glm::vec3(1.0f, 0.6f, 0.6f);
    s1.id = nextId_++;

    s2.pos = glm::dvec2(dist / 2.0, 0.0);
    s2.vel = glm::dvec2(0.0, -v);
    s2.mass = mass;
    s2.radius = Constants::SOLAR_RADIUS;
    s2.color = glm::vec3(0.6f, 0.6f, 1.0f);
    s2.id = nextId_++;

    stars_.push_back(s1);
    stars_.push_back(s2);
    totalEver_ += 2;
}

void Simulation::presetSolarSystem(TrailManager* trails) {
    reset();
    if (trails) trails->reset();
    auto seed = std::random_device{}();
    rng_ = std::mt19937(seed);

    // Sun
    Star sun;
    sun.pos = glm::dvec2(0.0);
    sun.vel = glm::dvec2(0.0);
    sun.mass = Constants::SOLAR_MASS;
    sun.radius = Constants::SOLAR_RADIUS;
    sun.color = glm::vec3(1.0f, 0.9f, 0.5f);
    sun.id = nextId_++;
    stars_.push_back(sun);

    // Real solar system (simplified circular orbits)
    struct PlanetData {
        const char* name;
        double orbitAU;
        double mass;      // kg
        double radius;    // m
        glm::vec3 color;
    };
    PlanetData planets[] = {
        {"Mercury", 0.387, 3.301e23, 2.4397e6,  {0.7f,0.7f,0.7f}},
        {"Venus",   0.723, 4.867e24, 6.0518e6,  {0.9f,0.7f,0.3f}},
        {"Earth",   1.000, 5.972e24, 6.371e6,   {0.3f,0.6f,1.0f}},
        {"Mars",    1.524, 6.417e23, 3.3895e6,  {0.8f,0.4f,0.2f}},
        {"Jupiter", 5.203, 1.898e27, 6.9911e7,  {0.8f,0.6f,0.4f}},
        {"Saturn",  9.537, 5.683e26, 5.8232e7,  {0.7f,0.7f,0.5f}},
    };

    std::uniform_real_distribution<double> angleDist(0.0, 2.0 * Constants::PI);

    for (auto& p : planets) {
        double orbitR = p.orbitAU * Constants::AU;
        double orbVel = std::sqrt(G_ * sun.mass / orbitR);
        double angle = angleDist(rng_);

        Star pl;
        pl.pos = glm::dvec2(std::cos(angle) * orbitR, std::sin(angle) * orbitR);
        pl.vel = glm::dvec2(-std::sin(angle) * orbVel, std::cos(angle) * orbVel);
        pl.mass = p.mass;
        pl.radius = p.radius;
        pl.color = p.color;
        pl.id = nextId_++;
        stars_.push_back(pl);
    }
    totalEver_ = stars_.size();
}

void Simulation::presetRing(size_t count, TrailManager* trails) {
    reset();
    if (trails) trails->reset();
    auto seed = std::random_device{}();
    rng_ = std::mt19937(seed);
    std::uniform_real_distribution<double> angleDist(0.0, 2.0 * Constants::PI);

    double radius = 0.1 * Constants::AU;
    double bodyMass = Constants::EARTH_MASS * 0.1;
    // Total mass of the ring exerts collective gravity; approximate with
    // central-point-mass approximation: v = sqrt(G * totalMass / radius)
    // where totalMass ≈ count * bodyMass
    double totalMass = static_cast<double>(count) * bodyMass;
    double orbVel = std::sqrt(G_ * totalMass / radius);

    for (size_t i = 0; i < count; ++i) {
        double angle = angleDist(rng_);
        Star s;
        s.pos = glm::dvec2(std::cos(angle) * radius, std::sin(angle) * radius);
        s.vel = glm::dvec2(-std::sin(angle) * orbVel, std::cos(angle) * orbVel);
        s.mass = bodyMass;
        s.radius = 0.3 * Constants::EARTH_RADIUS;
        s.color = distinctColorFrom(stars_);
        s.id = nextId_++;
        stars_.push_back(s);
    }
    totalEver_ += count;
}

// --- Physics (double-precision, SI) ---

void Simulation::derivative(const StarVector& src, StarVector& dst) const {
    size_t n = src.size();
    dst.assign(n, Star());
    for (size_t i = 0; i < n; ++i) {
        dst[i].pos = src[i].vel;
        glm::dvec2 acc(0.0);
        for (size_t j = 0; j < n; ++j) {
            if (i == j) continue;
            auto r12 = src[j].pos - src[i].pos;
            double r2 = glm::dot(r12, r12);
            const double minR2 = Config::MIN_RADIUS * Config::MIN_RADIUS;
            if (r2 < minR2) r2 = minR2;
            double invR = 1.0 / std::sqrt(r2);
            double invR3 = invR * invR * invR;
            acc += G_ * src[j].mass * r12 * invR3;
        }
        dst[i].vel = acc;
        // NaN/Inf guard: if acceleration is insane, zero it
        if (!std::isfinite(dst[i].vel.x) || !std::isfinite(dst[i].vel.y))
            dst[i].vel = glm::dvec2(0.0);
    }
}

void Simulation::integrateTo(StarVector& out, const StarVector& base,
                              const StarVector& k, double dt) const {
    size_t n = base.size();
    out.resize(n);
    for (size_t i = 0; i < n; ++i) {
        out[i].pos  = base[i].pos  + k[i].pos * dt;
        out[i].vel  = base[i].vel  + k[i].vel * dt;
        out[i].mass = base[i].mass;
        out[i].radius = base[i].radius;
        out[i].color = base[i].color;
    }
}

void Simulation::integrateInplace(StarVector& base, const StarVector& k, double dt) const {
    for (size_t i = 0; i < base.size(); ++i) {
        base[i].pos += k[i].pos * dt;
        base[i].vel += k[i].vel * dt;
    }
}

void Simulation::substepRK4(double dt) {
    size_t n = stars_.size();
    if (n == 0) return;

    derivative(stars_, rkK1_);
    integrateTo(rkTmp_, stars_, rkK1_, dt / 2.0);
    derivative(rkTmp_, rkK2_);
    integrateTo(rkTmp_, stars_, rkK2_, dt / 2.0);
    derivative(rkTmp_, rkK3_);
    integrateTo(rkTmp_, stars_, rkK3_, dt);
    derivative(rkTmp_, rkK4_);

    rkWeight_.resize(n);
    for (size_t i = 0; i < n; ++i) {
        rkWeight_[i].pos  = (rkK1_[i].pos + rkK2_[i].pos * 2.0 + rkK3_[i].pos * 2.0 + rkK4_[i].pos) * (1.0 / 6.0);
        rkWeight_[i].vel  = (rkK1_[i].vel + rkK2_[i].vel * 2.0 + rkK3_[i].vel * 2.0 + rkK4_[i].vel) * (1.0 / 6.0);
        rkWeight_[i].mass = stars_[i].mass;
        rkWeight_[i].radius = stars_[i].radius;
        rkWeight_[i].color = stars_[i].color;
    }
    integrateInplace(stars_, rkWeight_, dt);
    for (auto& s : stars_) {
        if (!std::isfinite(s.pos.x) || !std::isfinite(s.pos.y)) s.pos = glm::dvec2(0.0);
        if (!std::isfinite(s.vel.x) || !std::isfinite(s.vel.y)) s.vel = glm::dvec2(0.0);
    }
}

void Simulation::advance(double dt, TrailManager* trails) {
    constexpr size_t n = Config::INTEGRATOR_SUBSTEPS;
    const double subdt = dt / static_cast<double>(n);
    for (size_t i = 0; i < n; ++i) {
        substepRK4(subdt);
        if (trails && stars_.size() > 1) handleCollisions(*trails);
    }
}

void Simulation::handleCollisions(TrailManager& trails) {
    bool merged = true;
    while (merged) {
        merged = false;
        size_t n = stars_.size();
        for (size_t i = 0; i < n; ++i) {
            for (size_t j = i + 1; j < n; ++j) {
                double dist = glm::length(stars_[j].pos - stars_[i].pos);
                double rSum = stars_[i].radius + stars_[j].radius;
                if (dist < rSum) {
                    Star s;
                    double m1 = stars_[i].mass, m2 = stars_[j].mass;
                    double r1 = stars_[i].radius, r2 = stars_[j].radius;

                    s.mass = m1 + m2;
                    s.pos  = (stars_[i].pos * m1 + stars_[j].pos * m2) / s.mass;
                    s.vel  = (stars_[i].vel * m1 + stars_[j].vel * m2) / s.mass;

                    // Volume-conservative merge: V_new = V1 + V2
                    double v1 = r1 * r1 * r1;
                    double v2 = r2 * r2 * r2;
                    s.radius = std::cbrt(v1 + v2);

                    // Density = mass / volume(radius)
                    s.color = distinctColorFrom(stars_);
                    s.id = std::min(stars_[i].id, stars_[j].id);

                    // Safety: guard against NaN from extreme values
                    if (!std::isfinite(s.pos.x) || !std::isfinite(s.pos.y))
                        s.pos = (stars_[i].pos + stars_[j].pos) * 0.5;
                    if (!std::isfinite(s.vel.x) || !std::isfinite(s.vel.y))
                        s.vel = glm::dvec2(0.0);
                    if (!std::isfinite(s.radius) || s.radius <= 0.0)
                        s.radius = std::max(stars_[i].radius, stars_[j].radius);

                    trails.orphanIndex(j);
                    trails.orphanIndex(i);

                    stars_.erase(stars_.begin() + j);
                    stars_.erase(stars_.begin() + i);
                    stars_.push_back(s);
                    merged = true;
                    goto next_round;
                }
            }
        }
        next_round:;
    }
}
