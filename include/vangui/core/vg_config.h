// =============================================================================
// VanGUI 2.0 — Configuration
// Copyright (c) 2026 TeamVanilla. All rights reserved.
// =============================================================================
#pragma once

// ---------------------------------------------------------------------------
// Version
// ---------------------------------------------------------------------------
#define VANGUI_VERSION_MAJOR   2
#define VANGUI_VERSION_MINOR   0
#define VANGUI_VERSION_PATCH   0
#define VANGUI_VERSION_NUM     20000  // (major * 10000) + (minor * 100) + patch
#define VANGUI_VERSION_STR     "2.0.0"

// ---------------------------------------------------------------------------
// Platform detection
// ---------------------------------------------------------------------------
#if defined(_WIN32) || defined(_WIN64)
    #define VG_PLATFORM_WIN      1
    #define VG_PLATFORM_POSIX    0
    #define VG_PLATFORM_APPLE    0
    #define VG_PLATFORM_LINUX    0
    #define VG_PLATFORM_ANDROID  0
#elif defined(__APPLE__)
    #include <TargetConditionals.h>
    #define VG_PLATFORM_WIN      0
    #define VG_PLATFORM_POSIX    1
    #define VG_PLATFORM_APPLE    1
    #if TARGET_OS_IOS
        #define VG_PLATFORM_LINUX    0
        #define VG_PLATFORM_IOS      1
    #else
        #define VG_PLATFORM_LINUX    0
        #define VG_PLATFORM_IOS      0
    #endif
    #define VG_PLATFORM_ANDROID  0
#elif defined(__ANDROID__)
    #define VG_PLATFORM_WIN      0
    #define VG_PLATFORM_POSIX    1
    #define VG_PLATFORM_APPLE    0
    #define VG_PLATFORM_LINUX    1
    #define VG_PLATFORM_ANDROID  1
#elif defined(__linux__)
    #define VG_PLATFORM_WIN      0
    #define VG_PLATFORM_POSIX    1
    #define VG_PLATFORM_APPLE    0
    #define VG_PLATFORM_LINUX    1
    #define VG_PLATFORM_ANDROID  0
#else
    #error "VanGUI: unsupported platform"
#endif

// ---------------------------------------------------------------------------
// Export macros
// ---------------------------------------------------------------------------
#if defined(VG_SHARED_LIBRARY)
    #if VG_PLATFORM_WIN
        #if defined(VG_BUILDING_LIB)
            #define VG_API __declspec(dllexport)
        #else
            #define VG_API __declspec(dllimport)
        #endif
    #else
        #define VG_API __attribute__((visibility("default")))
    #endif
#else
    #define VG_API
#endif

// ---------------------------------------------------------------------------
// Compiler hints
// ---------------------------------------------------------------------------
#if defined(__has_cpp_attribute)
    #if __has_cpp_attribute(nodiscard)
        #define VG_NODISCARD [[nodiscard]]
    #else
        #define VG_NODISCARD
    #endif
    #if __has_cpp_attribute(maybe_unused)
        #define VG_UNUSED [[maybe_unused]]
    #else
        #define VG_UNUSED
    #endif
    #if __has_cpp_attribute(likely)
        #define VG_LIKELY [[likely]]
        #define VG_UNLIKELY [[unlikely]]
    #else
        #define VG_LIKELY
        #define VG_UNLIKELY
    #endif
#else
    #define VG_NODISCARD
    #define VG_UNUSED
    #define VG_LIKELY
    #define VG_UNLIKELY
#endif

// printf-style argument checking (1.x VAN_FMTARGS / VAN_FMTLIST)
#if !defined(VG_FMTARGS)
    #if (defined(__clang__) || defined(__GNUC__)) && !defined(VG_DISABLE_FORMAT_CHECKS)
        #define VG_FMTARGS(FMT) __attribute__((format(printf, FMT, FMT + 1)))
        #define VG_FMTLIST(FMT) __attribute__((format(printf, FMT, 0)))
    #else
        #define VG_FMTARGS(FMT)
        #define VG_FMTLIST(FMT)
    #endif
#endif

// ---------------------------------------------------------------------------
// Debug assertion
// ---------------------------------------------------------------------------
// Override VG_ASSERT before including VanGUI to route failures to your own
// handler. In release builds the expression is type-checked but never evaluated.
#ifndef VG_ASSERT
    #if defined(NDEBUG)
        #define VG_ASSERT(expr) ((void)sizeof((expr) ? 1 : 0))
    #else
        #include <cassert>
        #define VG_ASSERT(expr) assert(expr)
    #endif
#endif

#ifndef VG_ASSERT_MSG
    #define VG_ASSERT_MSG(expr, msg) VG_ASSERT((expr) && (msg))
#endif

// True on Apple platforms (default for VgConfig::mac_osx_behaviors).
#if defined(__APPLE__)
#define VG_IS_APPLE true
#else
#define VG_IS_APPLE false
#endif
