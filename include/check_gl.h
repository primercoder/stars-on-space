#pragma once

#include <iostream>

// Cross-platform OpenGL include
#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>
#include <gl/GL.h>
#else
#include <GL/gl.h>
#endif

#include <GLFW/glfw3.h>

static const char* opengl_errno_name(int err) {
    switch (err) {
#define PER_GL_ERROR(x) case GL_##x: return #x;
    PER_GL_ERROR(NO_ERROR)
    PER_GL_ERROR(INVALID_ENUM)
    PER_GL_ERROR(INVALID_VALUE)
    PER_GL_ERROR(INVALID_OPERATION)
    PER_GL_ERROR(STACK_OVERFLOW)
    PER_GL_ERROR(STACK_UNDERFLOW)
    PER_GL_ERROR(OUT_OF_MEMORY)
#undef PER_GL_ERROR
    }
    return "unknown error";
}

// Log but don't crash — stale errors from ImGui or driver mismatches
// shouldn't terminate the application.
__attribute__((unused))
static void log_gl_error(const char* filename, int lineno, const char* expr) {
    for (int err = glGetError(); err != GL_NO_ERROR; err = glGetError()) {
        std::cerr << filename << ":" << lineno << ": "
                  << expr << " -> " << opengl_errno_name(err)
                  << " (ignored)\n";
    }
}

// Clear all pending GL errors
static inline void clearGLErrors() {
    while (glGetError() != GL_NO_ERROR);
}

#define CHECK_GL(x) do { \
    (x); \
    log_gl_error(__FILE__, __LINE__, #x); \
} while (0)

// Dump OpenGL context info to stderr
static inline void dumpGLInfo() {
    const char* vendor   = (const char*)glGetString(GL_VENDOR);
    const char* renderer = (const char*)glGetString(GL_RENDERER);
    const char* version  = (const char*)glGetString(GL_VERSION);
    std::cerr << "GL Vendor:   " << (vendor   ? vendor   : "?") << '\n';
    std::cerr << "GL Renderer: " << (renderer ? renderer : "?") << '\n';
    std::cerr << "GL Version:  " << (version  ? version  : "?") << '\n';
}
