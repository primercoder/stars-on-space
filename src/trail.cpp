#include "trail.h"
#include "simulation.h"

void TrailManager::reset() {
    trails_.clear();
    orphans_.clear();
}

void TrailManager::orphanIndex(size_t idx) {
    if (idx < trails_.size()) {
        orphans_.push_back(std::move(trails_[idx]));
        trails_.erase(trails_.begin() + idx);
    }
}

void TrailManager::sample(const Simulation& sim, float maxAge) {
    size_t n = sim.stars().size();

    // Grow trail list to match star count (new stars added by user)
    while (trails_.size() < n)
        trails_.push_back(Trail{});

    for (size_t i = 0; i < n && i < trails_.size(); ++i) {
        auto& trail = trails_[i];
        trail.color = sim.stars()[i].color;

        float ageStep = maxAge / static_cast<float>(Config::INTEGRATOR_SUBSTEPS);
        for (auto& p : trail.points) p.age += ageStep;

        if (trail.points.empty()) {
            trail.points.push_back({sim.stars()[i].pos, 0.0f});
        } else {
            float dist = glm::length(sim.stars()[i].pos - trail.points.back().pos);
            if (dist >= Config::TRAIL_MIN_DIST) {
                trail.points.push_back({sim.stars()[i].pos, 0.0f});
            }
        }
    }

    // Trim trail sizes and enforce max age
    for (auto& trail : trails_) {
        size_t write = 0;
        for (size_t j = 0; j < trail.points.size(); ++j) {
            if (trail.points[j].age < maxAge) {
                if (write != j) trail.points[write] = trail.points[j];
                write++;
            }
        }
        trail.points.resize(write);
        if (trail.points.size() > Config::TRAIL_MAX_POINTS) {
            trail.points.erase(trail.points.begin(),
                               trail.points.end() - Config::TRAIL_MAX_POINTS);
        }
    }

    // Shrink trail list to match star count (shouldn't happen since collisions
    // are handled via orphanIndex, but be safe)
    while (trails_.size() > n) {
        orphans_.push_back(std::move(trails_.back()));
        trails_.pop_back();
    }

    // Age and trim orphan trails
    ageAndTrim(orphans_, maxAge);
}

void TrailManager::ageAndTrim(std::vector<Trail>& tv, float maxAge) {
    float ageStep = maxAge / Config::INTEGRATOR_SUBSTEPS;
    for (auto it = tv.begin(); it != tv.end(); ) {
        for (auto& p : it->points) p.age += ageStep;
        size_t write = 0;
        for (size_t j = 0; j < it->points.size(); ++j) {
            if (it->points[j].age < maxAge) {
                if (write != j) it->points[write] = it->points[j];
                write++;
            }
        }
        it->points.resize(write);
        if (it->points.empty())
            it = tv.erase(it);
        else
            ++it;
    }
}
