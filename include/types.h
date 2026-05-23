#pragma once
#include <glm/glm.hpp>
#include <vector>
#include <cstddef>

struct Star {
    glm::vec2 pos;
    glm::vec2 vel;
    float mass;
    glm::vec3 color; // light color for rendering
};

using StarVector = std::vector<Star>;

struct TrailPoint {
    glm::vec2 pos;
    float age;
};

struct Trail {
    std::vector<TrailPoint> points;
    glm::vec3 color;
};
