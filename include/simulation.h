#pragma once
#include "types.h"
#include "config.h"
#include <random>

class TrailManager; // forward declaration

class Simulation {
public:
    Simulation() = default;

    void init(size_t numStars);
    void reset();
    void advance(float dt);
    void handleCollisions(TrailManager& trails);
    void addStar(const glm::vec2& pos, const glm::vec2& vel, float mass);
    float energy() const;

    // Preset patterns
    void presetRandom(size_t count);
    void presetBinary();
    void presetSolarSystem();
    void presetGalaxy(size_t count);
    void presetRing(size_t count);

    StarVector&       stars()       { return stars_; }
    const StarVector& stars() const { return stars_; }
    size_t totalEver() const        { return totalEver_; }

    // Runtime parameters
    void setG(float g)               { G_ = g; }
    float getG() const               { return G_; }
    void setMergeDistance(float d)   { mergeDistance_ = d; }
    float getMergeDistance() const   { return mergeDistance_; }

private:
    StarVector stars_;
    size_t totalEver_ = 0;
    float G_ = Config::G_DEFAULT;
    float mergeDistance_ = Config::MERGE_DISTANCE;
    std::mt19937 rng_;

    glm::vec3 generateLightColor();
    glm::vec3 distinctColorFrom(const StarVector& existing);

    void derivative(const StarVector& src, StarVector& dst) const;
    void integrateTo(StarVector& out, const StarVector& base,
                     const StarVector& k, float dt) const;
    void integrateInplace(StarVector& base, const StarVector& k, float dt) const;
    void substepRK4(float dt);
};
