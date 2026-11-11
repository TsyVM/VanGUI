// =============================================================================
// VanGUI 2.0 — Minimal OpenGL 3.x loader for the OpenGL 3 renderer
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// Declares exactly the GL entry points the renderer uses and loads them
// through a get-proc-address callback the application supplies (from SDL,
// GLFW, EGL, WGL...). No system GL headers and no third-party loader needed.
//
// Applications that already use a loader (glad, gl3w, GLEW) define
// VG_GL_LOADER_INCLUDED and include it before the renderer instead.
// =============================================================================
#pragma once

#include <cstddef>
#include <cstdint>

#if defined(_WIN32) && !defined(APIENTRY)
    #define VG_GL_APIENTRY __stdcall
#elif defined(APIENTRY)
    #define VG_GL_APIENTRY APIENTRY
#else
    #define VG_GL_APIENTRY
#endif

namespace vg::gl {

using GLenum = unsigned int;
using GLboolean = unsigned char;
using GLbitfield = unsigned int;
using GLint = int;
using GLuint = unsigned int;
using GLsizei = int;
using GLfloat = float;
using GLchar = char;
using GLubyte = unsigned char;
using GLsizeiptr = std::ptrdiff_t;
using GLintptr = std::ptrdiff_t;

// Each constant is skipped when a system GL header already defined it as a
// macro (GLFW, SDL_opengl.h, <GL/gl.h> included first): the values are the same.
#ifndef GL_FALSE
inline constexpr GLenum GL_FALSE = 0;
#endif
#ifndef GL_TRUE
inline constexpr GLenum GL_TRUE = 1;
#endif
#ifndef GL_NO_ERROR
inline constexpr GLenum GL_NO_ERROR = 0;
#endif
#ifndef GL_ONE
inline constexpr GLenum GL_ONE = 1;
#endif
#ifndef GL_TRIANGLES
inline constexpr GLenum GL_TRIANGLES = 0x0004;
#endif
#ifndef GL_SRC_ALPHA
inline constexpr GLenum GL_SRC_ALPHA = 0x0302;
#endif
#ifndef GL_ONE_MINUS_SRC_ALPHA
inline constexpr GLenum GL_ONE_MINUS_SRC_ALPHA = 0x0303;
#endif
#ifndef GL_CULL_FACE
inline constexpr GLenum GL_CULL_FACE = 0x0B44;
#endif
#ifndef GL_DEPTH_TEST
inline constexpr GLenum GL_DEPTH_TEST = 0x0B71;
#endif
#ifndef GL_STENCIL_TEST
inline constexpr GLenum GL_STENCIL_TEST = 0x0B90;
#endif
#ifndef GL_VIEWPORT
inline constexpr GLenum GL_VIEWPORT = 0x0BA2;
#endif
#ifndef GL_BLEND
inline constexpr GLenum GL_BLEND = 0x0BE2;
#endif
#ifndef GL_SCISSOR_BOX
inline constexpr GLenum GL_SCISSOR_BOX = 0x0C10;
#endif
#ifndef GL_SCISSOR_TEST
inline constexpr GLenum GL_SCISSOR_TEST = 0x0C11;
#endif
#ifndef GL_UNPACK_ROW_LENGTH
inline constexpr GLenum GL_UNPACK_ROW_LENGTH = 0x0CF2;
#endif
#ifndef GL_UNPACK_ALIGNMENT
inline constexpr GLenum GL_UNPACK_ALIGNMENT = 0x0CF5;
#endif
#ifndef GL_PACK_ALIGNMENT
inline constexpr GLenum GL_PACK_ALIGNMENT = 0x0D05;
#endif
#ifndef GL_TEXTURE_2D
inline constexpr GLenum GL_TEXTURE_2D = 0x0DE1;
#endif
#ifndef GL_UNSIGNED_BYTE
inline constexpr GLenum GL_UNSIGNED_BYTE = 0x1401;
#endif
#ifndef GL_UNSIGNED_SHORT
inline constexpr GLenum GL_UNSIGNED_SHORT = 0x1403;
#endif
#ifndef GL_UNSIGNED_INT
inline constexpr GLenum GL_UNSIGNED_INT = 0x1405;
#endif
#ifndef GL_FLOAT
inline constexpr GLenum GL_FLOAT = 0x1406;
#endif
#ifndef GL_RGBA
inline constexpr GLenum GL_RGBA = 0x1908;
#endif
#ifndef GL_VERSION
inline constexpr GLenum GL_VERSION = 0x1F02;
#endif
#ifndef GL_LINEAR
inline constexpr GLenum GL_LINEAR = 0x2601;
#endif
#ifndef GL_TEXTURE_MAG_FILTER
inline constexpr GLenum GL_TEXTURE_MAG_FILTER = 0x2800;
#endif
#ifndef GL_TEXTURE_MIN_FILTER
inline constexpr GLenum GL_TEXTURE_MIN_FILTER = 0x2801;
#endif
#ifndef GL_TEXTURE_WRAP_S
inline constexpr GLenum GL_TEXTURE_WRAP_S = 0x2802;
#endif
#ifndef GL_TEXTURE_WRAP_T
inline constexpr GLenum GL_TEXTURE_WRAP_T = 0x2803;
#endif
#ifndef GL_COLOR_BUFFER_BIT
inline constexpr GLenum GL_COLOR_BUFFER_BIT = 0x4000;
#endif
#ifndef GL_FUNC_ADD
inline constexpr GLenum GL_FUNC_ADD = 0x8006;
#endif
#ifndef GL_BLEND_EQUATION_RGB
inline constexpr GLenum GL_BLEND_EQUATION_RGB = 0x8009;
#endif
#ifndef GL_TEXTURE_BINDING_2D
inline constexpr GLenum GL_TEXTURE_BINDING_2D = 0x8069;
#endif
#ifndef GL_RGBA8
inline constexpr GLenum GL_RGBA8 = 0x8058;
#endif
#ifndef GL_BLEND_DST_RGB
inline constexpr GLenum GL_BLEND_DST_RGB = 0x80C8;
#endif
#ifndef GL_BLEND_SRC_RGB
inline constexpr GLenum GL_BLEND_SRC_RGB = 0x80C9;
#endif
#ifndef GL_BLEND_DST_ALPHA
inline constexpr GLenum GL_BLEND_DST_ALPHA = 0x80CA;
#endif
#ifndef GL_BLEND_SRC_ALPHA
inline constexpr GLenum GL_BLEND_SRC_ALPHA = 0x80CB;
#endif
#ifndef GL_CLAMP_TO_EDGE
inline constexpr GLenum GL_CLAMP_TO_EDGE = 0x812F;
#endif
#ifndef GL_TEXTURE0
inline constexpr GLenum GL_TEXTURE0 = 0x84C0;
#endif
#ifndef GL_ACTIVE_TEXTURE
inline constexpr GLenum GL_ACTIVE_TEXTURE = 0x84E0;
#endif
#ifndef GL_VERTEX_ARRAY_BINDING
inline constexpr GLenum GL_VERTEX_ARRAY_BINDING = 0x85B5;
#endif
#ifndef GL_BLEND_EQUATION_ALPHA
inline constexpr GLenum GL_BLEND_EQUATION_ALPHA = 0x883D;
#endif
#ifndef GL_ARRAY_BUFFER
inline constexpr GLenum GL_ARRAY_BUFFER = 0x8892;
#endif
#ifndef GL_ELEMENT_ARRAY_BUFFER
inline constexpr GLenum GL_ELEMENT_ARRAY_BUFFER = 0x8893;
#endif
#ifndef GL_ARRAY_BUFFER_BINDING
inline constexpr GLenum GL_ARRAY_BUFFER_BINDING = 0x8894;
#endif
#ifndef GL_STREAM_DRAW
inline constexpr GLenum GL_STREAM_DRAW = 0x88E0;
#endif
#ifndef GL_FRAGMENT_SHADER
inline constexpr GLenum GL_FRAGMENT_SHADER = 0x8B30;
#endif
#ifndef GL_VERTEX_SHADER
inline constexpr GLenum GL_VERTEX_SHADER = 0x8B31;
#endif
#ifndef GL_COMPILE_STATUS
inline constexpr GLenum GL_COMPILE_STATUS = 0x8B81;
#endif
#ifndef GL_LINK_STATUS
inline constexpr GLenum GL_LINK_STATUS = 0x8B82;
#endif
#ifndef GL_INFO_LOG_LENGTH
inline constexpr GLenum GL_INFO_LOG_LENGTH = 0x8B84;
#endif
#ifndef GL_CURRENT_PROGRAM
inline constexpr GLenum GL_CURRENT_PROGRAM = 0x8B8D;
#endif
#ifndef GL_FRAMEBUFFER_COMPLETE
inline constexpr GLenum GL_FRAMEBUFFER_COMPLETE = 0x8CD5;
#endif
#ifndef GL_COLOR_ATTACHMENT0
inline constexpr GLenum GL_COLOR_ATTACHMENT0 = 0x8CE0;
#endif
#ifndef GL_FRAMEBUFFER
inline constexpr GLenum GL_FRAMEBUFFER = 0x8D40;
#endif
#ifndef GL_RENDERBUFFER
inline constexpr GLenum GL_RENDERBUFFER = 0x8D41;
#endif
// Backdrop blur
#ifndef GL_NEAREST
inline constexpr GLenum GL_NEAREST = 0x2600;
#endif
#ifndef GL_HALF_FLOAT
inline constexpr GLenum GL_HALF_FLOAT = 0x140B;
#endif
#ifndef GL_RGBA16F
inline constexpr GLenum GL_RGBA16F = 0x881A;
#endif
#ifndef GL_SAMPLER_BINDING
inline constexpr GLenum GL_SAMPLER_BINDING = 0x8919;
#endif
#ifndef GL_DRAW_FRAMEBUFFER_BINDING
inline constexpr GLenum GL_DRAW_FRAMEBUFFER_BINDING = 0x8CA6;
#endif
#ifndef GL_READ_FRAMEBUFFER
inline constexpr GLenum GL_READ_FRAMEBUFFER = 0x8CA8;
#endif
#ifndef GL_DRAW_FRAMEBUFFER
inline constexpr GLenum GL_DRAW_FRAMEBUFFER = 0x8CA9;
#endif
#ifndef GL_READ_FRAMEBUFFER_BINDING
inline constexpr GLenum GL_READ_FRAMEBUFFER_BINDING = 0x8CAA;
#endif

// X(return, name, params)
#define VG_GL3_FUNCTIONS(X) \
    X(void, glActiveTexture, (GLenum)) \
    X(void, glAttachShader, (GLuint, GLuint)) \
    X(void, glBindBuffer, (GLenum, GLuint)) \
    X(void, glBindTexture, (GLenum, GLuint)) \
    X(void, glBindVertexArray, (GLuint)) \
    X(void, glBlendEquation, (GLenum)) \
    X(void, glBlendEquationSeparate, (GLenum, GLenum)) \
    X(void, glBlendFuncSeparate, (GLenum, GLenum, GLenum, GLenum)) \
    X(void, glClear, (GLbitfield)) \
    X(void, glClearColor, (GLfloat, GLfloat, GLfloat, GLfloat)) \
    X(void, glBufferData, (GLenum, GLsizeiptr, const void*, GLenum)) \
    X(void, glCompileShader, (GLuint)) \
    X(GLuint, glCreateProgram, ()) \
    X(GLuint, glCreateShader, (GLenum)) \
    X(void, glDeleteBuffers, (GLsizei, const GLuint*)) \
    X(void, glDeleteProgram, (GLuint)) \
    X(void, glDeleteShader, (GLuint)) \
    X(void, glDeleteTextures, (GLsizei, const GLuint*)) \
    X(void, glDeleteVertexArrays, (GLsizei, const GLuint*)) \
    X(void, glDetachShader, (GLuint, GLuint)) \
    X(void, glDisable, (GLenum)) \
    X(void, glDrawElements, (GLenum, GLsizei, GLenum, const void*)) \
    X(void, glEnable, (GLenum)) \
    X(void, glEnableVertexAttribArray, (GLuint)) \
    X(void, glGenBuffers, (GLsizei, GLuint*)) \
    X(void, glGenTextures, (GLsizei, GLuint*)) \
    X(void, glGenVertexArrays, (GLsizei, GLuint*)) \
    X(GLint, glGetAttribLocation, (GLuint, const GLchar*)) \
    X(GLenum, glGetError, ()) \
    X(void, glGetIntegerv, (GLenum, GLint*)) \
    X(void, glGetProgramInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*)) \
    X(void, glGetProgramiv, (GLuint, GLenum, GLint*)) \
    X(void, glGetShaderInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*)) \
    X(void, glGetShaderiv, (GLuint, GLenum, GLint*)) \
    X(const GLubyte*, glGetString, (GLenum)) \
    X(GLint, glGetUniformLocation, (GLuint, const GLchar*)) \
    X(GLboolean, glIsEnabled, (GLenum)) \
    X(void, glLinkProgram, (GLuint)) \
    X(void, glPixelStorei, (GLenum, GLint)) \
    X(void, glScissor, (GLint, GLint, GLsizei, GLsizei)) \
    X(void, glShaderSource, (GLuint, GLsizei, const GLchar* const*, const GLint*)) \
    X(void, glTexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*)) \
    X(void, glTexParameteri, (GLenum, GLenum, GLint)) \
    X(void, glUniform1i, (GLint, GLint)) \
    X(void, glUniformMatrix4fv, (GLint, GLsizei, GLboolean, const GLfloat*)) \
    X(void, glUseProgram, (GLuint)) \
    X(void, glVertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void*)) \
    X(void, glViewport, (GLint, GLint, GLsizei, GLsizei))

