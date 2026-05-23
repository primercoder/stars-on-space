# Stars in Space — Interactive N-Body Gravity Simulation

![screenshot](assert/star_space.png)

An interactive 2D n-body gravitational simulation with a modern Dear ImGui GUI. Click to spawn stars, watch them orbit and collide, explore an infinite canvas.

## Features

### Physics
- **N-body gravity** — each star attracts every other via Newtonian gravity
- **RK4 integration** — 4th-order Runge-Kutta with 50 substeps for stable orbits
- **Collision & merging** — stars that get too close merge inelastically
- **Energy tracking** — real-time potential + kinetic energy display

### Rendering
- **Glowing trails** — fading ribbons with per-vertex alpha, glow + core layers
- **Adaptive grid** — coordinate grid with zoom-responsive spacing
- **Customizable visuals** — point size, trail length, glow/core opacity, background color

### Controls

| Key / Mouse | Action |
|---|---|
| LMB drag | Launch a new star (direction + speed of drag) |
| RMB drag | Pan the camera |
| Scroll | Zoom in / out |
| Space | Pause / resume |
| R | Reset simulation |
| G | Toggle coordinate grid |
| F11 | Toggle fullscreen |
| F2 | Save screenshot (PPM) |
| ESC | Exit |

### GUI Panels
- **Controls** — Pause/Resume, Reset, simulation speed, gravity, merge distance
- **Performance** — FPS histogram, frame time, star count, total energy
- **Spawn** — pattern selector, mass, count, spawn or load preset
- **Display** — grid toggle/step, point size, trail length, glow/core alpha, background color

### Presets
- Random scatter, Binary star, Solar system, Galaxy spiral, Ring

## Build

### Dependencies
- C++20 compiler (GCC, Clang, MSVC)
- CMake ≥ 3.18
- OpenGL (2.1+)
- GLFW ≥ 3.3
- GLM ≥ 0.9.9
- Dear ImGui (auto-fetched via CMake FetchContent)

### Build & Run

```bash
cmake -B build
cmake --build build
./build/stars-in-space
```

## Project Structure

```
├── CMakeLists.txt
├── include/
│   ├── app.h          # Application orchestrator
│   ├── camera.h       # Infinite canvas camera (pan + zoom)
│   ├── check_gl.h     # OpenGL error checking
│   ├── config.h       # Central configuration constants
│   ├── gui.h          # Dear ImGui GUI layer
│   ├── renderer.h     # OpenGL rendering
│   ├── simulation.h   # Physics engine
│   ├── trail.h        # Trail manager
│   └── types.h        # Core data types
├── src/
│   ├── main.cpp       # Entry point
│   ├── app.cpp        # App loop, input, orchestration
│   ├── camera.cpp     # Camera implementation
│   ├── gui.cpp        # ImGui windows and controls
│   ├── renderer.cpp   # OpenGL rendering implementation
│   ├── simulation.cpp # N-body physics, RK4, presets
│   └── trail.cpp      # Trail sampling and aging
└── assert/
    └── star_space.png
```

## Technical Notes

- Uses legacy OpenGL immediate mode (`glBegin`/`glEnd`) for rendering simplicity, running on an OpenGL 2.1 compatibility context for maximum cross-platform support.
- Physics uses RK4 integration with 50 substeps per frame. Simulation speed is adjustable from 0x to 5x.
- Trails are drawn as triangle-strip ribbons with per-vertex alpha fading.
- The GUI uses [Dear ImGui](https://github.com/ocornut/imgui) (v1.91.2) with a custom dark space theme, fetched automatically via CMake FetchContent.
- Window position and size are tracked for seamless fullscreen toggling.
- Screenshots are saved as PPM files (no external library required).
- Adapted from [archibate/three-body-opengl](https://github.com/archibate/three-body-opengl).
