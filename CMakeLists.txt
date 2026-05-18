cmake_minimum_required(VERSION 3.18)

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_STANDARD 20)

project(main LANGUAGES CXX)

option(ENABLE_PERF "Enable performance compiler flags (O3, march native) (default ON)" ON)

add_executable(main src/main.cpp)
target_include_directories(main PRIVATE include)

if (ENABLE_PERF)
    if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        target_compile_options(main PRIVATE -O3 -march=native -Wall -Wextra -fno-exceptions)
        target_compile_definitions(main PRIVATE NDEBUG)
    elseif (CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        target_compile_options(main PRIVATE /O2 /MP /W3)
        target_compile_definitions(main PRIVATE NDEBUG)
    endif()
endif()

find_package(OpenGL REQUIRED)
target_include_directories(main PUBLIC ${OPENGL_INCLUDE_DIR})
target_link_libraries(main PUBLIC ${OPENGL_LIBRARIES})

find_package(glm REQUIRED)
target_include_directories(main PUBLIC ${GLM_INCLUDE_DIRS})
target_link_directories(main PUBLIC ${GLM_LIBRARY_DIRS})

find_package(glfw3 REQUIRED)
target_include_directories(main PUBLIC ${GLFW_INCLUDE_DIRS})
target_link_libraries(main PUBLIC glfw)

find_package(GLUT REQUIRED)
target_include_directories(main PUBLIC ${GLUT_INCLUDE_DIRS})
target_link_libraries(main PUBLIC ${GLUT_LIBRARIES})
