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

void Simulation::init(size_t numStars) {
    auto unif = std::uniform_real_distribution<float>(-1.0f, 1.0f);
    auto unif2 = std::uniform_real_distribution<float>(-0.3f, 0.3f);
    auto seed = std::random_device{}();
    rng_ = std::mt19937(seed);

    stars_.clear();
    nextId_ = 0;
    stars_.reserve(numStars);
    for (size_t i = 0; i < numStars; ++i) {
        Star s;
        s.pos = glm::vec2(unif(rng_), unif(rng_));
        s.vel = glm::vec2(unif2(rng_), unif2(rng_)) * Config::SPEED_SCALE;
        s.mass = 1.0f;
        s.color = distinctColorFrom(stars_);
        s.id = nextId_++;
        stars_.push_back(s);
    }
    totalEver_ += numStars;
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

float Simulation::energy() const {
    double potE = 0.0;
    for (size_t i = 0; i < stars_.size(); i++) {
        for (size_t j = i + 1; j < stars_.size(); j++) {
            double r = glm::length(stars_[j].pos - stars_[i].pos);
            const double minR = Config::MIN_RADIUS;
            if (r < minR) r = minR;
            potE += -static_cast<double>(G_) * stars_[i].mass * stars_[j].mass / r;
        }
    }
    double movE = 0.0;
    for (auto& s : stars_) {
        double v = glm::length(s.vel);
        movE += 0.5 * s.mass * v * v;
    }
    return static_cast<float>(movE + potE);
}

void Simulation::addStar(const glm::vec2& pos, const glm::vec2& vel, float mass) {
    Star s;
    s.pos = pos;
    s.vel = vel;
    s.mass = mass;
    s.color = distinctColorFrom(stars_);
    s.id = nextId_++;
    stars_.push_back(s);
    ++totalEver_;
}

// --- Presets ---

void Simulation::presetRandom(size_t count) {
    reset();
    auto unif = std::uniform_real_distribution<float>(-1.0f, 1.0f);
    auto unif2 = std::uniform_real_distribution<float>(-0.3f, 0.3f);
    auto seed = std::random_device{}();
    rng_ = std::mt19937(seed);

    stars_.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        Star s;
        s.pos = glm::vec2(unif(rng_), unif(rng_));
        s.vel = glm::vec2(unif2(rng_), unif2(rng_)) * Config::SPEED_SCALE;
        s.mass = 1.0f;
        s.color = distinctColorFrom(stars_);
        s.id = nextId_++;
        stars_.push_back(s);
    }
    totalEver_ += count;
}

void Simulation::presetBinary() {
    reset();
    auto seed = std::random_device{}();
    rng_ = std::mt19937(seed);

    float dist = 0.3f;
    float v = std::sqrt(G_ * 1.0f / (2.0f * dist));

    Star s1, s2;
    s1.pos = glm::vec2(-dist / 2.0f, 0.0f);
    s1.vel = glm::vec2(0.0f, v);
    s1.mass = 1.0f;
    s1.color = glm::vec3(1.0f, 0.6f, 0.6f);
    s1.id = nextId_++;

    s2.pos = glm::vec2(dist / 2.0f, 0.0f);
    s2.vel = glm::vec2(0.0f, -v);
    s2.mass = 1.0f;
    s2.color = glm::vec3(0.6f, 0.6f, 1.0f);
    s2.id = nextId_++;

    stars_.push_back(s1);
    stars_.push_back(s2);
    totalEver_ += 2;
}

void Simulation::presetSolarSystem() {
    reset();
    auto seed = std::random_device{}();
    rng_ = std::mt19937(seed);

    float sunMass = 50.0f;
    Star sun;
    sun.pos = glm::vec2(0.0f, 0.0f);
    sun.vel = glm::vec2(0.0f, 0.0f);
    sun.mass = sunMass;
    sun.color = glm::vec3(1.0f, 0.9f, 0.5f);
    sun.id = nextId_++;
    stars_.push_back(sun);

    struct PlanetSpec { float orbit; float mass; };
    PlanetSpec planets[] = {
        {0.20f, 0.02f}, {0.32f, 0.04f}, {0.48f, 0.03f},
        {0.65f, 0.06f}, {0.85f, 0.05f},
    };

    std::uniform_real_distribution<float> angleDist(0.0f, 6.2832f);

    for (auto& p : planets) {
        float angle = angleDist(rng_);
        float orbVel = std::sqrt(G_ * sunMass / p.orbit);

        Star pl;
        pl.pos = glm::vec2(std::cos(angle) * p.orbit, std::sin(angle) * p.orbit);
        pl.vel = glm::vec2(-std::sin(angle) * orbVel, std::cos(angle) * orbVel);
        pl.mass = p.mass;
        pl.color = distinctColorFrom(stars_);
        pl.id = nextId_++;
        stars_.push_back(pl);
    }
    totalEver_ = stars_.size();
}

