#pragma once
#include "types.h"
#include "config.h"
#include <vector>

class Simulation; // forward declaration

class TrailManager {
public:
    TrailManager() = default;

    void reset();
    void sample(const Simulation& sim, float maxAge, float dt);
    void orphanIndex(size_t idx);

    std::vector<Trail>&       trails()       { return trails_; }
    const std::vector<Trail>& trails() const { return trails_; }
    std::vector<Trail>&       orphans()       { return orphans_; }
    const std::vector<Trail>& orphans() const { return orphans_; }

private:
    std::vector<Trail> trails_;
    std::vector<Trail> orphans_;

    void ageAndTrim(std::vector<Trail>& tv, float maxAge, float dt);
    void applyMemoryCap();
};
