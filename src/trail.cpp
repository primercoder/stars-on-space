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

void TrailManager::sample(const Simulation& sim, float maxAge, float dt) {
    size_t n = sim.stars().size();

    while (trails_.size() < n)
        trails_.push_back(Trail{});

    for (size_t i = 0; i < n && i < trails_.size(); ++i) {
        auto& trail = trails_[i];
        trail.color = sim.stars()[i].color;
        trail.starRadiusAU = static_cast<float>(sim.stars()[i].radius * Constants::DISPLAY_SCALE);
        if (trail.starRadiusAU < 1e-12f) trail.starRadiusAU = 4e-3f;

        for (auto& p : trail.points) p.age += dt;

        if (trail.points.empty()) {
            trail.points.push_back({sim.stars()[i].pos, 0.0f});
        } else {
            double dist = glm::length(sim.stars()[i].pos - trail.points.back().pos);
            if (dist >= Config::TRAIL_MIN_DIST) {
                trail.points.push_back({sim.stars()[i].pos, 0.0f});
            }
        }
    }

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

    while (trails_.size() > n) {
        orphans_.push_back(std::move(trails_.back()));
        trails_.pop_back();
    }

    ageAndTrim(orphans_, maxAge, dt);

    applyMemoryCap();
}

void TrailManager::ageAndTrim(std::vector<Trail>& tv, float maxAge, float dt) {
    for (auto it = tv.begin(); it != tv.end(); ) {
        for (auto& p : it->points) p.age += dt;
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

void TrailManager::applyMemoryCap() {
    size_t totalPts = 0;
    for (auto& t : trails_) totalPts += t.points.size();
    for (auto& t : orphans_) totalPts += t.points.size();

    if (totalPts <= Config::MAX_TOTAL_POINTS) return;

    float ratio = static_cast<float>(Config::MAX_TOTAL_POINTS) / static_cast<float>(totalPts);

    auto trimPoints = [ratio](std::vector<Trail>& tv) {
        for (auto& t : tv) {
            if (t.points.size() <= 2) continue;
            size_t keep = static_cast<size_t>(t.points.size() * ratio);
            if (keep < 2) keep = 2;
            if (t.points.size() > keep)
                t.points.erase(t.points.begin(), t.points.end() - keep);
        }
    };

    trimPoints(trails_);
    trimPoints(orphans_);

    size_t newTotal = 0;
    for (auto& t : trails_) newTotal += t.points.size();
    for (auto& t : orphans_) newTotal += t.points.size();

    if (newTotal <= Config::MAX_TOTAL_POINTS) return;

    size_t totalObjs = trails_.size() + orphans_.size();
    if (totalObjs <= 1) return;

    size_t budget = Config::MAX_TOTAL_POINTS;
    size_t minPerObj = (budget / totalObjs < 2) ? (budget / totalObjs) : 2lu;
    if (minPerObj < 1) minPerObj = 1;

    auto cullTrails = [minPerObj, budget, totalObjs](std::vector<Trail>& tv, size_t& used) {
        for (auto it = tv.begin(); it != tv.end(); ) {
            if (used + it->points.size() <= budget) {
                used += it->points.size();
                ++it;
                continue;
            }
            size_t remaining = tv.end() - it;
            size_t share = (remaining > 0 && budget > used) ? (budget - used) / remaining : 0;
            if (share < 1) share = 1;
            if (it->points.size() > share) {
                it->points.erase(it->points.begin(), it->points.end() - share);
            }
            if (it->points.empty()) {
                it = tv.erase(it);
            } else {
                used += it->points.size();
                ++it;
            }
        }
    };

    size_t used = 0;
    cullTrails(trails_, used);
    cullTrails(orphans_, used);
}
