#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <cstddef>
#include "config.h"

struct Star {
    glm::dvec2 pos;    // m
    glm::dvec2 vel;    // m/s
    double mass;       // kg
    double radius;     // m (physical, independent of mass)
    glm::vec3 color;   // rendering color (float OK)
    int id = -1;
};

using StarVector = std::vector<Star>;

struct TrailPoint {
    glm::dvec2 pos;    // m
    float age;
};

struct Trail {
    std::vector<TrailPoint> points;
    glm::vec3 color;
    float starRadiusAU = 0.0f; // physical radius in AU, for trail width scaling
};

// Convert between simulation (meters) and display (AU) coordinates
inline float toDisplayCoord(double simMeters) {
    return static_cast<float>(simMeters * Constants::DISPLAY_SCALE);
}
inline glm::vec2 toDisplay(glm::dvec2 sim) {
    return glm::vec2(sim * Constants::DISPLAY_SCALE);
}
inline double toSim(float displayUnits) {
    return static_cast<double>(displayUnits) / Constants::DISPLAY_SCALE;
}
inline glm::dvec2 toSimD(glm::vec2 disp) {
    return glm::dvec2(disp) / Constants::DISPLAY_SCALE;
}
