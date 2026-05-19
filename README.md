# Trisolar — Interactive N-Body Gravity Simulation

![screenshot](assert/star_space.png)

An interactive 2D n-body gravitational simulation rendered with OpenGL. Click to spawn stars, watch them orbit and collide, and explore an infinite canvas.

## Features

- **N-body gravity** — each star attracts every other star via Newtonian gravity. RK4 integration for stable orbits.
- **Collision & merging** — stars that get too close merge inelastically into a single larger star with a new color.
- **Glowing trails** — every star leaves a fading trail rendered as a variable-width colored ribbon.
- **Infinite canvas** — pan with right-click drag. No boundaries.
- **Star launching** — left-click drag to fling a new star with velocity.
- **Grid** — toggle a faint coordinate grid for spatial reference.

## Controls

| Key / Mouse | Action |
|---|---|
| LMB drag | Launch a new star (direction + speed of the drag) |
| RMB drag | Pan the camera |
| Space | Pause / resume simulation |
| R | Reset — clear all stars and trails |
| G | Toggle coordinate grid |
| F11 | Toggle fullscreen |
| ESC | Exit |

## Build

### Dependencies

- C++20 compiler (GCC, Clang, MSVC)
- [CMake](https://cmake.org/) ≥ 3.18
- [OpenGL](https://www.opengl.org/)
- [GLFW](https://www.glfw.org/) ≥ 3.3
- [GLM](https://github.com/g-truc/glm) ≥ 0.9.9
- [GLUT](https://freeglut.sourceforge.net/) (FreeGLUT)

### Build on Linux / macOS / WSL

```bash
cmake -B build
cmake --build build
./build/main
```

### Build on Windows (MSYS2)

Install dependencies via [MSYS2](https://www.msys2.org/), then build in the **MSYS2 MinGW64** shell:

```bash
pacman -S --needed mingw-w64-x86_64-cmake mingw-w64-x86_64-gcc \
  mingw-w64-x86_64-glfw mingw-w64-x86_64-glm mingw-w64-x86_64-freeglut

cmake -B build -G "MSYS Makefiles"
cmake --build build
./build/main.exe
```

### CMake Options

Pass `-DENABLE_PERF=OFF` to disable `-O3 -march=native`:

```bash
cmake -B build -DENABLE_PERF=OFF
cmake --build build
```

## Technical Notes

- Uses legacy OpenGL immediate mode (`glBegin`/`glEnd`) for simplicity.
- Trails are drawn as triangle-strip ribbons with per-vertex alpha fading.
- The physics integrator is RK4 with 50 substeps per frame.
- A `#define IS3D` toggle exists in source for 3D mode (unused by default).
- This project is adapted from [archibate/three-body-opengl](https://github.com/archibate/three-body-opengl).
