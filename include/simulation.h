#pragma once
#include "types.h"
#include "config.h"
#include <random>

class TrailManager;

class Simulation {
public:
    Simulation() = default;

    void init();
    void reset();
    void advance(double dt, TrailManager* trails = nullptr);
    void handleCollisions(TrailManager& trails);
    void addStar(const glm::dvec2& pos, const glm::dvec2& vel,
                 double mass, double radius);
    void removeStar(size_t index);
    double energy() const;

    // Presets
    void presetBinary();
    void presetSolarSystem();
    void presetRing(size_t count);

    StarVector&       stars()       { return stars_; }
    const StarVector& stars() const { return stars_; }
    size_t totalEver() const        { return totalEver_; }

    double getG() const { return G_; }
    void   setG(double g) { G_ = g; }

    int nextId() const { return nextId_; }

private:
    StarVector stars_;
    size_t totalEver_ = 0;
    int nextId_ = 0;
    double G_ = Config::G_DEFAULT;
    double spawnMass_   = Config::SPAWN_MASS;
    double spawnRadius_ = Config::SPAWN_RADIUS;
    std::mt19937 rng_;

    glm::vec3 generateLightColor();
    glm::vec3 distinctColorFrom(const StarVector& existing);

    void derivative(const StarVector& src, StarVector& dst) const;
    void integrateTo(StarVector& out, const StarVector& base,
                     const StarVector& k, double dt) const;
    void integrateInplace(StarVector& base, const StarVector& k, double dt) const;
    void substepRK4(double dt);
};