void Simulation::presetRing(size_t count) {
    reset();
    auto seed = std::random_device{}();
    rng_ = std::mt19937(seed);

    float radius = 0.5f;
    float orbVel = std::sqrt(G_ * static_cast<float>(count) * 0.5f / radius);

    for (size_t i = 0; i < count; ++i) {
        float angle = static_cast<float>(i) / count * 6.2832f;
        Star s;
        s.pos = glm::vec2(std::cos(angle) * radius, std::sin(angle) * radius);
        s.vel = glm::vec2(-std::sin(angle) * orbVel, std::cos(angle) * orbVel);
        s.mass = 0.5f;
        s.color = distinctColorFrom(stars_);
        s.id = nextId_++;
        stars_.push_back(s);
    }
    totalEver_ += count;
}

// --- Physics ---

void Simulation::derivative(const StarVector& src, StarVector& dst) const {
    size_t n = src.size();
    dst.assign(n, Star());
    for (size_t i = 0; i < n; ++i) {
        dst[i].pos = src[i].vel;
        glm::vec2 acc(0.0f);
        for (size_t j = 0; j < n; ++j) {
            if (i == j) continue;
            auto r12 = src[j].pos - src[i].pos;
            float r2 = glm::dot(r12, r12);
            const float minR2 = Config::MIN_RADIUS * Config::MIN_RADIUS;
            if (r2 < minR2) r2 = minR2;
            float invR = 1.0f / std::sqrt(r2);
            float invR3 = invR * invR * invR;
            acc += static_cast<float>(G_ * src[j].mass) * r12 * invR3;
        }
        dst[i].vel = acc;
    }
}

void Simulation::integrateTo(StarVector& out, const StarVector& base,
                              const StarVector& k, float dt) const {
    size_t n = base.size();
    out.resize(n);
    for (size_t i = 0; i < n; ++i) {
        out[i].pos  = base[i].pos  + k[i].pos * dt;
        out[i].vel  = base[i].vel  + k[i].vel * dt;
        out[i].mass = base[i].mass;
        out[i].color = base[i].color;
    }
}

void Simulation::integrateInplace(StarVector& base, const StarVector& k, float dt) const {
    for (size_t i = 0; i < base.size(); ++i) {
        base[i].pos += k[i].pos * dt;
        base[i].vel += k[i].vel * dt;
    }
}

void Simulation::substepRK4(float dt) {
    StarVector k1, k2, k3, k4, tmp;
    derivative(stars_, k1);
    integrateTo(tmp, stars_, k1, dt / 2.0f);
    derivative(tmp, k2);
    integrateTo(tmp, stars_, k2, dt / 2.0f);
    derivative(tmp, k3);
    integrateTo(tmp, stars_, k3, dt);
    derivative(tmp, k4);

    size_t n = stars_.size();
    StarVector k(n);
    for (size_t i = 0; i < n; ++i) {
        k[i].pos  = (k1[i].pos + k2[i].pos * 2.0f + k3[i].pos * 2.0f + k4[i].pos) * (1.0f / 6.0f);
        k[i].vel  = (k1[i].vel + k2[i].vel * 2.0f + k3[i].vel * 2.0f + k4[i].vel) * (1.0f / 6.0f);
        k[i].mass = stars_[i].mass;
        k[i].color = stars_[i].color;
    }
    integrateInplace(stars_, k, dt);
}

void Simulation::handleCollisions(TrailManager& trails) {
    bool merged = true;
    while (merged) {
        merged = false;
        size_t n = stars_.size();
        for (size_t i = 0; i < n; ++i) {
            for (size_t j = i + 1; j < n; ++j) {
                float dist = glm::length(stars_[j].pos - stars_[i].pos);
                float r1 = physicalRadius(stars_[i].mass);
                float r2 = physicalRadius(stars_[j].mass);
                if (dist < r1 + r2) {
                    Star s;
                    s.mass = stars_[i].mass + stars_[j].mass;
                    s.pos  = (stars_[i].pos * stars_[i].mass +
                              stars_[j].pos * stars_[j].mass) / s.mass;
                    s.vel  = (stars_[i].vel * stars_[i].mass +
                              stars_[j].vel * stars_[j].mass) / s.mass;
                    s.color = distinctColorFrom(stars_);
                    s.id = std::min(stars_[i].id, stars_[j].id);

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

void Simulation::advance(float dt) {
    constexpr size_t n = Config::INTEGRATOR_SUBSTEPS;
    const float subdt = dt / static_cast<float>(n);
    for (size_t i = 0; i < n; ++i) {
        substepRK4(subdt);
    }
}
