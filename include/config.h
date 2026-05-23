#pragma once
#include <cstddef>

namespace Config {
    // Physics
    inline constexpr float G_DEFAULT       = 0.1f;
    inline constexpr float MIN_RADIUS      = 0.05f;
    inline constexpr float MERGE_RADIUS_SCALE = 0.035f; // physical radius of unit-mass star
    inline constexpr float SPEED_SCALE     = 0.85f;
    inline constexpr float MOUSE_SPEED_FACTOR = 2.0f;
    inline constexpr size_t INTEGRATOR_SUBSTEPS = 100;
    inline constexpr size_t SAMPLE_EVERY   = 5;

    // Rendering
    inline constexpr float POINT_SIZE      = 16.0f;
    inline constexpr float STAR_MIN_PIXEL_SCALE = 0.15f; // minimum star size fraction when zoomed out
    inline constexpr float MASS_SIZE_POWER = 0.33f;     // size ~ mass^(1/3) for volume-like scaling
    inline constexpr float TRAIL_MAX_AGE   = 0.6f;
    inline constexpr int   TRAIL_MAX_POINTS = 5000;
    inline constexpr float TRAIL_MIN_DIST  = 0.003f;
    inline constexpr float TRAIL_GLOW_ALPHA = 0.12f;
    inline constexpr float TRAIL_CORE_ALPHA = 1.0f;

    // Colors
    inline constexpr float COLOR_MIN_DIST  = 0.45f;
    inline constexpr int   COLOR_MAX_TRIES = 20;
    inline constexpr float COLOR_LOW       = 0.6f;
    inline constexpr float COLOR_HIGH      = 1.0f;

    // Window
    inline constexpr int   DEFAULT_WIDTH   = 1280;
    inline constexpr int   DEFAULT_HEIGHT  = 720;

    // Camera
    inline constexpr float ZOOM_MIN        = 0.001f;
    inline constexpr float ZOOM_MAX        = 1000.0f;
    inline constexpr float ZOOM_STEP       = 1.25f;
    inline constexpr float DEFAULT_PAN_SPEED = 1.0f;

    // FPS
    inline constexpr float DEFAULT_TARGET_FPS   = 144.0f;
    inline constexpr float MIN_TARGET_FPS       = 24.0f;
    inline constexpr float MAX_TARGET_FPS       = 480.0f;
}
