# Stars in Space — Interactive N-Body Gravity Simulation

![screenshot](assert/star_space.png)

An interactive 2D n-body gravitational simulation with a Dear ImGui GUI. Click to spawn stars, watch them orbit and collide, and explore an infinite canvas.

## Features

### Physics
- **Newtonian n-body gravity** — each star attracts every other via real-world SI units (meters, kilograms, seconds)
- **RK4 integration** — 4th-order Runge-Kutta with substeps for stable orbits
- **Collision & volume-conservative merging** — stars that get too close merge while preserving total volume
- **Real-time energy tracking** — potential + kinetic energy displayed in the Star Inspector

### Rendering
- **Glowing trails** — fading ribbon trails with glow + core layers and per-vertex alpha
- **Adaptive coordinate grid** — zoom-responsive spacing with axis labels and a scale bar
- **Customizable visuals** — background color presets, trail length, and more in Settings

### GUI
- **Star Inspector** — view, edit, track, or delete individual stars; manually add new stars
- **Settings panel** — adjust gravity constant, simulation speed, spawn defaults, FPS target
- **Scale bar** — shows distance and time-scale units at the current zoom level

### Presets
- Binary Star — two solar-mass stars in mutual orbit
- Solar System — Sun + Mercury through Saturn with circular orbits
- Ring — circular arrangement of Earth-scale bodies

## Dependencies

| Dependency | Version | Notes |
|---|---|---|
| C++20 compiler | GCC / Clang / MSVC | |
| CMake | ≥ 3.18 | |
| OpenGL | | System library |
| GLFW | ≥ 3.3 | |
| GLM | ≥ 0.9.9 | |
| Dear ImGui | v1.91.2 | Auto-fetched by CMake — no manual install |
| stb_image_write | | Bundled in `assert/` |

### Installing Dependencies by Platform

**Ubuntu / Debian**
```bash
sudo apt install cmake g++ libglfw3-dev libglm-dev
```

**Fedora / RHEL**
```bash
sudo dnf install cmake gcc-c++ glfw-devel glm-devel
```

**Arch Linux**
```bash
sudo pacman -S cmake gcc glfw glm
```

**macOS (Homebrew)**
```bash
brew install cmake glfw glm
```

**Windows (vcpkg)**
```
vcpkg install glfw3 glm
cmake -B build -DCMAKE_TOOLCHAIN_FILE=<vcpkg-root>/scripts/buildsystems/vcpkg.cmake
```

Dear ImGui is fetched automatically by CMake and requires no separate installation.

## Build & Run

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/stars-in-space
```

## Controls

| Key / Mouse | Action |
|---|---|
| LMB drag | Launch a new star (direction and speed from drag) |
| RMB click | Open Star Inspector on clicked star |
| RMB drag | Pan camera |
| Scroll | Zoom in / out |
| Space | Pause / Resume |
| R | Reset simulation |
| G | Toggle coordinate grid |
| N | Toggle coordinate labels |
| I | Toggle Star Inspector |
| U | Stop tracking |
| F11 | Toggle fullscreen |
| F2 | Save screenshot (PNG) |
| ESC | Exit |

## Project Structure

```
├── CMakeLists.txt
├── include/
│   ├── app.h          # Application orchestrator (window, input, main loop)
│   ├── camera.h       # Infinite canvas camera (pan + zoom)
│   ├── check_gl.h     # OpenGL error checking utilities
│   ├── config.h       # Central configuration constants
│   ├── gui.h          # Dear ImGui GUI layer
│   ├── renderer.h     # OpenGL rendering (stars, trails, grid)
│   ├── simulation.h   # Physics engine (n-body, RK4, collisions, presets)
│   ├── trail.h        # Trail manager (sampling, aging, memory cap)
│   └── types.h        # Core data types and coordinate conversions
├── src/
│   ├── main.cpp       # Entry point
│   ├── app.cpp        # App loop, GLFW init, input handling, screenshot
│   ├── camera.cpp     # Camera implementation
│   ├── gui.cpp        # ImGui windows (Inspector, Settings, Help, HUD)
│   ├── renderer.cpp   # OpenGL rendering implementation
│   ├── simulation.cpp # N-body physics, RK4, collision handling, presets
│   └── trail.cpp      # Trail sampling, aging, memory cap enforcement
└── assert/
    ├── star_space.png
    └── stb_image_write.h
```

## Technical Notes

- Uses legacy OpenGL immediate mode for simplicity, running on a compatibility context for cross-platform support.
- Physics runs in double precision with SI units. Simulation speed is adjustable from the Settings panel.
- Trails enforce a global memory cap to prevent unbounded memory growth.
- Star count is capped to prevent runaway physics computation.
- The GUI uses [Dear ImGui](https://github.com/ocornut/imgui) with a custom dark space theme, fetched automatically via CMake FetchContent.
- Screenshots are saved as PNG using the bundled stb_image_write header.
- Adapted from [archibate/three-body-opengl](https://github.com/archibate/three-body-opengl).
