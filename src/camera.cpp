#include "camera.h"

glm::vec2 Camera::screenToWorld(double sx, double sy, int w, int h, float aspect) const {
    float nx = static_cast<float>(sx) / static_cast<float>(w);
    float ny = static_cast<float>(sy) / static_cast<float>(h);
    float wx = (nx * 2.0f - 1.0f) * aspect / zoom + offset.x;
    float wy = (1.0f - ny * 2.0f) / zoom + offset.y;
    return glm::vec2(wx, wy);
}

void Camera::pan(double dx, double dy, float aspect) {
    // Intuitive drag: mouse right → view pans right (offset moves in drag direction)
    offset.x -= static_cast<float>(dx) * aspect / zoom;
    offset.y -= static_cast<float>(dy) / zoom;
}

void Camera::zoomBy(double factor, float) {
    if (factor > 0.0)
        zoom *= Config::ZOOM_STEP;
    else
        zoom /= Config::ZOOM_STEP;
    if (zoom < Config::ZOOM_MIN) zoom = Config::ZOOM_MIN;
    if (zoom > Config::ZOOM_MAX) zoom = Config::ZOOM_MAX;
}
