#pragma once
#include <glm/glm.hpp>
#include "config.h"

class Camera {
public:
    glm::vec2 offset = glm::vec2(0.0f);
    float zoom = 1.0f;

    glm::vec2 screenToWorld(double sx, double sy, int w, int h, float aspect) const;
    void pan(double dx, double dy, float aspect, float panSpeed);
    void zoomBy(double factor, float aspect);
    void jumpTo(const glm::vec2& pos) { offset = pos; zoom = 1.5f; }
};