/// Used only by the backdrop blur. Loaded separately: when any is missing
/// the renderer still works and blur falls back to the tint.
#define VG_GL3_BLUR_FUNCTIONS(X) \
    X(void, glGenFramebuffers, (GLsizei, GLuint*)) \
    X(void, glDeleteFramebuffers, (GLsizei, const GLuint*)) \
    X(void, glBindFramebuffer, (GLenum, GLuint)) \
    X(void, glFramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint)) \
    X(GLenum, glCheckFramebufferStatus, (GLenum)) \
    X(void, glBlitFramebuffer, (GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum)) \
    X(void, glDrawArrays, (GLenum, GLint, GLsizei)) \
    X(void, glUniform4fv, (GLint, GLsizei, const GLfloat*))

/// Optional (GL 3.3 / ES 3.0): unbinding samplers so our filtering applies.
#define VG_GL3_OPTIONAL_FUNCTIONS(X) \
    X(void, glBindSampler, (GLuint, GLuint))

#define VG_GL3_DECLARE(ret, name, params) \
    using PFN_##name = ret (VG_GL_APIENTRY*) params; \
    inline PFN_##name name = nullptr;
VG_GL3_FUNCTIONS(VG_GL3_DECLARE)
VG_GL3_BLUR_FUNCTIONS(VG_GL3_DECLARE)
VG_GL3_OPTIONAL_FUNCTIONS(VG_GL3_DECLARE)
#undef VG_GL3_DECLARE

