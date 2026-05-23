cmake_minimum_required(VERSION 3.18)
project(stars-in-space LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Dependencies ---
find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)

# --- Fetch Dear ImGui ---
include(FetchContent)
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.91.2
)
set(FETCHCONTENT_QUIET OFF)
FetchContent_MakeAvailable(imgui)

set(IMGUI_SOURCES
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)

add_library(imgui STATIC ${IMGUI_SOURCES})
target_include_directories(imgui PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(imgui PUBLIC glfw ${OPENGL_LIBRARIES})

# --- Main executable ---
set(SOURCES
    src/main.cpp
    src/simulation.cpp
    src/camera.cpp
    src/trail.cpp
    src/renderer.cpp
    src/gui.cpp
    src/app.cpp
)

set(HEADERS
    include/config.h
    include/types.h
    include/check_gl.h
    include/simulation.h
    include/camera.h
    include/trail.h
    include/renderer.h
    include/gui.h
    include/app.h
)

add_executable(stars-in-space ${SOURCES} ${HEADERS})
target_include_directories(stars-in-space PRIVATE include)

target_link_libraries(stars-in-space
    PRIVATE
    imgui
    glfw
    ${OPENGL_LIBRARIES}
)

target_include_directories(stars-in-space PRIVATE ${GLM_INCLUDE_DIRECTORIES})
target_include_directories(stars-in-space PRIVATE ${CMAKE_SOURCE_DIR}/assert)

# --- Compiler flags ---
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(stars-in-space PRIVATE -O3 -march=native -Wall -Wextra -Wno-unused-parameter)
    # Suppress warnings from stb_image_write.h (third-party)
    target_compile_options(stars-in-space PRIVATE -Wno-missing-field-initializers)
elseif (CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    target_compile_options(stars-in-space PRIVATE /O2 /MP /W3)
endif()
