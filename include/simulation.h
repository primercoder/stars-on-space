#pragma once
#include "types.h"
#include "config.h"
#include <random>

class TrailManager;

class Simulation {
public:
    Simulation() = default;

    void init(size_t numStars);
    void reset();
    void advance(float dt);
    void handleCollisions(TrailManager& trails);
    void addStar(const glm::vec2& pos, const glm::vec2& vel, float mass);
    void removeStar(size_t index);
    float energy() const;

    static float physicalRadius(float mass) {
        return Config::MERGE_RADIUS_SCALE * std::pow(mass, 1.0f / 3.0f);
    }

    void presetRandom(size_t count);
    void presetBinary();
    void presetSolarSystem();
    void presetRing(size_t count);

    StarVector&       stars()       { return stars_; }
    const StarVector& stars() const { return stars_; }
    size_t totalEver() const        { return totalEver_; }

    void setG(float g) { G_ = g; }
    float getG() const { return G_; }

    int nextId() const { return nextId_; }

private:
    StarVector stars_;
    size_t totalEver_ = 0;
    int nextId_ = 0;
    float G_ = Config::G_DEFAULT;
    std::mt19937 rng_;

    glm::vec3 generateLightColor();
    glm::vec3 distinctColorFrom(const StarVector& existing);

    void derivative(const StarVector& src, StarVector& dst) const;
    void integrateTo(StarVector& out, const StarVector& base,
                     const StarVector& k, float dt) const;
    void integrateInplace(StarVector& base, const StarVector& k, float dt) const;
    void substepRK4(float dt);
};
