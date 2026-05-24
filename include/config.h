#pragma once
#include <cstddef>

// Physical constants (SI)
namespace Constants {
    inline constexpr double G_SI = 6.67430e-11;          // m^3 kg^-1 s^-2
    inline constexpr double AU  = 1.495978707e11;         // m
    inline constexpr double PI  = 3.14159265358979323846;

    // Solar system bodies
    inline constexpr double SOLAR_MASS     = 1.9885e30;   // kg
    inline constexpr double SOLAR_RADIUS   = 6.9634e8;    // m
    inline constexpr double EARTH_MASS     = 5.9722e24;   // kg
    inline constexpr double EARTH_RADIUS   = 6.371e6;     // m
    inline constexpr double EARTH_ORBIT    = 1.0 * AU;
    inline constexpr double EARTH_YEAR     = 3.15576e7;   // s

    // Derived
    inline constexpr double DISPLAY_SCALE  = 1.0 / AU;    // m → AU

    // Default spawn (Earth-like)
    inline constexpr double SPAWN_MASS_DEFAULT   = EARTH_MASS;
    inline constexpr double SPAWN_RADIUS_DEFAULT = EARTH_RADIUS;

    // Time
    inline constexpr double DAY_S  = 86400.0;
    inline constexpr double YEAR_S = EARTH_YEAR;
}

// Simulation / UI defaults (kept in Config for backward compat)
namespace Config {
    // Physics
    inline constexpr double G_DEFAULT         = Constants::G_SI;
    inline constexpr double SPAWN_MASS        = Constants::SPAWN_MASS_DEFAULT;
    inline constexpr double SPAWN_RADIUS      = Constants::SPAWN_RADIUS_DEFAULT;
    inline constexpr size_t INTEGRATOR_SUBSTEPS = 100;
    inline constexpr double MIN_RADIUS        = 1.0;       // m softening

    // Rendering
    inline constexpr float  POINT_SIZE        = 16.0f;
    inline constexpr float  STAR_MIN_PIXEL_SCALE = 0.15f;
    inline constexpr float  TRAIL_MAX_AGE     = 0.6f;
    inline constexpr int    TRAIL_MAX_POINTS  = 5000;
    inline constexpr float  TRAIL_MIN_DIST    = 3.0f;      // meters
    inline constexpr float  TRAIL_GLOW_ALPHA  = 0.12f;
    inline constexpr float  TRAIL_CORE_ALPHA  = 1.0f;

    // Colors
    inline constexpr float  COLOR_MIN_DIST    = 0.45f;
    inline constexpr int    COLOR_MAX_TRIES   = 20;
    inline constexpr float  COLOR_LOW         = 0.6f;
    inline constexpr float  COLOR_HIGH        = 1.0f;

    // Window
    inline constexpr int    DEFAULT_WIDTH     = 1280;
    inline constexpr int    DEFAULT_HEIGHT    = 720;

    // Camera
    inline constexpr float  ZOOM_MIN          = 1.0e-10f;
    inline constexpr float  ZOOM_MAX          = 1.0e12f;
    inline constexpr float  ZOOM_STEP         = 1.5f;
    inline constexpr float  DEFAULT_PAN_SPEED = 1.0f;

    // FPS
    inline constexpr float  DEFAULT_TARGET_FPS = 144.0f;
    inline constexpr float  MIN_TARGET_FPS     = 24.0f;
    inline constexpr float  MAX_TARGET_FPS     = 480.0f;

    // Safety caps
    inline constexpr size_t MAX_STARS          = 20000;
    inline constexpr size_t MAX_TOTAL_POINTS   = 200000;
    inline constexpr size_t MAX_TRAIL_OBJECTS  = 50000;
}