using GetProcAddress = void* (*)(const char* name);

/// Loads every entry point; returns the number of functions that could not
/// be resolved (0 = success). Safe to call again after a context switch.
inline int load(GetProcAddress get_proc) {
    if (!get_proc) return -1;
    int missing = 0;
#define VG_GL3_LOAD(ret, name, params) \
    name = reinterpret_cast<PFN_##name>(get_proc(#name)); \
    if (!name) ++missing;
    VG_GL3_FUNCTIONS(VG_GL3_LOAD)
#undef VG_GL3_LOAD
#define VG_GL3_LOAD_OPTIONAL(ret, name, params) name = reinterpret_cast<PFN_##name>(get_proc(#name));
    VG_GL3_BLUR_FUNCTIONS(VG_GL3_LOAD_OPTIONAL)
    VG_GL3_OPTIONAL_FUNCTIONS(VG_GL3_LOAD_OPTIONAL)
#undef VG_GL3_LOAD_OPTIONAL
    return missing;
}

/// True when every backdrop-blur entry point was resolved by load().
inline bool blur_functions_loaded() {
    bool ok = true;
#define VG_GL3_CHECK(ret, name, params) ok = ok && name != nullptr;
    VG_GL3_BLUR_FUNCTIONS(VG_GL3_CHECK)
#undef VG_GL3_CHECK
    return ok;
}

} // namespace vg::gl
