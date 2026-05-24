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

    // ── memory cap: if total points across all trails exceeds 200k, trim aggressively ──
    size_t totalPts = 0;
    for (auto& t : trails_) totalPts += t.points.size();
    for (auto& t : orphans_) totalPts += t.points.size();
    constexpr size_t MAX_TOTAL_POINTS = 200000;
    if (totalPts > MAX_TOTAL_POINTS) {
        float ratio = static_cast<float>(MAX_TOTAL_POINTS) / static_cast<float>(totalPts);
        for (auto& t : trails_) {
            size_t keep = static_cast<size_t>(t.points.size() * ratio);
            if (keep < 2) keep = 2;
            if (t.points.size() > keep)
                t.points.erase(t.points.begin(), t.points.end() - keep);
        }
        for (auto& t : orphans_) {
            size_t keep = static_cast<size_t>(t.points.size() * ratio);
            if (keep < 2) keep = 2;
            if (t.points.size() > keep)
                t.points.erase(t.points.begin(), t.points.end() - keep);
        }
    }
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
